#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "StreetSim.h"
#include "AfterRain.generated.h"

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

  private:
    double Pitch = .137, Hold = 0;
    int32 View = 0;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Chassis;
    UPROPERTY() TObjectPtr<USceneComponent> Courier;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Wheels;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Buses;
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
