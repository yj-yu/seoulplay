#pragma once
#include "ShopCounter.h"
#include "StreetCastRenderer.h"
#include "Camera/CameraTypes.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Materials/MaterialInstanceDynamic.h"

// One private stage serves the most visible active counter. All objects
// are referenced by the pawn's instance components or by TextureTarget.
// The main view sees the employee only through the glazing material.
struct FSeoulShopCapture
{
    using FCast = FSeoulCastRenderer;
    using FJob = SeoulCast::Retail::Shift;
    using FWindow = SeoulCast::Retail::Window;
    FCast::FSlot Employee;
    USceneCaptureComponent2D* Camera = nullptr;
    UPointLightComponent* Key = nullptr;
    UPointLightComponent* Rim = nullptr;
    UProceduralMeshComponent* Book = nullptr;
    FCast::FBuffer Cover;
    bool On = false;
    double Last = -1.;
    FWindow Previous{};

    void Stop(UMaterialInstanceDynamic* Glass)
    {
        if (!On)
            return;
        On = false;
        Glass->SetScalarParameterValue(TEXT("StaffVisible"), 0.f);
        Employee.Body->SetVisibility(false, true);
        Key->SetVisibility(false);
        Rim->SetVisibility(false);
    }

    static UPointLightComponent* Lamp(AActor* Owner, FLinearColor Tint, float Intensity)
    {
        auto* Light = NewObject<UPointLightComponent>(Owner);
        Light->SetupAttachment(Owner->GetRootComponent());
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetLightingChannels(false, true, false);
        Light->SetCastShadows(false);
        Light->SetAttenuationRadius(315.f);
        Light->SetLightColor(Tint);
        Light->SetIntensity(Intensity);
        Light->SetVolumetricScatteringIntensity(0.f);
        Owner->AddInstanceComponent(Light);
        Light->RegisterComponent();
        return Light;
    }

    void Open(AActor* Owner, UMaterialInstanceDynamic* Glass)
    {
        Camera = NewObject<USceneCaptureComponent2D>(Owner);
        Camera->SetupAttachment(Owner->GetRootComponent());
        Camera->SetMobility(EComponentMobility::Movable);
        Camera->bCaptureOnMovement = false;
        Camera->bCaptureEveryFrame = false;
        Camera->CaptureSource = SCS_SceneColorHDR;
        Camera->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
        Camera->ShowFlags.SetAtmosphere(false);
        Camera->ShowFlags.SetFog(false);
        Camera->ShowFlags.SetVolumetricFog(false);
        Camera->ShowFlags.SetSkyLighting(false);
        Camera->ShowFlags.SetDynamicShadows(false);
        Camera->ShowFlags.SetTemporalAA(false);
        // UE uses the nominal FOV for culling even with a custom projection.
        Camera->FOVAngle = 161.f;
        Camera->bUseCustomProjectionMatrix = true;
        auto* Film = NewObject<UTextureRenderTarget2D>(Camera);
        Film->ClearColor = FLinearColor(0.f, 0.f, 0.f, 1.f);
        Film->InitCustomFormat(288, 384, PF_FloatRGBA, true);
        Film->UpdateResourceImmediate(true);
        Camera->TextureTarget = Film;
        Owner->AddInstanceComponent(Camera);
        Camera->RegisterComponent();
        Glass->SetTextureParameterValue(TEXT("StaffImage"), Film);
        Key = Lamp(Owner, FLinearColor(1.f, .817f, .652f), 86.f);
        Rim = Lamp(Owner, FLinearColor(.65f, .79f, 1.f), 48.f);
        Camera->ShowOnlyComponent(Employee.Body);
        Camera->ShowOnlyComponent(Employee.Head);
    }

    void Pages(AActor* Owner, UMaterialInterface* Ink, unsigned Room, const FJob& Task)
    {
        if (!Ink || Task.item.width == 0.f)
        {
            if (Book)
                Book->SetVisibility(false);
            return;
        }
        const bool First = !Book;
        if (First)
        {
            Book = Employee.Component(Owner, Employee.Body, true);
            Camera->ShowOnlyComponent(Book);
        }
        auto& B = Cover;
        B.Points.Reset();
        B.Normals.Reset();
        B.Tangents.Reset();
        B.UV.Reset();
        SeoulCast::Retail::covers(Room, Task, [&](const SeoulCast::Retail::Leaf& V) {
            B.Points.Add(FCast::FBuffer::Vector(V.p) * 100.);
            B.Normals.Add(FCast::FBuffer::Vector(V.normal));
            B.Tangents.Emplace(FCast::FBuffer::Vector(V.tangent), false);
            B.UV.Emplace(V.u, V.v);
        });
        if (First)
        {
            TArray<int32> Faces;
            for (int32 I = 0; I < 24; ++I)
            {
                B.Colors.Add(FColor(255, 255, 255, 255));
                if (I % 4 == 0)
                {
                    Faces.Add(I);
                    Faces.Add(I + 2);
                    Faces.Add(I + 1);
                    Faces.Add(I);
                    Faces.Add(I + 3);
                    Faces.Add(I + 2);
                }
            }
            Book->CreateMeshSection(0, B.Points, Faces, B.Normals, B.UV, B.Colors, B.Tangents, false);
            Book->SetMaterial(0, Ink);
        }
        else
            Book->UpdateMeshSection(0, B.Points, B.Normals, B.UV, B.Colors, B.Tangents);
        Book->SetVisibility(true);
    }

    void Update(AActor* Owner, FCast& Cast, const FCast::FMaterials& Materials,
                const SeoulCast::Retail::Blocks& Addresses, UMaterialInstanceDynamic* Glass,
                UMaterialInterface* Ink, const FMinimalViewInfo& Out, bool Late)
    {
        using namespace SeoulCast::Retail;
        const double Now = Cast.Street.clock;
        const auto& Eye = Out.Location;
        const auto V = choose(Addresses, {Eye.Y * .01, Eye.X * .01}, Eye.Z * .01,
                              AfterRain::forward(FMath::DegreesToRadians(Out.Rotation.Yaw)),
                              FMath::DegreesToRadians(Out.Rotation.Pitch), Late);
        if (V.weight <= .001)
        {
            Stop(Glass);
            return;
        }
        const auto& W = V.opening;
        if (On && Now >= Last && Now - Last < 1. / 30. && (Previous.center - W.center).length() < .01 &&
            Previous.room == W.room)
            return;
        const auto& Desk = counters[W.room];
        const auto Staff = FJob::sample(W.room, W.finish, Now, V.angle, V.distance);
        FCast::FAppearance Person;
        Person.look = {Staff.person, Staff.style, Desk.fabric, Desk.kit, false, 0, true};
        Person.point = V.floor;
        Person.base = W.height - 1.59;
        Person.yaw = std::atan2(W.normal.x, W.normal.y) + Staff.heading;
        Person.scale = Staff.scale;
        Person.distance = V.distance;
        Person.clock = Now;
        Person.seed = W.finish;
        Person.token = 1;
        // Finish at most one queued build before replacing it. A fast turn
        // or a district jump must never put the old uniform at a new address.
        if (Employee.Pending.IsValid() && Employee.RequestedLook != Person.look)
        {
            Stop(Glass);
            if (!Employee.Pending.IsReady())
                return;
            Employee.Hide();
        }
        if (!Employee.Pending.IsValid() && (!Employee.Mesh || Employee.RequestedLook != Person.look))
        {
            Stop(Glass);
            Employee.Request(Cast.Library, Person, true);
        }
        const bool First = Employee.Pending.IsValid();
        if (First && !Employee.Pending.IsReady())
            return;
        Employee.Update(*Cast.Library, Owner, Materials, Person, First, Now, &Staff);
        if (!Camera)
            Open(Owner, Glass);
        if (!On)
        {
            Employee.Body->SetVisibility(true, true);
            Key->SetVisibility(true);
            Rim->SetVisibility(true);
        }
        Pages(Owner, Ink, W.room, Staff);
        const auto Place = [&](double Side, double Forward, double Height) {
            const auto Q = V.floor + W.axis() * Side + W.normal * Forward;
            return FVector(Q.y * 100., Q.x * 100., (Person.base + Height) * 100.);
        };
        Key->SetWorldLocation(Place(-.67, .93, 2.42));
        Rim->SetWorldLocation(Place(.71, -.64, 2.16));
        Camera->SetWorldLocationAndRotation(
            Eye, FRotator(0., FMath::RadiansToDegrees(std::atan2(-W.normal.x, -W.normal.y)), 0.));
        FMatrix Film = FMatrix::Identity;
        Film.M[0][0] = V.film.sx;
        Film.M[1][1] = V.film.sy;
        Film.M[2][0] = V.film.dx;
        Film.M[2][1] = V.film.dy;
        Film.M[2][2] = 0.;
        Film.M[2][3] = 1.;
        Film.M[3][2] = 18.;
        Film.M[3][3] = 0.;
        Camera->CustomProjectionMatrix = Film;
        Glass->SetVectorParameterValue(
            TEXT("StaffCenter"),
            FLinearColor(float(W.center.y * 100.), float(W.center.x * 100.), float(W.height * 100.), 0.f));
        Glass->SetScalarParameterValue(TEXT("StaffCode"), float(W.room * 256u + W.finish));
        Glass->SetScalarParameterValue(TEXT("StaffOffset"), float(V.offset));
        Glass->SetScalarParameterValue(TEXT("StaffVisible"), float(V.weight));
        Camera->CaptureSceneDeferred();
        On = true;
        Last = Now;
        Previous = W;
    }
};
