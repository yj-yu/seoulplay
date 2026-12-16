#pragma once
#include "CastStreet.h"
#include "WalkRig.h"
#include "CastRetail.h"
#include "CastRain.h"
#include "Async/Async.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"

// Reads the same validated art as the native PC renderer. Only the game
// thread touches UObjects. Workers compact the chosen LOD and prepare its
// immutable colour, UV, index and tangent streams.
struct FSeoulCastRenderer
{
    using FLibrary = SeoulCast::Library;
    using FMesh = SeoulCast::Scene::Mesh;
    using FAppearance = SeoulCast::Scene::Appearance;
    using FLayer = SeoulCast::Scene::Layer;
    using FMaterials = TArray<TObjectPtr<UMaterialInterface>>;
    static constexpr unsigned Count = SeoulCast::Scene::Count;
    static constexpr unsigned BodyStart = unsigned(FLayer::Cloth);
    std::shared_ptr<FLibrary> Library = std::make_shared<FLibrary>();
    SeoulCast::Scene::Street Street;

    bool Load(FMaterials& Materials)
    {
        auto Read = [](const TCHAR* Name, auto& Art) {
            TArray<uint8> Bytes;
            const FString File = FPaths::ProjectContentDir() / TEXT("Seoul/Cast") / Name;
            return FFileHelper::LoadFileToArray(Bytes, *File) &&
                   Art.load(std::span<const uint8>(Bytes.GetData(), size_t(Bytes.Num())));
        };
        auto ReadFaces = [&]() {
            const FString Folder = FPaths::ProjectContentDir() / TEXT("Seoul/Cast");
            TArray<uint8> Heads, Hair;
            return FFileHelper::LoadFileToArray(Heads, *(Folder / TEXT("Heads.bin"))) &&
                   FFileHelper::LoadFileToArray(Hair, *(Folder / TEXT("Hair.bin"))) &&
                   Library->heads.load(std::span<const uint8>(Heads.GetData(), size_t(Heads.Num())),
                                       std::span<const uint8>(Hair.GetData(), size_t(Hair.Num())));
        };
        if (!ReadFaces() || !Read(TEXT("Expressions.bin"), Library->heads.head.muscles) ||
            !Library->heads.head.muscles.matches(Library->heads.head.corners) ||
            !Read(TEXT("Wardrobe.bin"), Library->clothes) || !Read(TEXT("Equipment.bin"), Library->gear))
            return false;
        constexpr const TCHAR* Labels[] = {TEXT("Skin"),   TEXT("Eyes"),  TEXT("Fringe"), TEXT("Hair"),
                                           TEXT("Frames"), TEXT("Glass"), TEXT("Signal"), TEXT("Cloth"),
                                           TEXT("Solid"),  TEXT("Gear")};
        static_assert(std::size(Labels) == Count);
        Materials.Reset();
        for (const TCHAR* Name : Labels)
        {
            const FString Path = FString::Printf(TEXT("/Game/Baked/M_Cast_%s.M_Cast_%s"), Name, Name);
            auto* Surface = LoadObject<UMaterialInterface>(nullptr, *Path);
            if (!Surface)
                return false;
            Materials.Add(Surface);
        }
        return true;
    }

    struct FBuffer
    {
        TArray<FVector> Points, Normals;
        TArray<FVector2D> UV, BindYZ, BindX;
        TArray<FColor> Colors;
        TArray<FProcMeshTangent> Tangents;

        static FVector Vector(SeoulCast::Point P) { return FVector(P.x, P.y, P.z); }

        void Write(const SeoulCast::Scene::Panel& Section, FLayer Layer, const FLibrary& Lib,
                   const SeoulCast::Palette& Bones, const SeoulCast::Expression& Face, float Grip,
                   UProceduralMeshComponent* Target, int32 Slot, UMaterialInterface* Mat, bool First,
                   const SeoulCast::Handset::Gesture& Phone, const SeoulCast::Acting::Hands* Working)
        {
            const int32 N = int32(Section.vertices.size());
            if (!N)
                return;
            const bool Fabric = unsigned(Layer) >= BodyStart;
            if (First)
            {
                // UV0 remains the authored atlas. The other two pairs carry
                // metric rest coordinates through a rotating shoulder. Only
                // luggage and the dressed body receive the fabric treatment.
                if (Fabric)
                {
                    BindYZ.SetNumUninitialized(N);
                    BindX.SetNumUninitialized(N);
                }
                Points.SetNumUninitialized(N);
                Normals.SetNumUninitialized(N);
                UV.SetNumUninitialized(N);
                Colors.SetNumUninitialized(N);
                Tangents.SetNum(N);
                for (int32 I = 0; I < N; ++I)
                {
                    const auto& Node = Section.vertices[size_t(I)];
                    const auto& Paint = Node.color;
                    Colors[I] = FColor(Paint.red, Paint.green, Paint.blue, Paint.value);
                    UV[I] = FVector2D(Node.base.u, Node.base.v);
                    if (Fabric)
                    {
                        const auto P = Node.base.p;
                        BindYZ[I] = FVector2D(P.y, P.z);
                        BindX[I] = FVector2D(P.x, Node.cloth || Node.joint == 1 || Node.joint == 6 ? 1. : 0.);
                    }
                }
            }
            Section.animate(
                Layer, Lib.heads.head, Bones, Face, Grip,
                [&](size_t Index, const SeoulCast::Scene::Sample& V) {
                    const int32 I = int32(Index);
                    Points[I] = Vector(V.p) * 100.;
                    Normals[I] = Vector(V.normal);
                    Tangents[I] = FProcMeshTangent(Vector(V.tangent), Section.vertices[Index].flip);
                    if (Layer == FLayer::Eyes)
                        UV[I] = FVector2D(V.u, V.v);
                },
                Phone, Working);
            if (First)
            {
                TArray<int32> Indices;
                Indices.Append(Section.faces.data(), int32(Section.faces.size()));
                Target->CreateMeshSection(Slot, Points, Indices, Normals, UV, BindYZ, BindX, {}, Colors,
                                          Tangents, false);
                Target->SetMaterial(Slot, Mat);
            }
            else
                Target->UpdateMeshSection(Slot, Points, Normals, UV, BindYZ, BindX, {}, Colors, Tangents);
        }
    };

    // Slots belong to the pawn for its lifetime. Changing neighbourhoods
    // recycles the same two components per visible person.
    struct FSlot
    {
        uint64 Token = 0;
        UProceduralMeshComponent* Body = nullptr;
        UProceduralMeshComponent* Head = nullptr;
        double FaceTime = 0., BodyTime = 0.;
        bool Near = false, RequestedNear = false, Wet = false;
        SeoulCast::Look RequestedLook{};
        std::shared_ptr<FMesh> Mesh;
        TFuture<std::shared_ptr<FMesh>> Pending;
        std::array<FBuffer, Count> Buffers;

        void Hide()
        {
            if (Body)
                Body->SetVisibility(false, true);
            Token = 0;
            Mesh.reset();
            Pending = TFuture<std::shared_ptr<FMesh>>();
            Near = false;
        }
        void Request(const std::shared_ptr<FLibrary>& Lib, const FAppearance& Person, bool Close)
        {
            Token = Person.token;
            RequestedNear = Close;
            RequestedLook = Person.look;
            Pending = Async(EAsyncExecution::ThreadPool, [Lib, Look = Person.look, Close]() {
                auto Result = std::make_shared<FMesh>();
                Result->build(*Lib, Look, Close);
                return Result;
            });
        }
        UProceduralMeshComponent* Component(AActor* Owner, USceneComponent* Parent, bool CaptureOnly = false)
        {
            auto* Part = NewObject<UProceduralMeshComponent>(Owner);
            Part->SetMobility(EComponentMobility::Movable);
            Part->SetupAttachment(Parent);
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetGenerateOverlapEvents(false);
            Part->SetCanEverAffectNavigation(false);
            Part->bUseAsyncCooking = true;
            if (CaptureOnly)
            {
                Part->SetVisibleInSceneCaptureOnly(true);
                Part->SetCastShadow(false);
                Part->SetVisibleInRayTracing(false);
                Part->SetAffectDynamicIndirectLighting(false);
                Part->SetLightingChannels(false, true, false);
            }
            Owner->AddInstanceComponent(Part);
            Part->RegisterComponent();
            return Part;
        }
        void Update(const FLibrary& Lib, AActor* Owner, const FMaterials& Materials, const FAppearance& Person,
                    bool First, double Now, const SeoulCast::Retail::Shift* Service = nullptr,
                    bool Raining = false)
        {
            if (First)
            {
                Mesh = Pending.Get();
                Pending = TFuture<std::shared_ptr<FMesh>>();
                Near = RequestedNear;
                if (!Body)
                {
                    Body = Component(Owner, Owner->GetRootComponent(), Service != nullptr);
                    Head = Component(Owner, Body, Service != nullptr);
                }
                else
                {
                    Body->ClearAllMeshSections();
                    Head->ClearAllMeshSections();
                }
            }
            if (!Mesh)
                return;

            const auto Phone = Service ? SeoulCast::Handset::Gesture{} : Person.phone();
            const auto Motion = Service ? Service->motion : Person.motion(Phone);
            // A change in weather can arrive while a mesh is still cooking.
            // Pose the arm according to the geometry actually on screen.
            const auto& Solid = Mesh->panels[unsigned(FLayer::Solid)];
            const auto Bones = SeoulCast::pose(Motion, Solid.holding);
            const auto Face = Service ? Service->face : Person.mood(Motion, Phone);
            // Local X is forward, Y is the person's right, Z is up. Apply
            // metre-to-centimetre conversion once, then use LWC translation.
            const FVector World(Person.point.y * 100., Person.point.x * 100., Person.base * 100.);
            Body->SetWorldTransform(FTransform(FRotator(0., FMath::RadiansToDegrees(Person.yaw), 0.), World,
                                               FVector(Person.scale)));
            const FQuat Torso =
                FRotator(FMath::RadiansToDegrees(Motion.lean), FMath::RadiansToDegrees(Motion.twist),
                         FMath::RadiansToDegrees(-Motion.roll))
                    .Quaternion();
            const FQuat Neck =
                FRotator(FMath::RadiansToDegrees(Motion.headPitch),
                         FMath::RadiansToDegrees(Service ? Service->neck : Person.neckYaw(Motion, Phone)),
                         FMath::RadiansToDegrees(-Motion.counterRoll))
                    .Quaternion();
            const auto Pivot = Bones[1].apply(SeoulCast::headPivot);
            Head->SetRelativeTransform(FTransform(Torso * Neck, FBuffer::Vector(Pivot) * 100.));

            const bool UpdateBody = Service || First || Now - BodyTime >= Person.bodyRate();
            const bool UpdateFace = Service || First || (Near && Now - FaceTime >= 1. / 36.);
            // Slots are reused across people and rooms. Clear the primitive
            // data on the very first dry frame, even before the next LOD tick.
            const bool Outside = Raining && !Service && Person.distance < 32.;
            if (First || Outside != Wet || (Outside && UpdateBody))
            {
                Wet = Outside;
                auto Film =
                    SeoulCast::Rainwear::Rain::sample(Outside, Solid.holding, Solid.slim, Motion, Person.seed,
                                                      Person.yaw, Person.speed * Person.amount, Now);
                const FVector4 Packet(Film.head.x, Film.head.y, Film.head.z, 0.);
                Head->SetCustomPrimitiveDataVector4(16, Packet);
                Body->SetCustomPrimitiveDataVector4(16, Packet);
                Body->SetCustomPrimitiveDataVector4(4, FVector4(Film.coat.x, Film.coat.y, Film.coat.z, 0.));
            }
            // Only the component holding the active mesh gets these
            // parameters. A queued replacement may still be on a worker.
            if (UpdateFace && !Mesh->panels[unsigned(FLayer::Skin)].vertices.empty())
            {
                auto Set = [&](int32 Offset, SeoulCast::Point V) {
                    Head->SetCustomPrimitiveDataVector4(Offset, FVector4(V.x, V.y, V.z, 0.));
                };
                using FProfile = SeoulCast::Scene::Complexion;
                if (First)
                {
                    const auto Skin = FProfile::from(Lib.heads.cast[RequestedLook.person].look);
                    Set(0, Skin.traits);
                    Set(4, Skin.mole);
                    Set(8, Skin.chart);
                }
                Set(12, FProfile::folds(Face));
            }
            if (UpdateBody)
                BodyTime = Now;
            if (UpdateFace)
                FaceTime = Now;
            if (UpdateBody && (First || Phone.active))
            {
                // Keep the trip in sync with the arm, including when a slot
                // changes tenants. The head owns a separate parameter bank.
                const double Route = SeoulCast::Handset::route(Person.look.person);
                Body->SetCustomPrimitiveDataVector4(0, FVector4(Phone.brightness(), Phone.scroll, Route, 0.));
            }
            for (unsigned I = 0; I < Count; ++I)
            {
                const bool IsBody = I >= BodyStart;
                const bool AnimatedHead = I <= unsigned(FLayer::Fringe) ||
                                          (I == unsigned(FLayer::Hair) &&
                                           SeoulCast::HairMotion::loose(Mesh->panels[I].cut));
                if (!First && !(IsBody ? UpdateBody : UpdateFace && AnimatedHead))
                    continue;
                const int32 Index = int32(IsBody ? I - BodyStart : I);
                Buffers[I].Write(Mesh->panels[I], FLayer(I), Lib, Bones, Face,
                                 float(.17 + .61 * Motion.running), IsBody ? Body : Head, Index,
                                 Materials[int32(I)].Get(), First, Phone, Service ? &Service->hands : nullptr);
            }
            if (First)
                Body->SetVisibility(true, true);
        }
    };

    std::array<FSlot, SeoulCast::Scene::MaxPeople> People;

    AfterRain::Walking::Rig Shoulder;
    AfterRain::Walking::Shot CameraShot{};
    double WidthToHeight = 16. / 9.;

    bool ComposeWalk(const Metro::Surface& World, const AfterRain::Run& Run, bool Enabled, double Heading,
                     double Pitch, double Aspect)
    {
        bool Hide = false;
        if (Enabled)
        {
            AfterRain::Walking::Subject Partner;
            for (const auto& Person : Street.visible)
                if (Person.token > SeoulCast::Scene::Hero && Person.token < SeoulCast::Scene::SidewalkKey)
                    Partner.consider(World, Run.walker, Run.walkerZ, Heading, Person.point);
            WidthToHeight = Aspect;
            CameraShot = Shoulder.frame(World, Run.walker, Run.walkerZ, Heading, Pitch, Aspect, 0.,
                                        Run.walkSpeed, Street.clock, Partner);
            Hide = Shoulder.close;
        }
        else
            Shoulder = {};
        // Keep an already dressed hero warm while the boom is compressed.
        // Returning from a tight doorway must not rebuild the character.
        for (auto& Slot : People)
            if (Slot.Token == SeoulCast::Scene::Hero && Slot.Mesh && Slot.Body)
            {
                Slot.Body->SetVisibility(!Hide, true);
                break;
            }
        return Hide;
    }

    bool Tick(AActor* Owner, const FMaterials& Materials, const Metro::Surface& World,
              const AfterRain::Run& Run, double Delta, bool ShowSelf, bool Raining = false)
    {
        Street.tick(World, Run, Delta, ShowSelf, Raining);
        for (auto& Slot : People)
        {
            if (!Slot.Token)
                continue;
            if (std::none_of(Street.visible.begin(), Street.visible.end(),
                             [&](const auto& P) { return P.token == Slot.Token; }))
                Slot.Hide();
        }
        bool HasHero = false;
        int32 Jobs = 2, Commits = 1;
        for (const auto& Person : Street.visible)
        {
            const bool Player = Person.token == SeoulCast::Scene::Hero;
            auto Find = [&](uint64 Token) {
                return std::find_if(People.begin(), People.end(),
                                    [&](const auto& Slot) { return Slot.Token == Token; });
            };
            auto It = Find(Person.token);
            if (It == People.end())
                It = Find(0);
            if (It == People.end())
                continue;
            auto& Slot = *It;
            const bool Close = Person.detailed(Slot.Near);
            const bool Changed = !Slot.Mesh || Slot.Near != Close || Slot.RequestedLook != Person.look;
            if (!Slot.Pending.IsValid() && Changed && (Player || Jobs > 0))
            {
                Slot.Request(Library, Person, Close);
                --Jobs;
            }
            const bool Ready = Slot.Pending.IsValid() && Slot.Pending.IsReady() && (Player || Commits > 0);
            if (Ready)
                --Commits;
            Slot.Update(*Library, Owner, Materials, Person, Ready, Street.clock, nullptr, Raining);
            if (Player && Slot.Mesh)
                HasHero = true;
        }
        return HasHero;
    }
};
