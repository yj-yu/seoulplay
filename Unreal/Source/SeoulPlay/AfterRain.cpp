#include "AfterRain.h"
#include "HAL/FileManager.h"
#include "MetroStream.h"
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
    Chassis = Part(TEXT("Coupe"), RootComponent, FVector::ZeroVector);
    for (int32 i = 0; i < 4; i++)
    {
        const bool Front = i < 2;
        Wheels.Add(Part(TEXT("Wheel"), Chassis,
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
             {TEXT("Ground"), TEXT("Wall"), TEXT("Office"), TEXT("Solid"), TEXT("Asphalt"), TEXT("Water")})
        {
            FString AssetPath = FString::Printf(TEXT("/Game/Baked/M_Metro_%s.M_Metro_%s"), Label, Label);
            auto* Base = LoadObject<UMaterialInterface>(nullptr, *AssetPath);
            if (!Base)
                return false;
            Surfaces.Add(UMaterialInstanceDynamic::Create(Base, this));
        }
        Atlas = LoadObject<UTexture2D>(nullptr, TEXT("/Game/Baked/T_SeoulMap.T_SeoulMap"));
        if (!Atlas)
            return false;
        Travel(3);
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
void ARainPawn::Travel(int32 Target)
{
    Site = Target;
    Flying = false;
    if (!Stream->Jump(Site, this, Surfaces, Sim))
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
    const double Previous = Rain, PriorSun = Golden;
    Rain += ((Weather == 2 ? 1. : 0.) - Rain) * Blend;
    Golden += ((Weather == 1 ? 1. : 0.) - Golden) * Blend;
    if (Delta < 1 && std::abs(Rain - Previous) + std::abs(Golden - PriorSun) < .00001)
        return;
    Sun->SetWorldRotation(FRotator(-47 + 39 * Golden + 12 * Rain, 143 - 23 * Golden, 0));
    Sun->SetLightColor(
        FLinearColor(1 - .32 * Rain, .966 - .51 * Golden - .17 * Rain, .90 - .69 * Golden + .10 * Rain));
    Sun->SetIntensity(float(59. - 50. * Golden - 54. * Rain));
    Fill->SetIntensity(float(1.18 + .3 * Rain));
    Mist->SetFogDensity(float(.005 + .021 * Golden + .052 * Rain));
    Mist->SetFogHeightFalloff(.19f);
    Mist->SetFogInscatteringColor(FLinearColor(.16 + .25 * Golden, .26 + .025 * Golden, .39 - .2 * Golden));
    if (Stream)
        Surfaces[Metro::Asphalt]->SetScalarParameterValue(TEXT("Wetness"), float(Rain));
    if (Delta < 1 && std::max(std::abs(Previous - Rain), std::abs(PriorSun - Golden)) < .001 &&
        std::max(std::abs(Previous - Rain), std::abs(PriorSun - Golden)) >= .001 * (1 - Blend))
        Fill->RecaptureSky();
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
    Animate();
}

void ARainPawn::Tick(float Delta)
{
    Super::Tick(Delta);
    APlayerController* PC = Cast<APlayerController>(GetController());
    if (!PC || !Failure.IsEmpty())
        return;
    if (Stream)
    {
        MapControls(PC);
        if (MapOpen || !Failure.IsEmpty())
            return;
    }
    if (PC->WasInputKeyJustPressed(EKeys::T))
        Weather = (Weather + 1) % 3;
    Climate(Delta);
    if (Stream)
    {
        const FKey Stops[] = {EKeys::One, EKeys::Two,   EKeys::Three, EKeys::Four, EKeys::Five,
                              EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine};
        for (int32 I = 0; I < 9; I++)
            if (PC->WasInputKeyJustPressed(Stops[I]))
                Travel(I);
        auto& Race = Stream->Race;
        if (PC->WasInputKeyJustPressed(EKeys::J))
        {
            const int Id = (Race.id + (Race.finished ? 1 : 0)) % Metro::Events;
            Travel(Metro::course(Id).site);
            if (!Failure.IsEmpty() || !Race.begin(Id, Stream->World, Sim))
                Failure = TEXT("Course start unavailable");
            Look = Sim.yaw;
        }
        auto& Task = Stream->CourierJob;
        if (PC->WasInputKeyJustPressed(EKeys::K))
        {
            if (Task.active)
                Task.cancel();
            else
            {
                Travel(Site);
                if (!Failure.IsEmpty() || !Task.begin(Site, Sim))
                    Failure = TEXT("Dispatch start unavailable");
                Look = Sim.yaw;
            }
        }
        if (PC->WasInputKeyJustPressed(EKeys::V) && !Race.active && !Task.active)
        {
            Flying = !Flying;
            if (Flying)
            {
                Drone = Sim.player();
                Altitude = Sim.map.height(Drone) + 160;
                Pitch = .52;
            }
            else
            {
                Pitch = .15;
                Look = Sim.driving ? Sim.yaw : Sim.heading;
            }
        }
        if (PC->WasInputKeyJustPressed(EKeys::R))
            Travel(Site);
        Stream->Pump(Flying ? Drone : Sim.player(), this, Surfaces);
        if (!Failure.IsEmpty())
            return;
    }
    if (!Flying && (!Stream || !Stream->Race.active) && PC->WasInputKeyJustPressed(EKeys::F))
    {
        if (!Stream || !Stream->CourierJob.handOff(Sim))
            Sim.interact();
    }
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
    AfterRain::Controls Keys;
    Keys.gas = PC->IsInputKeyDown(EKeys::W) - PC->IsInputKeyDown(EKeys::S);
    Keys.turn = PC->IsInputKeyDown(EKeys::D) - PC->IsInputKeyDown(EKeys::A);
    Keys.boost = PC->IsInputKeyDown(EKeys::LeftShift);
    Keys.brake = PC->IsInputKeyDown(EKeys::SpaceBar);
    Keys.view = Look;
    if (Flying)
    {
        const double TravelM = (Keys.boost ? 240. : 54.) * std::min(.1f, Delta);
        const auto Next =
            Drone + (AfterRain::forward(Look) * Keys.gas + AfterRain::right(Look) * Keys.turn) * TravelM;
        if (Stream->World.find(Metro::tileOf(Next)))
            Drone = Next;
        const int32 Up = PC->IsInputKeyDown(EKeys::E) - PC->IsInputKeyDown(EKeys::Q);
        Altitude = FMath::Clamp(Altitude + Up * TravelM, Stream->World.elevation(Drone) + 2., 1450.);
        return;
    }
    if (Stream && !Stream->World.find(Metro::tileOf(Sim.player())))
        return;
    if (Stream)
    {
        Stream->Traffic.tick(Stream->World, Sim, Delta);
        Surfaces[Metro::Solid]->SetScalarParameterValue(TEXT("SignalSeconds"), float(Stream->Traffic.elapsed));
        Stream->Race.advance(Sim, Keys, Delta);
        Stream->CourierJob.update(Sim, Delta);
        UpdateTraffic();
    }
    else
        Sim.advance(Keys, Delta);
    Animate();
}

void ARainPawn::UpdateTraffic()
{
    int32 CarsUsed = 0, BusCount = 0;
    for (const auto& Car : Stream->Traffic.cars)
    {
        UStaticMeshComponent* Body;
        if (Car.bus)
        {
            if (CityBuses.Num() == BusCount)
                CityBuses.Add(Part(TEXT("Bus"), RootComponent, FVector::ZeroVector));
            Body = CityBuses[BusCount++].Get();
        }
        else
        {
            if (Commuters.Num() == CarsUsed)
            {
                auto* Model = Part(TEXT("Coupe"), RootComponent, FVector::ZeroVector);
                Commuters.Add(Model);
                for (int I = 0; I < 4; ++I)
                    Tyres.Add(
                        Part(TEXT("Wheel"), Model,
                             FVector(I < 2 ? 142.5 : -142.5, (I % 2 ? -1 : 1) * (I < 2 ? 88. : 90.2), 35.5)));
            }
            for (int I = 0; I < 4; ++I)
                Tyres[CarsUsed * 4 + I]->SetRelativeRotation(
                    FRotator(-FMath::RadiansToDegrees(Car.roll), 0, 0));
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
        CityBuses[I]->SetVisibility(false);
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
    Courier->SetVisibility(!Sim.driving && View != 2, true);
    if (Sim.driving)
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
        Out.Location = ToWorld(Drone, Altitude);
        Out.Rotation = FRotator(-FMath::RadiansToDegrees(Pitch), FMath::RadiansToDegrees(Look), 0);
        Out.FOV = 66;
        return;
    }
    Pos P = Sim.player();
    Pos Forward = AfterRain::forward(Look);
    const double Length = View == 2 ? 0. : (Sim.driving ? (View == 1 ? 10. : 6.54) : (View == 1 ? 5.37 : 3.77));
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
    Out.Location = ToWorld(P - Forward * Dist, FMath::Max(.38, Eye + Sim.ground(P) + std::tan(Pitch) * Dist));
    Out.Rotation = FRotator(-FMath::RadiansToDegrees(Pitch), FMath::RadiansToDegrees(Look), 0);
    Out.FOV = static_cast<float>(78 + std::abs(Sim.velocity) * .23 + (Sim.boosting ? 4 : 0));
    Out.PostProcessBlendWeight = 1.f;
    auto& FX = Out.PostProcessSettings;
    FX.bOverride_BloomIntensity = true;
    FX.BloomIntensity = .53f;
    FX.bOverride_VignetteIntensity = true;
    FX.VignetteIntensity = .28f;
    FX.bOverride_AutoExposureBias = true;
    FX.AutoExposureBias = .27f;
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
    if (P->MapOpen)
    {
        const float Size = .96f * FMath::Min(W, H);
        DrawRect(FLinearColor(.003f, .008f, .014f), 0, 0, W, H);
        DrawTexture(P->Atlas, (W - Size) * .5f, (H - Size) * .5f, Size, Size, 0, 0, 1, 1);
        const auto Spot = MapPin(Place(P->Destination), W, H);
        const auto Here = MapPin(P->Flying ? P->Drone : S.player(), W, H);
        DrawRect(Lime, Spot.X - 8 * K, Spot.Y - 8 * K, 16 * K, 16 * K);
        DrawRect(Ink, Spot.X - 4 * K, Spot.Y - 4 * K, 8 * K, 8 * K);
        DrawRect(FLinearColor::White, Here.X - 3 * K, Here.Y - 3 * K, 6 * K, 6 * K);
        DrawText(TEXT("SEOULPLAY   /   25 DISTRICTS"), Lime, 30, 26, GEngine->GetMediumFont(), K);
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
        for (int32 I = 1; I <= 410; ++I)
        {
            const float X = float(std::fmod(.618034 * I + Time * .043, 1.) * W);
            const float Y = float(std::fmod(.38819 * I + Time * (.91 + .066 * (I % 13)), 1.) * H);
            DrawLine(X, Y, X + 2 * K, Y + (7 + I % 15) * K,
                     FLinearColor(.73, .86, 1.f, float(P->Rain * (.055 + .023 * (I % 6)))), K);
        }
    }
    if (P->HideUI)
        return;
    auto Text = [&](const FString& T, float X, float Y, float Size, FLinearColor C) {
        DrawText(T, C, X, Y, GEngine->GetMediumFont(), Size * K);
    };
    if (P->Stream)
    {
        const auto Here = P->Flying ? P->Drone : S.player();
        const TCHAR* Skies[] = {TEXT("CLEAR"), TEXT("SUNSET"), TEXT("RAIN")};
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
        const auto& Task = P->Stream->CourierJob;
        FString Status = TEXT("J  City sprint     K  Film dispatch");
        if (Task.active)
        {
            const Pos Goal = Task.target(S);
            Status = FString::Printf(TEXT("FILM   %.0fm     %s"), Task.remaining(S),
                                     Task.ready(S) ? TEXT("F to deliver")
                                     : S.driving   ? TEXT("F to park and exit")
                                                   : TEXT("Deliver on foot"));
            FVector2D Mark;
            if (PlayerOwner &&
                PlayerOwner->ProjectWorldLocationToScreen(ToWorld(Goal, S.map.height(Goal) + 2), Mark, true))
            {
                DrawLine(Mark.X - 12 * K, Mark.Y - 10 * K, Mark.X, Mark.Y, FLinearColor::Yellow, 4 * K);
                DrawLine(Mark.X + 12 * K, Mark.Y - 10 * K, Mark.X, Mark.Y, FLinearColor::Yellow, 4 * K);
            }
        }
        else if (Task.delivered)
            Status = FString::Printf(TEXT("Delivered    +%d KRW    %d / 34"), Task.fee, Task.count());
        if (Race.active)
        {
            const Pos Goal = Race.goal().p;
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
            Status = FString::Printf(TEXT("%.2fs   BEST %.2fs    J next"), Race.elapsed, Race.best[Race.id]);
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
