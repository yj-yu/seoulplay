#include "AfterRain.h"
#include "HAL/FileManager.h"
#include "MetroStream.h"
#include "StreetCastRenderer.h"
#include "ShopCapture.h"
#include "Kismet/GameplayStatics.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"
#include "Misc/CoreDelegates.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Camera/CameraTypes.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, SeoulPlay, "SeoulPlay");

namespace
{
using AfterRain::Pos;
using FValues = TArray<TSharedPtr<FJsonValue>>;
double Num(const FValues& Row, int32 Index)
{
    return Row[Index]->AsNumber();
}
FVector ToWorld(Pos P, double Height = 0)
{
    return FVector(P.y * 100, P.x * 100, Height * 100);
}
FVector XYZ(const FValues& A, int32 Start = 0)
{
    return ToWorld({Num(A, Start), Num(A, Start + 1)}, Num(A, Start + 2));
}
template <class T> T* Outdoor(UWorld* World, FVector P)
{
    AActor* HostActor = World->SpawnActor<AActor>();
    T* Component = NewObject<T>(HostActor);
    Component->SetMobility(EComponentMobility::Movable);
    HostActor->SetRootComponent(Component);
    Component->SetWorldLocation(P);
    HostActor->AddInstanceComponent(Component);
    return Component;
}
} // namespace

#include "PhoneRuntime.inl"

AAfterRainMode::AAfterRainMode()
{
    DefaultPawnClass = ARainPawn::StaticClass();
    HUDClass = ARainHUD::StaticClass();
}
void AAfterRainMode::RestartPlayer(AController* Player)
{
    if (IsValid(Player) && !Player->GetPawn())
        RestartPlayerAtTransform(Player, FTransform::Identity);
}

ARainPawn::ARainPawn()
{
    PrimaryActorTick.bCanEverTick = true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Pivot")));
    Courier = CreateDefaultSubobject<USceneComponent>(TEXT("Courier"));
    Courier->SetupAttachment(RootComponent);
}

UStaticMeshComponent* ARainPawn::Part(const FString& Key, USceneComponent* Parent, FVector Offset)
{
    auto* M = NewObject<UStaticMeshComponent>(this);
    M->SetupAttachment(Parent);
    M->SetRelativeLocation(Offset);
    M->SetMobility(EComponentMobility::Movable);
    M->SetStaticMesh(Assets.FindChecked(Key).Get());
    M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    M->RegisterComponent();
    return M;
}

bool ARainPawn::LoadDistrict()
{
    FString Text;
    TSharedPtr<FJsonObject> City;
    if (!FFileHelper::LoadFileToString(Text, *(FPaths::ProjectContentDir() / TEXT("Seoul/City.json"))))
        return false;
    auto Reader = TJsonReaderFactory<>::Create(Text);
    if (!FJsonSerializer::Deserialize(Reader, City) || !City.IsValid())
        return false;
    const auto& Start = City->GetArrayField(TEXT("start"));
    Sim.car = {Num(Start, 0), Num(Start, 1)};
    const bool MetroPlay = !FParse::Param(FCommandLine::Get(), TEXT("Episode"));
    if (!MetroPlay)
        for (const auto& V : City->GetArrayField(TEXT("blocks")))
        {
            const FValues& A = V->AsArray();
            Sim.map.blocks.push_back({Num(A, 0), Num(A, 1), Num(A, 2), Num(A, 3)});
        }
    TMap<FString, TArray<FTransform>> Batches;
    if (!MetroPlay)
        for (const auto& V : City->GetArrayField(TEXT("nodes")))
        {
            const FValues& A = V->AsArray();
            const FString Key = A[0]->AsString();
            Batches.FindOrAdd(Key).Emplace(FRotator(0, -Num(A, 4), 0), XYZ(A, 1),
                                           FVector(Num(A, 6), Num(A, 5), Num(A, 7)));
            if (Key == TEXT("Lamp") || Key == TEXT("Post") || Key == TEXT("Signal"))
                Sim.map.poles.push_back({Num(A, 1), Num(A, 2)});
        }
    TArray<FString> Required;
    Batches.GetKeys(Required);
    Required.Append({TEXT("Coupe"), TEXT("Wheel"), TEXT("Bus")});
    const auto& Parts = City->GetObjectField(TEXT("parts"))->Values;
    for (const auto& Pair : Parts)
        Required.Add(TEXT("Rider") + Pair.Key);
    for (const FString& Key : Required)
    {
        FString Path = FString::Printf(TEXT("/Game/Baked/SM_%s.SM_%s"), *Key, *Key);
        auto* Asset = LoadObject<UStaticMesh>(nullptr, *Path);
        if (!Asset)
        {
            UE_LOG(LogTemp, Error, TEXT("Missing mesh %s"), *Path);
            return false;
        }
        Assets.Add(Key, Asset);
    }
    for (auto& Pair : Batches)
    {
        AActor* HostActor = GetWorld()->SpawnActor<AActor>();
        auto* Group = NewObject<UInstancedStaticMeshComponent>(HostActor);
        Group->SetMobility(EComponentMobility::Static);
        HostActor->SetRootComponent(Group);
        HostActor->AddInstanceComponent(Group);
        Group->SetStaticMesh(Assets.FindChecked(Pair.Key).Get());
        Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Group->SetCanEverAffectNavigation(false);
        Group->AddInstances(Pair.Value, false, false, false);
        Group->RegisterComponent();
    }
    if (!MetroPlay)
        for (const auto& V : City->GetArrayField(TEXT("lights")))
        {
            const FValues& A = V->AsArray();
            auto* L = Outdoor<UPointLightComponent>(GetWorld(), XYZ(A));
            L->SetCastShadows(false);
            L->SetLightColor(FLinearColor::FromSRGBColor(FColor::FromHex(A[3]->AsString())));
            L->SetIntensityUnits(ELightUnits::Lumens);
            L->SetIntensity(Num(A, 4) * 26);
            L->SetSourceRadius(Num(A, 5) * 19);
            L->SetAttenuationRadius(Num(A, 4) > 100 ? 1450 : 540);
            L->RegisterComponent();
        }
    // Older baked districts retain their original buses until the entire
    // low-floor set is present. Passenger cars use their own wheel pivots.
    if (MetroPlay)
    {
        for (const TCHAR* Label : {TEXT("Cityliner"), TEXT("CoachWheel"), TEXT("CoachGlass")})
        {
            const FString Path = FString::Printf(TEXT("/Game/Baked/SM_%s.SM_%s"), Label, Label);
            if (auto* Model = LoadObject<UStaticMesh>(nullptr, *Path, nullptr, LOAD_NoWarn))
                Assets.Add(Label, Model);
        }
    }
    // Retain the stock pair until both player assets have been imported.
    // The commuter pool below always uses the lighter city meshes.
    auto* Tour =
        LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Baked/SM_CoupeGT.SM_CoupeGT"), nullptr, LOAD_NoWarn);
    auto* Rim =
        LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Baked/SM_WheelGT.SM_WheelGT"), nullptr, LOAD_NoWarn);
    const bool bGrandTour = Tour && Rim;
    if (bGrandTour)
    {
        Assets.Add(TEXT("CoupeGT"), Tour);
        Assets.Add(TEXT("WheelGT"), Rim);
    }
    Chassis = Part(bGrandTour ? TEXT("CoupeGT") : TEXT("Coupe"), RootComponent, FVector::ZeroVector);
    for (int32 i = 0; i < 4; i++)
    {
        const bool Front = i < 2;
        Wheels.Add(Part(bGrandTour ? TEXT("WheelGT") : TEXT("Wheel"), Chassis,
                        FVector(Front ? 142.5 : -142.5, (i % 2 ? -1 : 1) * (Front ? 88. : 90.2), 35.5)));
    }
    for (const int32 Side : {-1, 1})
    {
        auto* Beam = NewObject<USpotLightComponent>(this);
        Beam->SetupAttachment(Chassis);
        Beam->SetRelativeLocation(FVector(239, Side * 71, 64));
        Beam->SetRelativeRotation(FRotator(-6, Side * 3, 0));
        Beam->SetLightColor(FLinearColor(.72, .89, 1));
        Beam->SetIntensityUnits(ELightUnits::Lumens);
        Beam->SetIntensity(1720);
        Beam->SetOuterConeAngle(28);
        Beam->SetInnerConeAngle(11);
        Beam->SetAttenuationRadius(4200);
        Beam->RegisterComponent();
        auto* Red = NewObject<UPointLightComponent>(this);
        Red->SetupAttachment(Chassis);
        Red->SetRelativeLocation(FVector(-247, Side * 71, 68));
        Red->SetLightColor(FLinearColor(1, .008, .019));
        Red->SetIntensityUnits(ELightUnits::Lumens);
        Red->SetIntensity(108);
        Red->SetAttenuationRadius(218);
        Red->SetCastShadows(false);
        Red->RegisterComponent();
    }
    for (const auto& Pair : Parts)
        Limbs.Add(Pair.Key, Part(TEXT("Rider") + Pair.Key, Courier, XYZ(Pair.Value->AsArray())));
    for (const auto& Pair : Parts)
    {
        const FString& Name = Pair.Key;
        const FString Side = Name.Right(1);
        FString Parent;
        if (Name.StartsWith(TEXT("Boot")))
            Parent = TEXT("Knee") + Side;
        if (Name.StartsWith(TEXT("Knee")))
            Parent = TEXT("Hip") + Side;
        if (Name.StartsWith(TEXT("Glove")))
            Parent = TEXT("Arm") + Side;
        if (Name.StartsWith(TEXT("Arm")) || Name == TEXT("Helmet"))
            Parent = TEXT("Jacket");
        if (!Parent.IsEmpty())
            Limbs.FindChecked(Name)->AttachToComponent(Limbs.FindChecked(Parent).Get(),
                                                       FAttachmentTransformRules::KeepWorldTransform);
    }
    if (MetroPlay)
    {
        Stream = MakeShared<FSeoulStream>();
        for (const TCHAR* Label :
             {TEXT("Ground"), TEXT("Wall"), TEXT("Office"), TEXT("Solid"), TEXT("Asphalt"), TEXT("Water"),
              TEXT("StreetSigns"), TEXT("SeoulTrees"), TEXT("Shoprooms"), TEXT("Pavilion"), TEXT("Diner")})
        {
            FString AssetPath = FString::Printf(TEXT("/Game/Baked/M_Metro_%s.M_Metro_%s"), Label, Label);
            auto* Base = LoadObject<UMaterialInterface>(nullptr, *AssetPath);
            // Window and station layers are optional in earlier baked cities.
            if (!Base && Surfaces.Num() >= FSeoulStream::ShopLayer)
                break;
            if (!Base)
                return false;
            Surfaces.Add(UMaterialInstanceDynamic::Create(Base, this));
        }
        Atlas = LoadObject<UTexture2D>(nullptr, TEXT("/Game/Baked/T_SeoulMap.T_SeoulMap"));
        if (!Atlas)
            return false;
        TouchLayout = PLATFORM_IOS || FParse::Param(FCommandLine::Get(), TEXT("Touch"));
        PhoneAtlas = LoadObject<UTexture2D>(nullptr, TEXT("/Game/Baked/T_PhoneHud.T_PhoneHud"));
        if (!PhoneAtlas)
            return false;
        Site = 3;
        LoadProfile();
        const int32 PaintSlot = Chassis->GetMaterialIndex(TEXT("Paint"));
        const int32 BrakeSlot = Chassis->GetMaterialIndex(TEXT("Brake"));
        if (PaintSlot != INDEX_NONE)
            Finish = Chassis->CreateDynamicMaterialInstance(PaintSlot);
        if (BrakeSlot != INDEX_NONE)
            Tail = Chassis->CreateDynamicMaterialInstance(BrakeSlot);
        Repaint();
        Travel(Site);
        if (!Failure.IsEmpty())
            return false;
    }
    for (size_t i = 0; i < Sim.buses.size(); i++)
        Buses.Add(Part(TEXT("Bus"), RootComponent, FVector::ZeroVector));
    return true;
}

void ARainPawn::SetLights()
{
    auto* Sky = Outdoor<USkyAtmosphereComponent>(GetWorld(), FVector::ZeroVector);
    Sky->RegisterComponent();
    Sun = Outdoor<UDirectionalLightComponent>(GetWorld(), FVector::ZeroVector);
    Sun->SetAtmosphereSunLight(true);
    Sun->RegisterComponent();
    Fill = Outdoor<USkyLightComponent>(GetWorld(), FVector(0, 0, 12800));
    Fill->RegisterComponent();
    Mist = Outdoor<UExponentialHeightFogComponent>(GetWorld(), FVector::ZeroVector);
    Mist->SetStartDistance(920);
    Mist->RegisterComponent();
    if (!Stream)
    {
        Weather = 1;
        Golden = 1;
    }
    Climate(5);
    Fill->RecaptureSky();
}
namespace
{
FVector2D MapPin(AfterRain::Pos P, float W, float H)
{
    const float Scale = .96f * FMath::Min(W, H);
    return FVector2D(W * .5 + Scale * P.x / 40000., H * .5 - Scale * P.y / 40000.);
}
AfterRain::Pos Place(int32 Id)
{
    const auto& S = Metro::sites[Id];
    return Metro::position(S.lat, S.lon);
}
} // namespace
void ARainPawn::MapControls(APlayerController* PC)
{
    if (Metro::tileOf(Sim.car) == Metro::Neon::key)
        return;
    auto Press = [&](const FKey& K) { return PC->WasInputKeyJustPressed(K); };
    bool Select = false, Exit = Press(EKeys::M);
    if (!MapOpen)
    {
        if (!Exit)
            return;
        double Near = 1.e20;
        for (int32 I = Metro::DistrictStart; I < Metro::SiteCount; I++)
        {
            const double D = (Place(I) - (Flying ? Drone : Sim.player())).length();
            if (D < Near)
            {
                Near = D;
                Destination = I;
            }
        }
        MapOpen = true;
        PC->bShowMouseCursor = true;
        FInputModeGameAndUI Mode;
        Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        Mode.SetHideCursorDuringCapture(false);
        PC->SetInputMode(Mode);
        return;
    }
    if (Press(EKeys::Right) || Press(EKeys::Down))
        Destination = Destination + 1 == Metro::SiteCount ? Metro::DistrictStart : Destination + 1;
    if (Press(EKeys::Left) || Press(EKeys::Up))
        Destination = Destination == Metro::DistrictStart ? Metro::SiteCount - 1 : Destination - 1;
    Select = Press(EKeys::Enter);
    if (Press(EKeys::LeftMouseButton))
    {
        float X, Y;
        int32 W, H;
        PC->GetViewportSize(W, H);
        if (PC->GetMousePosition(X, Y))
        {
            double Near = .065 * FMath::Min(W, H);
            for (int32 I = Metro::DistrictStart; I < Metro::SiteCount; I++)
            {
                auto D = (MapPin(Place(I), W, H) - FVector2D(X, Y)).Size();
                if (D < Near)
                {
                    Near = D;
                    Destination = I;
                    Select = true;
                }
            }
        }
    }
    if (Select || Exit || Press(EKeys::Escape))
    {
        PC->bShowMouseCursor = false;
        PC->SetInputMode(FInputModeGameOnly());
        MapOpen = false;
        if (Select)
            Travel(Destination);
    }
}
void ARainPawn::Travel(int32 Target, bool Skyline)
{
    Site = Target;
    LampTimer = 0;
    Flying = false;
    if (!Stream->Jump(Site, this, Surfaces, Sim, Skyline))
    {
        Failure = TEXT("Map data unavailable. Check Content/Seoul/Metro.");
        return;
    }
    Look = Sim.yaw;
    Pitch = .146;
    Hold = 0;
    View = 0;
}
void ARainPawn::Climate(float Delta)
{
    const double Blend = 1. - std::exp(-Delta * 2.);
    const double Previous = Rain, PriorSun = Golden, PriorNight = Night;
    Night += ((Weather == 3 ? 1. : 0.) - Night) * Blend;
    Rain += ((Weather == 2 ? 1. : 0.) - Rain) * Blend;
    Golden += ((Weather == 1 ? 1. : 0.) - Golden) * Blend;
    if (Delta < 1 &&
        std::abs(Rain - Previous) + std::abs(Golden - PriorSun) + std::abs(Night - PriorNight) < .00001)
        return;
    Sun->SetWorldRotation(FRotator(-47 + 39 * Golden + 12 * Rain, 143 - 23 * Golden, 0));
    Sun->SetLightColor(FLinearColor(1 - .32 * Rain - .6 * Night, .966 - .51 * Golden - .17 * Rain - .39 * Night,
                                    .90 - .69 * Golden + .10 * Rain + .1 * Night));
    Sun->SetIntensity(float(59. - 50. * Golden - 54. * Rain - 58.42 * Night));
    Fill->SetIntensity(float(1.18 + .3 * Rain - .75 * Night));
    Mist->SetFogDensity(float(.005 + .021 * Golden + .052 * Rain + .013 * Night));
    Mist->SetFogHeightFalloff(.19f);
    Mist->SetFogInscatteringColor(FLinearColor(
        .16 + .25 * Golden - .15 * Night, .26 + .025 * Golden - .24 * Night, .39 - .2 * Golden - .33 * Night));
    if (Stream)
    {
        Surfaces[Metro::Ground]->SetScalarParameterValue(TEXT("Wetness"), float(Rain + .5 * Golden));
        Surfaces[Metro::Asphalt]->SetScalarParameterValue(TEXT("Wetness"), float(Rain + .57 * Night));
        Surfaces[Metro::Solid]->SetScalarParameterValue(TEXT("Wetness"), float(Rain));
        if (Surfaces.IsValidIndex(FSeoulStream::PavilionLayer))
        {
            auto* Boards = Surfaces[FSeoulStream::PavilionLayer].Get();
            Boards->SetScalarParameterValue(TEXT("Weather"), float(Weather));
            Boards->SetScalarParameterValue(TEXT("Night"), float(Night));
        }
        for (int32 Layer : {Metro::Wall, Metro::Office, Metro::Solid})
            Surfaces[Layer]->SetScalarParameterValue(TEXT("Night"), float(Night + .26 * Golden));
        if (Surfaces.IsValidIndex(FSeoulStream::ShopLayer))
        {
            auto* Glass = Surfaces[FSeoulStream::ShopLayer].Get();
            Glass->SetScalarParameterValue(TEXT("Night"), float(Night + .37 * Golden + .21 * Rain));
            Glass->SetScalarParameterValue(TEXT("Wetness"), float(Rain));
        }
    }
    if (Delta < 1 &&
        std::max({std::abs(Previous - Rain), std::abs(PriorSun - Golden), std::abs(PriorNight - Night)}) <
            .001 &&
        std::max({std::abs(Previous - Rain), std::abs(PriorSun - Golden), std::abs(PriorNight - Night)}) >=
            .001 * (1 - Blend))
        Fill->RecaptureSky();
}
void ARainPawn::StreetLights(float Delta)
{
    LampTimer -= Delta;
    if (LampTimer > 0)
        return;
    LampTimer = .125;
    int32 Used = 0;
    if (Night > .01 && !Flying)
    {
        const auto Here = Sim.player();
        std::vector<std::pair<double, FVector>> Nearby;
        Stream->World.nearby(Here, 112, [&](const Metro::Tile& Tile, float X, float Z) {
            for (const auto& Bulb : Tile.bulbs)
            {
                double D = std::hypot(Bulb.x - X, Bulb.z - Z);
                if (D < 112)
                    Nearby.emplace_back(D, ToWorld({Tile.east + Bulb.x, -Tile.south - Bulb.z}, Bulb.h - .12));
            }
        });
        std::sort(Nearby.begin(), Nearby.end(), [](const auto& A, const auto& B) { return A.first < B.first; });
        for (const auto& Pair : Nearby)
        {
            if (Used >= 14)
                break;
            if (Lamps.Num() == Used)
            {
                auto* Lamp = NewObject<UPointLightComponent>(this);
                Lamp->SetMobility(EComponentMobility::Movable);
                Lamp->SetIntensityUnits(ELightUnits::Lumens);
                Lamp->SetAttenuationRadius(2530);
                Lamp->SetCastShadows(false);
                Lamp->SetLightColor(FLinearColor(1.f, .76f, .48f));
                Lamp->RegisterComponent();
                Lamps.Add(Lamp);
            }
            auto* Lamp = Lamps[Used++].Get();
            Lamp->SetVisibility(true);
            Lamp->SetWorldLocation(Pair.second);
            Lamp->SetIntensity(float(8100. * Night * std::clamp((112. - Pair.first) / 38., 0., 1.)));
        }
    }
    while (Used < Lamps.Num())
        Lamps[Used++]->SetVisibility(false);
}
void ARainPawn::BeginPlay()
{
    Super::BeginPlay();
    if (!LoadDistrict())
    {
        if (Failure.IsEmpty())
            Failure = TEXT("Missing city content. Run Build.ps1 to import the Blender meshes.");
        return;
    }
    SetLights();
    if (Stream)
    {
        if (!PLATFORM_IOS)
        {
            StreetCast = MakeShared<FSeoulCastRenderer>();
            if (!StreetCast->Load(CastMaterials))
            {
                UE_LOG(LogTemp, Warning, TEXT("Cast art missing. Run Build.ps1 to rebuild the character materials."));
                StreetCast.Reset();
                CastMaterials.Reset();
            }
            else if (Surfaces.IsValidIndex(FSeoulStream::ShopLayer))
            {
                ShopPaper =
                    LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Baked/M_Metro_Folios.M_Metro_Folios"));
                if (ShopPaper)
                    CounterStage = MakeShared<FSeoulShopCapture>();
            }
        }
        FCoreDelegates::ApplicationWillDeactivateDelegate.AddUObject(this, &ARainPawn::SuspendGame);
        StartAudio();
    }
    Animate();
}

void ARainPawn::Tick(float Delta)
{
    Super::Tick(Delta);
    APlayerController* PC = Cast<APlayerController>(GetController());
    if (!PC || !Failure.IsEmpty())
        return;
    AfterRain::Controls Keys;
    double Climb = 0;
    if (TouchLayout)
    {
        if (!TouchControls(PC, Delta, Keys, Climb))
            return;
    }
    else if (Stream)
    {
        auto Press = [&](const FKey& Key) { return PC->WasInputKeyJustPressed(Key); };
        auto& Pad = Stream->Pad;
        if (CaseOpen)
        {
            auto& Job = Stream->CourierJob;
            auto& Book = Job.book;
            if (Press(EKeys::Escape) || Press(EKeys::B))
                CaseOpen = false;
            else if (Book.decide())
            {
                if (Press(EKeys::One) || Press(EKeys::Two))
                {
                    Book.choose(Press(EKeys::One));
                    Persist();
                }
            }
            else if (Press(EKeys::Enter) || Press(EKeys::SpaceBar))
            {
                CaseOpen = false;
                if (!Book.ended() && Press(EKeys::SpaceBar) && (!(Job.active && Job.story) || Job.inbound()))
                {
                    Travel(Book.lead().site);
                    if (!Failure.IsEmpty() || !Job.begin(Site, Sim, true))
                        Failure = TEXT("Investigation unavailable");
                    Look = Sim.yaw;
                }
                else if (!Book.ended() && !(Job.active && Job.story))
                {
                    if (Flying)
                        ToggleFlight();
                    if (Metro::tileOf(Sim.car) == Metro::Neon::key)
                        Travel(3);
                    Stream->Replay.reset();
                    Stream->Race.cancel();
                    if (!Job.navigate(Stream->Roads, Sim))
                        Failure = TEXT("No route to the investigation");
                }
            }
            MixEngine(false, false);
            return;
        }
        if (!MapOpen && Pad.page == Phone::Page::Road && Press(EKeys::B))
        {
            CaseOpen = true;
            return;
        }
        if (Pad.page == Phone::Page::Garage)
        {
            Pad.notice = std::max(0., Pad.notice - Delta);
            if (Press(EKeys::Right) || Press(EKeys::Left))
            {
                Pad.paint = (Pad.paint + (Press(EKeys::Right) ? 1 : 5)) % 6;
                Pad.notice = 0;
            }
            if (Press(EKeys::Escape) || Press(EKeys::G))
                Pad.open(Phone::Page::Road);
            if (Press(EKeys::Enter))
            {
                if (Stream->Garage.equip(Pad.paint, Stream->CourierJob))
                {
                    Repaint();
                    Persist();
                    Pad.open(Phone::Page::Road);
                }
                else
                    Pad.flash(2);
            }
            MixEngine(false, false);
            return;
        }
        if (!MapOpen && Press(EKeys::G))
        {
            Pad.paint = Stream->Garage.selected;
            Pad.notice = 0;
            Pad.open(Phone::Page::Garage);
            return;
        }
        if (!MapOpen && Press(EKeys::N))
        {
            Pad.muted = !Pad.muted;
            Persist();
        }
        if (!MapOpen && Press(EKeys::P))
        {
            int32 Color = Stream->Garage.selected;
            do
            {
                Color = (Color + 1) % 6;
            } while (!Stream->Garage.has(Color));
            Stream->Garage.selected = Color;
            Repaint();
            Persist();
        }
        MapControls(PC);
        if (MapOpen || !Failure.IsEmpty())
        {
            MixEngine(false, false);
            return;
        }
    }
    if (PC->WasInputKeyJustPressed(EKeys::T))
        Weather = (Weather + 1) % 4;
    Climate(Delta);
    if (Stream)
    {
        const FKey Stops[] = {EKeys::One, EKeys::Two,   EKeys::Three, EKeys::Four, EKeys::Five,
                              EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine};
        for (int32 I = 0; I < 9; I++)
            if (PC->WasInputKeyJustPressed(Stops[I]))
                Travel(I);
        auto& Race = Stream->Race;
        const FKey Courses[] = {EKeys::F1, EKeys::F2, EKeys::F3, EKeys::F4, EKeys::F5};
        for (int32 I = 0; I < Metro::TotalEvents; I++)
            if (PC->WasInputKeyJustPressed(Courses[I]))
                BeginSprint(I);
        if (PC->WasInputKeyJustPressed(EKeys::J))
            BeginSprint((Race.id + (Race.finished ? 1 : 0)) % Metro::TotalEvents);
        if (PC->WasInputKeyJustPressed(EKeys::K))
            ToggleJob();
        if (PC->WasInputKeyJustPressed(EKeys::V))
            ToggleFlight();
        if (PC->WasInputKeyJustPressed(EKeys::R))
            Travel(Site);
        Stream->Pump(Flying ? Drone : Sim.player(), this, Surfaces);
        StreetLights(Delta);
        if (!Failure.IsEmpty())
            return;
    }
    if (!Flying && (!Stream || !Stream->Race.active) && PC->WasInputKeyJustPressed(EKeys::F))
        Use();
    if (!Stream && PC->WasInputKeyJustPressed(EKeys::R))
    {
        Sim.reset();
        Look = 0;
        Pitch = .137;
        Hold = 0;
    }
    if (PC->WasInputKeyJustPressed(EKeys::C))
        View = (View + 1) % 3;
    if (PC->WasInputKeyJustPressed(EKeys::H))
        HideUI = !HideUI;
    float X = 0, Y = 0;
    if (!TouchLayout)
        PC->GetInputMouseDelta(X, Y);
    if (FMath::Abs(X) + FMath::Abs(Y) > .01f)
    {
        Look += X * .0031;
        Pitch = FMath::Clamp(Pitch - Y * .0027, -.18, .85);
        Hold = 1.34;
    }
    Hold -= Delta;
    if (!Flying && Sim.driving && Hold <= 0)
    {
        Look += FMath::FindDeltaAngleRadians(Look, Sim.yaw) * (1 - std::exp(-Delta * 6.3));
        Pitch += (.153 - Pitch) * (1 - std::exp(-Delta * 4.7));
    }
    if (!TouchLayout)
    {
        Keys.gas = PC->IsInputKeyDown(EKeys::W) - PC->IsInputKeyDown(EKeys::S);
        Keys.turn = PC->IsInputKeyDown(EKeys::D) - PC->IsInputKeyDown(EKeys::A);
        Keys.boost = PC->IsInputKeyDown(EKeys::LeftShift);
        Keys.brake = PC->IsInputKeyDown(EKeys::SpaceBar);
        Climb = PC->IsInputKeyDown(EKeys::E) - PC->IsInputKeyDown(EKeys::Q);
    }
    Keys.view = Look;
    if (Flying)
    {
        const double TravelM = (Keys.boost ? 240. : 54.) * std::min(.1f, Delta);
        const auto Next =
            Drone + (AfterRain::forward(Look) * Keys.gas + AfterRain::right(Look) * Keys.turn) * TravelM;
        if (Stream->World.find(Metro::tileOf(Next)))
            Drone = Next;
        Altitude = FMath::Clamp(Altitude + Climb * TravelM, Stream->World.elevation(Drone) + 2., 1450.);
        return;
    }
    if (Stream && !Stream->World.find(Metro::tileOf(Sim.player())))
        return;
    if (Stream)
    {
        if (!Stream->Race.active && Metro::tileOf(Sim.car) != Metro::Neon::key)
            Stream->Traffic.tick(Stream->World, Sim, Delta);
        Surfaces[Metro::Solid]->SetScalarParameterValue(TEXT("SignalSeconds"), float(Stream->Traffic.elapsed));
        const double Before = Sim.velocity;
        const bool WasRacing = Stream->Race.active;
        const bool Braking = Keys.brake || Keys.gas * Before < 0;
        if (PC->WasInputKeyJustPressed(EKeys::Z) || PC->WasInputKeyJustPressed(EKeys::Gamepad_RightShoulder))
            Stream->Replay.press(Stream->Race);
        auto GridSignal = [&]() {
            if (Stream->Race.id == Metro::Neon::id)
                Surfaces[Metro::Solid]->SetScalarParameterValue(TEXT("GridLights"),
                                                                float(Stream->Race.gridLights()));
        };
        if (Stream->Replay.tick(Stream->Race, Sim, Stream->Rival, Delta))
        {
            GridSignal();
            Look = Sim.yaw;
            Pitch = .153;
            Hold = 0;
            if (Tail)
                Tail->SetScalarParameterValue(TEXT("BrakePower"), 3.f);
            MixEngine(false, false);
            UpdateTraffic();
            Animate();
            return;
        }
        Stream->Race.advance(Sim, Keys, Delta);
        GridSignal();
        if (WasRacing)
        {
            Stream->Rival.tick(Stream->Race, Delta);
            Stream->Replay.remember(Stream->Race, Sim, Stream->Rival);
        }
        if (WasRacing && Stream->Race.finished)
        {
            Stream->LastAward = Stream->Garage.award(Stream->Race, Stream->CourierJob);
            Persist();
        }
        if (Tail)
            Tail->SetScalarParameterValue(TEXT("BrakePower"), Braking ? 32.f : 3.f);
        MixEngine(Braking, std::abs(Sim.velocity - Before) > 6);
        const bool Inbound = Stream->CourierJob.inbound();
        Stream->CourierJob.update(Sim, Delta, &Stream->Roads);
        if (Inbound && !Stream->CourierJob.inbound())
            Site = Stream->CourierJob.site;
        UpdateTraffic();
    }
    else
        Sim.advance(Keys, Delta);
    Animate();
}

void ARainPawn::UpdateTraffic()
{
    int32 CarsUsed = 0, BusCount = 0;
    const bool bCoach = Assets.Contains(TEXT("Cityliner")) && Assets.Contains(TEXT("CoachWheel")) &&
                        Assets.Contains(TEXT("CoachGlass"));
    // Use the traffic mesh pool without adding a collision object to the race.
    const auto& Driver = Stream->Rival.car;
    const double Range = (Sim.car - Driver.car).length();
    const bool Show =
        Stream->Race.active && Stream->Rival.clock.active && Range < 520. && Stream->Rival.clearOf(Sim);
    Metro::Flow::Car Challenger{};
    if (Show)
    {
        Challenger.p = Driver.car;
        Challenger.yaw = Driver.yaw;
        Challenger.roll = Driver.roll;
        Challenger.h = Driver.carZ;
        Challenger.paint = 1;
        auto Nose = AfterRain::forward(Driver.yaw) * 1.425;
        Challenger.path.h0 = Sim.map.height(Driver.car - Nose, Driver.carZ);
        Challenger.path.h1 = Sim.map.height(Driver.car + Nose, Driver.carZ);
        Challenger.path.len = 2.85;
    }
    const auto& Pool = Stream->Traffic.cars;
    for (size_t Index = 0; Index < Pool.size() + size_t(Show); ++Index)
    {
        const auto& Car = Index < Pool.size() ? Pool[Index] : Challenger;
        UStaticMeshComponent* Body;
        if (Car.bus)
        {
            if (CityBuses.Num() == BusCount)
            {
                auto* Model = Part(bCoach ? TEXT("Cityliner") : TEXT("Bus"), RootComponent, FVector::ZeroVector);
                CityBuses.Add(Model);
                if (bCoach)
                {
                    auto* Windows = Part(TEXT("CoachGlass"), Model, FVector::ZeroVector);
                    Windows->SetCastShadow(false);
                    int32 RouteSlot = Model->GetMaterialIndex(TEXT("RouteE"));
                    int32 TailSlot = Model->GetMaterialIndex(TEXT("Brake"));
                    RoutePanels.Add(RouteSlot == INDEX_NONE ? nullptr :
                                    Model->CreateDynamicMaterialInstance(RouteSlot));
                    CoachTails.Add(TailSlot == INDEX_NONE ? nullptr :
                                   Model->CreateDynamicMaterialInstance(TailSlot));
                    for (int32 I = 0; I < 4; ++I)
                        CoachWheels.Add(Part(TEXT("CoachWheel"), Model,
                                             FVector(I < 2 ? 283. : -283., I % 2 ? -105.4 : 105.4, 45.)));
                }
            }
            if (bCoach)
            {
                if (RoutePanels[BusCount])
                    RoutePanels[BusCount]->SetScalarParameterValue(TEXT("LineOffset"), (Car.paint % 4) * .125f);
                if (CoachTails[BusCount])
                    CoachTails[BusCount]->SetScalarParameterValue(TEXT("BrakePower"),
                                                                  Car.speed < Car.cruise - 1 ? 5.f : 1.15f);
                const double Roll = -FMath::RadiansToDegrees(Car.roll * (.355 / .45));
                for (int32 I = 0; I < 4; ++I)
                    CoachWheels[BusCount * 4 + I]->SetRelativeRotation(FRotator(Roll, 0, 0));
            }
            Body = CityBuses[BusCount++].Get();
        }
        else
        {
            if (Commuters.Num() == CarsUsed)
            {
                auto* Model = Part(TEXT("Coupe"), RootComponent, FVector::ZeroVector);
                Commuters.Add(Model);
                int32 PaintSlot = Model->GetMaterialIndex(TEXT("Paint"));
                TrafficPaints.Add(PaintSlot == INDEX_NONE ? nullptr
                                                          : Model->CreateDynamicMaterialInstance(PaintSlot));
                for (int I = 0; I < 4; ++I)
                    Tyres.Add(
                        Part(TEXT("Wheel"), Model,
                             FVector(I < 2 ? 142.5 : -142.5, (I % 2 ? -1 : 1) * (I < 2 ? 88. : 90.2), 35.5)));
            }
            for (int I = 0; I < 4; ++I)
                Tyres[CarsUsed * 4 + I]->SetRelativeRotation(
                    FRotator(-FMath::RadiansToDegrees(Car.roll), 0, 0));
            if (TrafficPaints[CarsUsed])
                TrafficPaints[CarsUsed]->SetVectorParameterValue(TEXT("BodyColor"),
                                                                 SeoulColor(Phone::Garage::colors[Car.paint]));
            Body = Commuters[CarsUsed++].Get();
        }
        Body->SetVisibility(true, true);
        Body->SetWorldLocationAndRotation(
            ToWorld(Car.p, Car.h + .015),
            FRotator(FMath::RadiansToDegrees(std::atan2(Car.path.h1 - Car.path.h0, Car.path.len)),
                     FMath::RadiansToDegrees(Car.yaw), 0));
    }
    for (int32 I = CarsUsed; I < Commuters.Num(); ++I)
        Commuters[I]->SetVisibility(false, true);
    for (int32 I = BusCount; I < CityBuses.Num(); ++I)
        CityBuses[I]->SetVisibility(false, true);
}

void ARainPawn::Animate()
{
    const auto Nose = AfterRain::forward(Sim.yaw) * 1.425;
    const double Front = Sim.map.height(Sim.car + Nose, Sim.carZ),
                 Rear = Sim.map.height(Sim.car - Nose, Sim.carZ);
    const double Slope =
        Stream ? FMath::Clamp(FMath::RadiansToDegrees(std::atan2(Front - Rear, 2.85)), -18., 18.) : 0.;
    Chassis->SetWorldLocationAndRotation(
        ToWorld(Sim.car, Sim.map.height(Sim.car, Sim.carZ) + .005),
        FRotator(Slope, FMath::RadiansToDegrees(Sim.yaw), Sim.steer * Sim.velocity * .077));
    for (int32 i = 0; i < Wheels.Num(); i++)
        Wheels[i]->SetRelativeRotation(
            FRotator(-FMath::RadiansToDegrees(Sim.roll), i < 2 ? Sim.steer * 25 : 0, 0));
    for (int32 i = 0; i < Buses.Num(); i++)
        Buses[i]->SetWorldLocationAndRotation(ToWorld(Sim.buses[i].p),
                                              FRotator(0, FMath::RadiansToDegrees(Sim.buses[i].yaw), 0));
    const bool ShowSelf = !Sim.driving && View != 2;
    const bool Dressed = StreetCast && Stream &&
                         StreetCast->Tick(this, CastMaterials, Stream->World, Sim,
                                          GetWorld()->GetDeltaSeconds(), ShowSelf, Weather == 2);
    bool AtEye = false;
    if (StreetCast && Stream)
    {
        const bool Walking = ShowSelf && !Flying && View == 0;
        int32 Width = 0, Height = 0;
        if (Walking)
            if (auto* PC = Cast<APlayerController>(GetController()))
                PC->GetViewportSize(Width, Height);
        const double Aspect = Width > 0 && Height > 0 ? double(Width) / Height : 16. / 9.;
        AtEye = StreetCast->ComposeWalk(Stream->World, Sim, Walking, Look, Pitch, Aspect);
    }
    Courier->SetVisibility(ShowSelf && !Dressed && !AtEye, true);
    if (Sim.driving || Dressed)
        return;
    const double Amount = FMath::Min(1., Sim.walkSpeed * .22);
    Courier->SetWorldLocationAndRotation(
        ToWorld(Sim.walker,
                Sim.map.height(Sim.walker, Sim.walkerZ) + Amount * .043 * std::abs(std::sin(Sim.stride))),
        FRotator(0, FMath::RadiansToDegrees(Sim.heading), 0));
    for (int32 i = 0; i < 2; i++)
    {
        const FString S = i ? TEXT("R") : TEXT("L");
        const double Sign = i ? 1. : -1.;
        const double Swing = Amount * Sign * std::sin(Sim.stride);
        const double Lift = Amount * FMath::Max(0., -Sign * std::cos(Sim.stride));
        Limbs.FindChecked(TEXT("Hip") + S)
            ->SetRelativeRotation(FRotator(47 * Swing + Amount * 11, 0, 3 * Sign));
        Limbs.FindChecked(TEXT("Knee") + S)->SetRelativeRotation(FRotator(-62 * Lift, 0, 0));
        Limbs.FindChecked(TEXT("Boot") + S)->SetRelativeRotation(FRotator(20 * Lift, 0, 0));
        Limbs.FindChecked(TEXT("Arm") + S)->SetRelativeRotation(FRotator(-38 * Swing, 0, 6 * Sign));
        Limbs.FindChecked(TEXT("Glove") + S)->SetRelativeRotation(FRotator(13 + Amount * 43, 0, 0));
    }
}
void ARainPawn::CalcCamera(float Delta, FMinimalViewInfo& Out)
{
    if (!Failure.IsEmpty())
    {
        Super::CalcCamera(Delta, Out);
        return;
    }
    if (Flying)
    {
        if (CounterStage)
            CounterStage->Stop(Surfaces[FSeoulStream::ShopLayer].Get());
        Out.Location = ToWorld(Drone, Altitude);
        Out.Rotation = FRotator(-FMath::RadiansToDegrees(Pitch), FMath::RadiansToDegrees(Look), 0);
        Out.FOV = 66;
        return;
    }
    if (!Sim.driving && View == 0 && StreetCast && StreetCast->Shoulder.active)
    {
        const auto& Shot = StreetCast->CameraShot;
        Out.Location = ToWorld(Shot.eye, Shot.height);
        Out.Rotation = FRotator(-FMath::RadiansToDegrees(Shot.down), FMath::RadiansToDegrees(Shot.yaw), 0.);
        Out.FOV = float(FMath::RadiansToDegrees(2. * std::atan(StreetCast->WidthToHeight / Shot.lens)));
    }
    else
    {
        Pos P = Sim.player();
        Pos Forward = AfterRain::forward(Look);
        const double Length =
            View == 2 ? 0. : (Sim.driving ? (View == 1 ? 10. : 6.54) : (View == 1 ? 5.37 : 3.77));
        double Dist = 0;
        for (double R = .12; R <= Length; R += .12)
        {
            if (!Sim.map.clear(P - Forward * R, .41, true))
                break;
            Dist = R;
        }
        double Eye = Sim.driving ? 1.15 : 1.36;
        if (View == 2)
        {
            Eye = Sim.driving ? 1.425 : 1.65;
            if (Sim.driving)
                P = P + AfterRain::forward(Sim.yaw) * .66;
        }
        Out.Location =
            ToWorld(P - Forward * Dist, FMath::Max(.38, Eye + Sim.ground(P) + std::tan(Pitch) * Dist));
        Out.Rotation = FRotator(-FMath::RadiansToDegrees(Pitch), FMath::RadiansToDegrees(Look), 0);
        Out.FOV = static_cast<float>(78 + std::abs(Sim.velocity) * .23 + (Sim.boosting ? 4 : 0));
    }
    Out.PostProcessBlendWeight = 1.f;
    auto& FX = Out.PostProcessSettings;
    FX.bOverride_BloomIntensity = true;
    FX.BloomIntensity = .53f;
    FX.bOverride_VignetteIntensity = true;
    FX.VignetteIntensity = .28f;
    FX.bOverride_AutoExposureBias = true;
    FX.AutoExposureBias = .27f;
    if (CounterStage && Stream && StreetCast)
        CounterStage->Update(this, *StreetCast, CastMaterials, Stream->Frontages,
                             Surfaces[FSeoulStream::ShopLayer].Get(), ShopPaper.Get(), Out, Weather == 3);
}

void ARainHUD::DrawHUD()
{
    Super::DrawHUD();
    const auto* P = Cast<ARainPawn>(GetOwningPawn());
    if (!P || !Canvas)
        return;
    if (!P->Failure.IsEmpty())
    {
        DrawText(P->Failure, FLinearColor::Red, 30, 60);
        return;
    }
    const auto& S = P->Sim;
    const float W = Canvas->SizeX, H = Canvas->SizeY;
    const float K = FMath::Clamp(W / 1440.f, .76f, 1.65f);
    const FLinearColor Lime(.65f, 1, .081f), Ink(.006f, .016f, .029f, .83f);
    if (P->CaseOpen && P->Stream)
    {
        const auto& Book = P->Stream->CourierJob.book;
        float L = W * .5f - 408 * K, Top = H * .5f - 155 * K;
        DrawRect(Ink, L, Top, 816 * K, 310 * K);
        DrawRect(Lime, L, Top, 816 * K, 4 * K);
        auto Line = [&](FString T, float Y, FLinearColor Color) {
            DrawText(T, Color, L + 28 * K, Top + Y * K, GEngine->GetMediumFont(), 1.26f * K);
        };
        Line(FString::Printf(TEXT("SEOUL   /   %d of 25     %s"), Book.done,
                             UTF8_TO_TCHAR(Metro::chapters[Book.index() / 5])),
             24, Lime);
        Line(FString::Printf(TEXT("%s    /    %s"), UTF8_TO_TCHAR(Metro::sites[Book.lead().site].name),
                             UTF8_TO_TCHAR(Book.lead().title)),
             74, FLinearColor::White);
        Line(UTF8_TO_TCHAR(Book.ended() ? Book.ending() : Book.lead().note), 122, FLinearColor::White);
        Line(Book.decide()  ? TEXT("1  Publish     2  Protect witnesses")
             : Book.ended() ? TEXT("CASE CLOSED")
                            : TEXT("Enter   Drive / resume       Space   Fast travel"),
             207, Lime);
        Line(TEXT("B   Close"), 255, FLinearColor::White);
        return;
    }
    if (P->MapOpen)
    {
        const float Size = .96f * FMath::Min(W, H);
        DrawRect(FLinearColor(.003f, .008f, .014f), 0, 0, W, H);
        DrawTexture(P->Atlas, (W - Size) * .5f, (H - Size) * .5f, Size, Size, 0, 0, 1, 1);
        const auto Spot = MapPin(Place(P->Destination), W, H);
        const auto Here = MapPin(P->Flying ? P->Drone : S.player(), W, H);
        if (P->Stream && P->Stream->CourierJob.inbound())
        {
            const auto& Route = P->Stream->CourierJob.directions;
            FVector2D Last = Here;
            for (size_t I = Route.at; I < Route.path.size(); ++I)
            {
                const auto Next = MapPin(Route.path[I].p, W, H);
                if ((Next - Last).Size() < 2 * K && I + 1 < Route.path.size())
                    continue;
                DrawLine(Last.X, Last.Y, Next.X, Next.Y, FLinearColor(0.f, .88f, 1.f), 3 * K);
                Last = Next;
            }
            DrawRect(FLinearColor::Yellow, Last.X - 4 * K, Last.Y - 4 * K, 8 * K, 8 * K);
        }
        DrawRect(Lime, Spot.X - 8 * K, Spot.Y - 8 * K, 16 * K, 16 * K);
        DrawRect(Ink, Spot.X - 4 * K, Spot.Y - 4 * K, 8 * K, 8 * K);
        DrawRect(FLinearColor::White, Here.X - 3 * K, Here.Y - 3 * K, 6 * K, 6 * K);
        DrawText(TEXT("SEOULPLAY 2035   /   25 DISTRICTS"), Lime, 30, 26, GEngine->GetMediumFont(), K);
        DrawText(FString(UTF8_TO_TCHAR(Metro::sites[P->Destination].name)), FLinearColor::White, 30,
                 26 + 28 * K, GEngine->GetMediumFont(), 1.65f * K);
        DrawText(TEXT("Map data (c) OpenStreetMap contributors, Overture, MOLIT V-World / ODbL"),
                 FLinearColor(.56, .66, .78), 30, H - 21 * K, GEngine->GetMediumFont(), .73f * K);
        DrawText(TEXT("Click to travel     Arrows select     Enter confirm     M return"), FLinearColor::White,
                 30, H - 43 * K, GEngine->GetMediumFont(), 1.07f * K);
        return;
    }
    if (P->Rain > .01)
    {
        const double Time = GetWorld()->GetTimeSeconds();
        for (int32 I = 1; I <= (P->TouchLayout ? 116 : 410); ++I)
        {
            const float X = float(std::fmod(.618034 * I + Time * .043, 1.) * W);
            const float Y = float(std::fmod(.38819 * I + Time * (.91 + .066 * (I % 13)), 1.) * H);
            DrawLine(X, Y, X + 2 * K, Y + (7 + I % 15) * K,
                     FLinearColor(.73, .86, 1.f, float(P->Rain * (.055 + .023 * (I % 6)))), K);
        }
    }
    if (P->Stream && (P->TouchLayout || P->Stream->Pad.page == Phone::Page::Garage))
    {
        auto& Session = *P->Stream;
        auto& Pad = Session.Pad;
        Pad.resize(Canvas->SizeX, Canvas->SizeY);
        Session.Hud.paint(Pad, {S, Session.World, Session.Race, Session.CourierJob, Session.Garage, P->Site,
                                P->Weather, P->Flying, P->Flying ? P->Drone : S.player(), P->Look,
                                Session.LastAward});
        for (const auto& Q : Session.Hud.list)
        {
            const auto& B = Q.box;
            const auto& Tex = Q.uv;
            const float D = float(Pad.scale);
            DrawTexture(Q.map ? P->Atlas.Get() : P->PhoneAtlas.Get(), B.x * D, B.y * D, B.w * D, B.h * D, Tex.x,
                        Tex.y, Tex.w, Tex.h, SeoulColor(Q.ink), BLEND_Translucent, 1, false, float(Q.angle),
                        FVector2D(.5, .5));
        }
        return;
    }
    if (P->HideUI)
        return;
    auto Text = [&](const FString& T, float X, float Y, float Size, FLinearColor C) {
        DrawText(T, C, X, Y, GEngine->GetMediumFont(), Size * K);
    };
    if (P->Stream)
    {
        const auto Here = P->Flying ? P->Drone : S.player();
        const TCHAR* Skies[] = {TEXT("CLEAR"), TEXT("SUNSET"), TEXT("RAIN"), TEXT("NIGHT")};
        DrawRect(Ink, 26, 26, 390 * K, 76 * K);
        DrawRect(Lime, 26, 26, 3 * K, 76 * K);
        Text(FString::Printf(TEXT("SEOULPLAY    /    %s    /    %s"), Skies[P->Weather],
                             P->Flying   ? TEXT("FLIGHT")
                             : S.driving ? TEXT("DRIVE")
                                         : TEXT("WALK")),
             26 + 15 * K, 26 + 11 * K, 1.08f, Lime);
        Text(FString::Printf(TEXT("%.5f N     %.5f E     %.1f m"), Metro::latitude(Here),
                             Metro::longitude(Here), P->Flying ? P->Altitude : S.ground(Here)),
             26 + 15 * K, 26 + 40 * K, 1.04f, FLinearColor::White);
        const auto& Race = P->Stream->Race;
        const auto& Rival = P->Stream->Rival;
        const auto& Task = P->Stream->CourierJob;
        FString Status = TEXT("B  Case    F1-F5  Sprint    K  Film    G  Garage");
        if (Task.active)
        {
            const Pos Goal = Task.target(S);
            Status = FString::Printf(TEXT("FILM   %.0fm     %s"), Task.remaining(S),
                                     Task.ready(S) ? TEXT("F to deliver")
                                     : S.driving   ? TEXT("F to park and exit")
                                                   : TEXT("Deliver on foot"));
            if (Task.inbound())
            {
                const auto& Nav = Task.directions;
                const TCHAR* Instruction = !S.driving                  ? TEXT("Return to car")
                                           : Nav.rerouted > 0          ? TEXT("Rerouting")
                                           : std::abs(Nav.bend) > 2.29 ? TEXT("U-turn")
                                           : Nav.bend > 0              ? TEXT("Right")
                                           : Nav.bend < 0              ? TEXT("Left")
                                                                       : TEXT("Straight");
                Status = FString::Printf(TEXT("CASE   %.1f km     %s  %.0f m"), Nav.left / 1000., Instruction,
                                         Nav.untilTurn);
            }
            else if (Task.story)
            {
                const TCHAR* Hint = Task.scanning() ? (Task.stop()   ? TEXT("Park for 1 second")
                                                       : Task.slow() ? TEXT("Drive at 40 km/h or below")
                                                                     : TEXT("Pass marker"))
                                    : Task.ready(S) ? TEXT("F  Record testimony")
                                                    : TEXT("Exit and walk to witness");
                Status = FString::Printf(
                    TEXT("CASE   %d/2   %.0fm    %s"), Task.scans,
                    Task.scanning() ? (Task.marker() - S.player()).length() : Task.remaining(S), Hint);
            }
            FVector2D Mark;
            if (PlayerOwner &&
                PlayerOwner->ProjectWorldLocationToScreen(ToWorld(Goal, S.map.height(Goal) + 2), Mark, true))
            {
                DrawLine(Mark.X - 12 * K, Mark.Y - 10 * K, Mark.X, Mark.Y, FLinearColor::Yellow, 4 * K);
                DrawLine(Mark.X + 12 * K, Mark.Y - 10 * K, Mark.X, Mark.Y, FLinearColor::Yellow, 4 * K);
            }
        }
        else if (Task.delivered)
            Status = Task.story
                         ? TEXT("Evidence secured    B  Case file")
                         : FString::Printf(TEXT("Delivered    +%d KRW    %d / 34"), Task.fee, Task.count());
        if (Race.active)
        {
            const auto& Replay = P->Stream->Replay;
            Text(FString::Printf(TEXT("%s    Z / RB    %d left"),
                                 Replay.playing     ? TEXT("REWIND")
                                 : Replay.ready > 0 ? TEXT("READY")
                                                    : TEXT("Rewind"),
                                 Metro::RaceRewind::charges - Replay.used),
                 26, H - 75 * K, 1.f, Lime);
            const Pos Goal = Race.goal().p;
            const int32 Rank = Rival.ahead(Race, S) ? 2 : 1;
            DrawRect(Ink, W - 278 * K, 26, 251 * K, 68 * K);
            Text(FString::Printf(TEXT("%d / 2     RIVAL    %.0fm"), Rank, (Rival.car.car - S.car).length()),
                 W - 267 * K, 26 + 8 * K, 1.1f, Lime);
            if (Race.streak > 0 && Race.pulse > 0)
                Text(FString::Printf(TEXT("PERFECT  x%d   BOOST"), Race.streak), W - 267 * K, 26 + 36 * K, 1.f,
                     Lime);
            else if (Rival.comparison)
                Text(FString::Printf(TEXT("SPLIT   %+.2fs"), Rival.split), W - 267 * K, 26 + 36 * K, 1.f,
                     FLinearColor::White);
            Status = FString::Printf(TEXT("%s   %d/%d   %.1fs   %.0fm"), UTF8_TO_TCHAR(Race.route().title),
                                     Race.passed + 1, int(Race.route().gates.size()), Race.elapsed,
                                     (Goal - S.car).length());
            FVector2D Mark;
            if (PlayerOwner &&
                PlayerOwner->ProjectWorldLocationToScreen(ToWorld(Goal, S.map.height(Goal) + 3), Mark, true))
            {
                DrawLine(Mark.X - 12 * K, Mark.Y - 10 * K, Mark.X, Mark.Y, Lime, 4 * K);
                DrawLine(Mark.X + 12 * K, Mark.Y - 10 * K, Mark.X, Mark.Y, Lime, 4 * K);
            }
        }
        else if (Race.finished)
            Status = Race.assisted ? FString::Printf(TEXT("Assisted   %.2fs   +%d KRW   J next"), Race.elapsed,
                                                     P->Stream->LastAward)
                                   : FString::Printf(TEXT("%d/2   %.2fs   BEST %.2fs   +%d KRW   J next"),
                                                     Rival.ahead(Race, S) ? 2 : 1, Race.elapsed,
                                                     Race.best[Race.id], P->Stream->LastAward);
        DrawRect(Ink, 26, 26 + 80 * K, 440 * K, 36 * K);
        Text(Status, 26 + 15 * K, 26 + 88 * K, 1.05f, Lime);
        Text(TEXT("M map    1-9 travel    F interact    V flight    Q / E altitude    T weather    H HUD    R "
                  "reset"),
             26, H - 38 * K, 1.f, FLinearColor::White);
        if (S.driving && !P->Flying)
            Text(FString::Printf(TEXT("%03d KM/H"),
                                 static_cast<int32>(FMath::RoundToInt(std::abs(S.velocity) * 3.6))),
                 W - 205 * K, H - 94 * K, 2.f, Lime);
        return;
    }
    static const TCHAR* Goals[] = {TEXT(""),
                                   TEXT("F  /  Film at Chungmuro Photo"),
                                   TEXT("F  /  Return to the car"),
                                   TEXT("Reach Euljiro 3-ga"),
                                   TEXT("West to the printing street"),
                                   TEXT("Turn south on Supyo-ro"),
                                   TEXT("F  /  Deliver to the cinema on foot")};
    DrawRect(Ink, 30, 30, 422 * K, 89 * K);
    DrawRect(Lime, 30, 30, 4 * K, 89 * K);
    Text(TEXT("AFTER RAIN    /    SEOUL"), 47, 30 + 11 * K, 1.13f, Lime);
    const bool LeaveCar = S.driving && (S.step == 1 || S.step == 6) && (S.goal() - S.player()).length() < 12;
    Text(LeaveCar ? TEXT("Stop and press F to get out") : Goals[S.step], 47, 30 + 36 * K, 1.23f,
         FLinearColor::White);
    Text(FString::Printf(TEXT("%d m    /    %d KRW     %05.1fs"),
                         static_cast<int32>(FMath::RoundToInt((S.goal() - S.player()).length())), S.credits,
                         S.elapsed),
         47, 30 + 62 * K, 1.f, Lime);
    // Pin the objective to the street. While it is behind the camera, show
    // its bearing instead so the first on-foot pickup is easy to find.
    FVector2D Pin;
    const Pos Delta = S.goal() - S.player();
    const FVector Marker = ToWorld(S.goal(), S.map.height(S.goal()) + 1.85);
    const bool Visible = PlayerOwner && PlayerOwner->ProjectWorldLocationToScreen(Marker, Pin, true) &&
                         Pin.X > 25 && Pin.X < W - 25 && Pin.Y > 36 && Pin.Y < H - 45;
    if (Visible)
    {
        const float D = 10 * K;
        DrawLine(Pin.X - D, Pin.Y - D, Pin.X, Pin.Y, Lime, 3 * K);
        DrawLine(Pin.X, Pin.Y, Pin.X + D, Pin.Y - D, Lime, 3 * K);
        DrawLine(Pin.X, Pin.Y - D, Pin.X, Pin.Y - D * 2.25, Lime, 3 * K);
    }
    else
    {
        const bool Right = Delta.x * std::cos(P->Look) - Delta.y * std::sin(P->Look) > 0;
        const float X = Right ? W - 20 : 20;
        const float D = (Right ? -12 : 12) * K;
        DrawLine(X + D, H * .5f - 11 * K, X, H * .5f, Lime, 3 * K);
        DrawLine(X + D, H * .5f + 11 * K, X, H * .5f, Lime, 3 * K);
    }
    const double Radius = 80 * K;
    const FVector2D Center(35 + Radius, H - 45 - Radius);
    DrawRect(Ink, 35, H - 45 - 2 * Radius, 2 * Radius, 2 * Radius);
    const auto MapPoint = [&](Pos A) {
        return FVector2D(Center.X + (A.x + 27) * Radius / 250, Center.Y - (A.y + 29) * Radius / 250);
    };
    for (const auto& B : S.map.blocks)
    {
        FVector2D A = MapPoint({B.x0, B.y1}), D = MapPoint({B.x1, B.y0});
        DrawRect(FLinearColor(.09f, .15f, .19f), A.X, A.Y, D.X - A.X, D.Y - A.Y);
    }
    FVector2D Here = MapPoint(S.player()), Target = MapPoint(S.goal()), Vehicle = MapPoint(S.car);
    DrawRect(Lime, Target.X - 4, Target.Y - 4, 8, 8);
    DrawRect(FLinearColor(.06, .52, 1), Vehicle.X - 3, Vehicle.Y - 3, 6, 6);
    DrawRect(FLinearColor::White, Here.X - 3, Here.Y - 3, 6, 6);
    DrawLine(Here.X, Here.Y, Here.X + 13 * std::sin(P->Look), Here.Y - 13 * std::cos(P->Look),
             FLinearColor::White, 2);
    if (S.driving)
    {
        Text(FString::Printf(TEXT("%03d KM/H"),
                             static_cast<int32>(FMath::RoundToInt(std::abs(S.velocity) * 3.6))),
             W - 205 * K, H - 96 * K, 2.1f, FLinearColor::White);
        DrawRect(Ink, W - 205 * K, H - 49 * K, 164 * K, 6);
        DrawRect(Lime, W - 205 * K, H - 49 * K, 164 * K * S.energy, 6);
    }
    Text(TEXT("WASD    F interact    SHIFT boost    SPACE brake    C camera    H HUD    R reset"), 30, H - 30,
         1, FLinearColor::White);
}
