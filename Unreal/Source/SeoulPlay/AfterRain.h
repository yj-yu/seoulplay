#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "StreetSim.h"
#include "AfterRain.generated.h"

struct FSeoulStream;
class UMaterialInstanceDynamic;
class UTexture2D;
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
    virtual void Tick(float DeltaSeconds) override;
    virtual void CalcCamera(float DeltaTime, FMinimalViewInfo& Out) override;
    AfterRain::Run Sim;
    FString Failure;
    double Look = 0;
    bool HideUI = false;
    TSharedPtr<FSeoulStream> Stream;
    int32 Site = 0, Weather = 0;
    double Rain = 0, Golden = 0;
    bool Flying = false;
    bool MapOpen = false;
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
    void Travel(int32 Target);

  private:
    double Pitch = .137, Hold = 0;
    int32 View = 0;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Chassis;
    UPROPERTY() TObjectPtr<USceneComponent> Courier;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Wheels;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Buses;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Commuters;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> CityBuses;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Tyres;
    void UpdateTraffic();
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
