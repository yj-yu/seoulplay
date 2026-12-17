#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/SaveGame.h"
#include "StreetSim.h"
#include "AfterRain.generated.h"

class USoundWaveProcedural;
class UAudioComponent;
struct FSeoulStream;
struct FSeoulCastRenderer;
struct FSeoulShopCapture;
class UMaterialInterface;
UCLASS()
class USeoulProfile : public USaveGame
{
    GENERATED_BODY()
  public:
    UPROPERTY(SaveGame) int64 Earnings = 0;
    UPROPERTY(SaveGame) int64 Stamps = 0;
    UPROPERTY(SaveGame) int32 Weather = 0;
    UPROPERTY(SaveGame) int32 Region = 3;
    UPROPERTY(SaveGame) int32 Owned = 1;
    UPROPERTY(SaveGame) int32 Paint = 0;
    UPROPERTY(SaveGame) int32 Medals = 0;
    UPROPERTY(SaveGame) int32 EvidenceCount = 0;
    UPROPERTY(SaveGame) int32 Decisions = 0;
    UPROPERTY(SaveGame) int32 PressMask = 0;
    UPROPERTY(SaveGame) bool Muted = false;
    UPROPERTY(SaveGame) TArray<double> Records;
};
class UMaterialInstanceDynamic;
class UTexture2D;
class UPointLightComponent;
class UDirectionalLightComponent;
class USkyLightComponent;
class UExponentialHeightFogComponent;
class UStaticMesh;
class UStaticMeshComponent;

UCLASS()
class AAfterRainMode : public AGameModeBase
{
    GENERATED_BODY()
  public:
    AAfterRainMode();
    virtual void RestartPlayer(AController* Player) override;
};

UCLASS()
class ARainPawn : public APawn
{
    GENERATED_BODY()
  public:
    ARainPawn();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void CalcCamera(float DeltaTime, FMinimalViewInfo& Out) override;
    AfterRain::Run Sim;
    FString Failure;
    double Look = 0;
    bool HideUI = false;
    TSharedPtr<FSeoulStream> Stream;
    int32 Site = 0, Weather = 0;
    double Rain = 0, Golden = 0, Night = 0;
    bool Flying = false;
    bool MapOpen = false;
    bool CaseOpen = false;
    bool TouchLayout = false;
    UPROPERTY() TObjectPtr<UTexture2D> PhoneAtlas;
    int32 Destination = 9;
    UPROPERTY() TObjectPtr<UTexture2D> Atlas;
    void MapControls(APlayerController* PC);
    AfterRain::Pos Drone;
    double Altitude = 0;
    UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Surfaces;
    UPROPERTY() TObjectPtr<UDirectionalLightComponent> Sun;
    UPROPERTY() TObjectPtr<USkyLightComponent> Fill;
    UPROPERTY() TObjectPtr<UExponentialHeightFogComponent> Mist;
    void Climate(float Delta);
    void Travel(int32 Target, bool Skyline = false);

  private:
    TSharedPtr<FSeoulCastRenderer> StreetCast;
    TSharedPtr<FSeoulShopCapture> CounterStage;
    UPROPERTY() TObjectPtr<UMaterialInterface> ShopPaper;
    UPROPERTY() TArray<TObjectPtr<UMaterialInterface>> CastMaterials;
    void LoadProfile();
    void Persist();
    void SuspendGame();
    void StartAudio();
    void MixEngine(bool Braking, bool Hit);
    void Repaint();
    void BeginSprint(int32 Id);
    void ToggleJob();
    void ToggleFlight();
    void Use();
    bool TouchControls(APlayerController* PC, float Delta, AfterRain::Controls& Out, double& Climb);
    UPROPERTY() TObjectPtr<UAudioComponent> Mixer;
    UPROPERTY() TObjectPtr<USoundWaveProcedural> Wave;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Finish;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Tail;
    UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> TrafficPaints;
    double Pitch = .137, Hold = 0;
    int32 View = 0;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Chassis;
    UPROPERTY() TObjectPtr<USceneComponent> Courier;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Wheels;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Buses;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Commuters;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> CityBuses;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> CoachWheels;
    UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> RoutePanels;
    UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> CoachTails;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Tyres;
    void UpdateTraffic();
    void StreetLights(float Delta);
    double LampTimer = 0;
    UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Lamps;
    UPROPERTY() TMap<FString, TObjectPtr<UStaticMeshComponent>> Limbs;
    UPROPERTY() TMap<FString, TObjectPtr<UStaticMesh>> Assets;
    bool LoadDistrict();
    void SetLights();
    void Animate();
    UStaticMeshComponent* Part(const FString& Key, USceneComponent* Parent, FVector Offset);
};

UCLASS()
class ARainHUD : public AHUD
{
    GENERATED_BODY()
  public:
    virtual void DrawHUD() override;
};
