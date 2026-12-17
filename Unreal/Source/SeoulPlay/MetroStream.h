#pragma once
#include "CityLife.h"
#include "Dispatch.h"
#include "PhoneHud.h"
#include "Motor.h"
#include "RaceRewind.h"
#include "Signs.h"
#include "ListeningArcade.h"
#include "Podium.h"
#include "RiverStops.h"
#include "HaeonBench.h"
#include "HanStage.h"
#include "PalaceGate.h"
#include "Spire.h"
#include "Hannam.h"
#include "ShopCounter.h"
#include "StationShelter.h"
#include "StationKitchen.h"
#include "TidalBench.h"
#include "Async/Async.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include <set>

// File reads, triangulation buffer expansion and footprint decoding never touch
// UObjects on the worker. Commit one completed tile per frame on the game thread.
struct FSeoulStream
{
    using Key = Metro::Key;
    struct TileData : Metro::Tile
    {
        Metro::Mesh Signs, Canopy, Shoprooms, Pavilion, Diner;
        SeoulCast::Retail::Openings Counters;
    };
    using Result = std::shared_ptr<TileData>;
    Metro::Surface World;
    SeoulCast::Retail::Blocks Frontages;
    Metro::Flow Traffic;
    Metro::Sprint Race;
    Metro::Rival Rival;
    Metro::RaceRewind Replay;
    Metro::Dispatch CourierJob;
    Metro::RoadAtlas Roads;
    Phone::Pad Pad;
    Phone::Hud Hud;
    Phone::Garage Garage;
    Metro::Motor Motor;
    int32 LastAward = 0;
    std::map<Key, UProceduralMeshComponent*> Components;
    std::map<Key, TFuture<Result>> Jobs;
    std::set<Key> Missing;
    Key Center{0, 0};
    static constexpr int Radius = 4;
    static constexpr int32 ShopLayer = Metro::Count + 2;
    static constexpr int32 PavilionLayer = ShopLayer + 1;
    static constexpr int32 DinerLayer = PavilionLayer + 1;
    static Result Read(Key K, int32 SurfaceCount)
    {
        const bool WithShops = SurfaceCount > ShopLayer;
        if (K == Metro::Neon::key)
        {
            auto Tile = std::make_shared<TileData>();
            Metro::Neon::district(*Tile, Tile->Signs);
            return Tile;
        }
        const std::string Name = Metro::filename(K);
        const FString Path = FPaths::ProjectContentDir() / TEXT("Seoul/Metro") / UTF8_TO_TCHAR(Name.c_str());
        TUniquePtr<FArchive> Reader(IFileManager::Get().CreateFileReader(*Path));
        if (!Reader || Reader->TotalSize() < 264)
            return {};
        TArray<uint8> Bytes;
        Bytes.SetNumUninitialized(264);
        Reader->Serialize(Bytes.GetData(), 264);
        Metro::Reader Index{Bytes.GetData(), 264, size_t(4 + 4 * Metro::index(K))};
        const auto Start = Index.dword(), End = Index.dword();
        if (Reader->IsError() || Start < 264 || End <= Start || End > Reader->TotalSize() ||
            End - Start > 2097152)
            return {};
        // Rebase just this table entry into the in-memory slice.
        const uint32 First = 264, Last = 264 + End - Start;
        Bytes.SetNumUninitialized(Last);
        uint8* Entry = Bytes.GetData() + 4 + Metro::index(K) * 4;
        FMemory::Memcpy(Entry, &First, 4);
        FMemory::Memcpy(Entry + 4, &Last, 4);
        Reader->Seek(Start);
        Reader->Serialize(Bytes.GetData() + 264, End - Start);
        static const auto Plan = []() {
            Metro::RoadPlan Data;
            TArray<uint8> Buffer;
            if (!FFileHelper::LoadFileToArray(
                    Buffer, *(FPaths::ProjectContentDir() / TEXT("Seoul/Metro/roadwork.bin"))) ||
                !Data.read(Buffer.GetData(), Buffer.Num()))
                UE_LOG(LogTemp, Fatal, TEXT("SeoulPlay roadwork.bin is missing or invalid"));
            return Data;
        }();
        auto T = std::make_shared<TileData>();
        if (Reader->IsError() || !T->read(K, Bytes.GetData(), Bytes.Num(), Plan))
            return {};
        static const TArray<uint8> Trees = []() {
            TArray<uint8> Grid;
            FFileHelper::LoadFileToArray(Grid, *(FPaths::ProjectContentDir() / TEXT("Seoul/Metro/trees.grid")));
            return Grid;
        }();
        T->greenery(Trees.GetData(), Trees.Num(), &T->Canopy);
        if (WithShops)
        {
            Metro::StreetType::Collection Street;
            Metro::streetLevel(T.get(), T->Signs, &T->Shoprooms, &T->meshes[Metro::Solid], &Street);
            Metro::ListeningArcade::install(*T, T->Shoprooms, Street);
            Metro::Podium::install(*T, T->Shoprooms, Street);
            Metro::RiverStops::install(*T, Street);
            Metro::Haeon::install(*T, Street);
            Metro::HanStage::install(*T, Street);
            T->Counters = SeoulCast::Retail::remember(*T, T->Shoprooms);
            Street.merge(T->Shoprooms);
        }
        else
        {
            Metro::streetLevel(T.get(), T->Signs);
            Metro::StreetType::Collection Unlit;
            Metro::Haeon::install(*T, Unlit);
            Metro::HanStage::install(*T, Unlit);
        }
        Metro::Haeon::demonstrator(*T);
        TArray<uint8> Hero;
        const FString File =
            FPaths::ProjectContentDir() / FString::Printf(TEXT("Seoul/Metro/h_%d_%d.bin"), K.first, K.second);
        if (IFileManager::Get().FileExists(*File))
        {
            if (!FFileHelper::LoadFileToArray(Hero, *File) ||
                !Metro::Architecture::install(*T, Hero.GetData(), Hero.Num()))
                return {};
            Metro::Gates::finish(*T);
        }
        Metro::Hannam::finish(*T);
        Metro::TidalBench::install(*T);
        if (SurfaceCount > PavilionLayer)
            Metro::pavilion(*T, T->Pavilion, T->Canopy);
        if (SurfaceCount > DinerLayer)
        {
            Metro::stationKitchen(*T, T->Diner);
            // Only the last 1024 rows of the diner column are baked for UE.
            for (auto& Vertex : T->Diner.vertices)
            {
                Vertex.u -= static_cast<float>(Civic::Diner);
                Vertex.v = 4.f * Vertex.v - 3.f;
            }
        }
        return T;
    }
    void Add(AActor* Host, const TArray<TObjectPtr<UMaterialInstanceDynamic>>& Mats, Result Data)
    {
        const Key K = Data->key;
        if (Components.count(K))
            return;
        auto* Part = NewObject<UProceduralMeshComponent>(Host);
        Part->SetupAttachment(Host->GetRootComponent());
        Part->SetRelativeLocation(FVector(-Data->south * 100, Data->east * 100, 0));
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCanEverAffectNavigation(false);
        Part->bUseAsyncCooking = true;
        for (int32 Layer = 0; Layer <= DinerLayer && Mats.IsValidIndex(Layer); ++Layer)
        {
            auto& Geo = Layer < Metro::Count     ? Data->meshes[Layer]
                        : Layer == Metro::Count  ? Data->Signs
                        : Layer == ShopLayer     ? Data->Shoprooms
                        : Layer == PavilionLayer ? Data->Pavilion
                        : Layer == DinerLayer    ? Data->Diner
                                                 : Data->Canopy;
            if (Geo.indices.empty())
                continue;
            const int32 N = static_cast<int32>(Geo.vertices.size());
            TArray<FVector> Points, Normals;
            TArray<int32> Faces;
            TArray<FColor> Colors;
            TArray<FVector2D> UV;
            TArray<FProcMeshTangent> Tangents;
            Points.Reserve(N);
            Normals.Init(FVector::ZeroVector, N);
            Colors.Reserve(N);
            UV.Reserve(N);
            Faces.Reserve(static_cast<int32>(Geo.indices.size()));
            for (const auto& V : Geo.vertices)
            {
                Points.Emplace(-V.p.z * 100, V.p.x * 100, V.p.h * 100);
                const uint8 Tag = uint8(V.rgb >> 24);
                const bool Landmark = (Layer == Metro::Solid || Layer == Metro::Office) && Tag >= 2 && Tag <= 15;
                const bool Facade = (Layer == Metro::Wall || Layer == Metro::Office) && Tag >= 16 && Tag <= 239;
                const FColor Raw(uint8(V.rgb >> 16), uint8(V.rgb >> 8), uint8(V.rgb),
                                 Landmark || Facade ? Tag : 255);
                // Preserve the opening span and the exact shop and finish indices.
                Colors.Add(Layer == ShopLayer ? Raw : FLinearColor::FromSRGBColor(Raw).ToFColor(false));
                if (Layer == Metro::Asphalt)
                    UV.Emplace((Data->east + V.p.x) * .18, (Data->south + V.p.z) * .18);
                else
                    UV.Emplace(V.u, V.v);
            }
            for (size_t J = 0; J < Geo.indices.size(); J += 3)
            {
                const int32 A = Geo.indices[J], B = Geo.indices[J + 1], C = Geo.indices[J + 2];
                FVector Normal = FVector::CrossProduct(Points[B] - Points[A], Points[C] - Points[A]);
                if (!Normal.Normalize())
                    continue;
                Normals[A] += Normal;
                Normals[B] += Normal;
                Normals[C] += Normal;
                Faces.Add(A);
                Faces.Add(C);
                Faces.Add(B);
            }
            for (FVector& Normal : Normals)
            {
                if (!Normal.Normalize())
                    Normal = FVector::UpVector;
                const FVector Axis = FMath::Abs(Normal.Z) > .9 ? FVector::RightVector : FVector::UpVector;
                if (Layer == Metro::Asphalt)
                    Tangents.Emplace(FVector::RightVector, false);
                else if (Layer == Metro::Ground)
                    Tangents.Emplace(FVector::VectorPlaneProject(FVector::RightVector, Normal).GetSafeNormal(),
                                     false);
                else
                    Tangents.Emplace(FVector::CrossProduct(Axis, Normal).GetSafeNormal(), false);
            }
            Part->CreateMeshSection(Layer, Points, Faces, Normals, UV, Colors, Tangents, false);
            Part->SetMaterial(Layer, Mats[Layer]);
            Geo = Metro::Mesh{};
        }
        Host->AddInstanceComponent(Part);
        Part->RegisterComponent();
        Components.emplace(K, Part);
        if (!Data->Counters.empty())
            Frontages.emplace(K, std::move(Data->Counters));
        World.tiles.emplace(K, Data);
    }
    int Range(Key K) const
    {
        return std::max(std::abs(K.first - Center.first), std::abs(K.second - Center.second));
    }
    void Retire()
    {
        for (auto It = Components.begin(); It != Components.end();)
        {
            if (Range(It->first) > Radius)
            {
                It->second->DestroyComponent();
                Frontages.erase(It->first);
                World.tiles.erase(It->first);
                It = Components.erase(It);
            }
            else
                ++It;
        }
    }
    bool Jump(int Site, AActor* Host, const TArray<TObjectPtr<UMaterialInstanceDynamic>>& Mats,
              AfterRain::Run& Sim, bool Skyline = false)
    {
        if (Roads.places.empty())
        {
            TArray<uint8> Data;
            if (!FFileHelper::LoadFileToArray(
                    Data, *(FPaths::ProjectContentDir() / TEXT("Seoul/Metro/navigation.bin"))) ||
                !Roads.load(Data.GetData(), Data.Num()))
                return false;
        }
        Traffic.reset(World);
        Replay.reset();
        Race.cancel();
        CourierJob.cancel();
        const auto& S = Metro::sites[Site];
        auto P = Skyline ? Metro::course(Metro::Neon::id).start : Metro::position(S.lat, S.lon);
        Center = Metro::tileOf(P);
        Retire();
        // A fixed 3x3 landing zone gives collision data before controls are enabled.
        for (int I = -1; I <= 1; I++)
            for (int J = -1; J <= 1; J++)
            {
                Key K{Center.first + I, Center.second + J};
                if (Skyline && K != Center)
                    continue;
                if (!World.find(K))
                {
                    auto T = Read(K, Mats.Num());
                    if (!T)
                        return false;
                    Add(Host, Mats, T);
                }
            }
        return World.spawn(P, Sim);
    }
    void Pump(AfterRain::Pos P, AActor* Host, const TArray<TObjectPtr<UMaterialInstanceDynamic>>& Mats)
    {
        Center = Metro::tileOf(P);
        Retire();
        for (auto It = Jobs.begin(); It != Jobs.end(); ++It)
        {
            if (!It->second.IsReady())
                continue;
            auto Data = It->second.Get();
            if (!Data)
                Missing.insert(It->first);
            else if (Range(It->first) <= Radius)
                Add(Host, Mats, Data);
            Jobs.erase(It);
            break;
        }
        for (int D = 0; D <= Radius && Jobs.size() < 3; D++)
        {
            for (int I = -D; I <= D && Jobs.size() < 3; I++)
                for (int J = -D; J <= D && Jobs.size() < 3; J++)
                {
                    Key K{Center.first + I, Center.second + J};
                    if (Range(K) != D || Components.count(K) || Jobs.count(K) || Missing.count(K))
                        continue;
                    const int32 SurfaceCount = Mats.Num();
                    Jobs.emplace(K, Async(EAsyncExecution::ThreadPool,
                                          [K, SurfaceCount]() { return Read(K, SurfaceCount); }));
                }
        }
    }
};
