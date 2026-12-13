#include "AfterRain.h"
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
    for (const auto& V : City->GetArrayField(TEXT("blocks")))
    {
        const FValues& A = V->AsArray();
        Sim.map.blocks.push_back({Num(A, 0), Num(A, 1), Num(A, 2), Num(A, 3)});
    }
    TMap<FString, TArray<FTransform>> Batches;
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
    for (size_t i = 0; i < Sim.buses.size(); i++)
        Buses.Add(Part(TEXT("Bus"), RootComponent, FVector::ZeroVector));
    return true;
}

void ARainPawn::SetLights()
{
    auto* Sky = Outdoor<USkyAtmosphereComponent>(GetWorld(), FVector::ZeroVector);
    Sky->RegisterComponent();
    auto* Sun = Outdoor<UDirectionalLightComponent>(GetWorld(), FVector::ZeroVector);
    Sun->SetWorldRotation(FRotator(-8, 124, 0));
    Sun->SetLightColor(FLinearColor(1, .62, .43));
    Sun->SetIntensity(7.8f);
    Sun->SetAtmosphereSunLight(true);
    Sun->RegisterComponent();
    auto* Fill = Outdoor<USkyLightComponent>(GetWorld(), FVector(0, 0, 12800));
    Fill->SetIntensity(1.14f);
    Fill->RegisterComponent();
    Fill->RecaptureSky();
    auto* Mist = Outdoor<UExponentialHeightFogComponent>(GetWorld(), FVector::ZeroVector);
    Mist->SetFogDensity(.038f);
    Mist->SetFogHeightFalloff(.16f);
    Mist->SetFogInscatteringColor(FLinearColor(.081, .14, .245));
    Mist->SetStartDistance(920);
    Mist->RegisterComponent();
}
void ARainPawn::BeginPlay()
{
    Super::BeginPlay();
    if (!LoadDistrict())
    {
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
    if (PC->WasInputKeyJustPressed(EKeys::F))
        Sim.interact();
    if (PC->WasInputKeyJustPressed(EKeys::R))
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
    if (Sim.driving && Hold <= 0)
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
    Sim.advance(Keys, Delta);
    Animate();
}

void ARainPawn::Animate()
{
    Chassis->SetWorldLocationAndRotation(
        ToWorld(Sim.car, Sim.map.height(Sim.car) + .005),
        FRotator(0, FMath::RadiansToDegrees(Sim.yaw), Sim.steer * Sim.velocity * .077));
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
        ToWorld(Sim.walker, Sim.map.height(Sim.walker) + Amount * .043 * std::abs(std::sin(Sim.stride))),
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
    Out.Location =
        ToWorld(P - Forward * Dist, FMath::Max(.38, Eye + Sim.map.height(P) + std::tan(Pitch) * Dist));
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
    if (!P || !Canvas || P->HideUI)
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
    auto Text = [&](const FString& T, float X, float Y, float Size, FLinearColor C) {
        DrawText(T, C, X, Y, GEngine->GetMediumFont(), Size * K);
    };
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
