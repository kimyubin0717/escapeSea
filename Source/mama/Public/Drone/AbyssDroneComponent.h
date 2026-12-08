// [AI: ChatGPT] 시작 - 탐사 보조 드론 기능 구현
#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AbyssDroneComponent.generated.h"

class AAbyssGameMode;
class UPointLightComponent;
class USpotLightComponent;
class FJsonObject;

// Stable IDs are serialized: supply, parts, danger, decoy, light.
struct FAbyssDroneState
{
    bool bRecovered=false;
    TArray<int32> Candidates;
    TArray<FString> Reasons;
    int32 Selected=INDEX_NONE;
    int32 Seed=0;
    float Cooldown=0;
    float HurtAge=120,ChaseAge=120;
};
struct FAbyssDroneNeed
{
    float Oxygen=1,Battery=1,HurtAge=120,ChaseAge=120;
    int32 Missing=0;
    bool bLight=true;
};

UCLASS()
class MAMA_API UAbyssDroneComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UAbyssDroneComponent();
    void Initialize();
    void Advance(float Dt);
    void Suspend();
    bool TryRecover();
    bool NearWreck() const;
    void OpenChoice();
    void CloseChoice();
    bool Choose(int32 Feature);
    void BeginAim();
    bool Deploy(float U,float V);
    bool DeployAt(const FVector& Point);
    bool NoiseFor(AActor* Enemy,FVector& Position) const;
    bool PlayerLightExposed() const;
    FString Prompt() const;
    void RecordHurt(){State.HurtAge=0;}
    TSharedRef<FJsonObject> ToJson() const;
    static bool Deserialize(const TSharedPtr<FJsonObject>& Json,FAbyssDroneState& Out);
    void Restore(const FAbyssDroneState& In);
    static TArray<float> Scores(const FAbyssDroneNeed& Need);
    static TArray<int32> Draw(const TArray<float>& Scores,int32 Seed);
    static FString FeatureName(int32 Id);
    static FString FeatureEffect(int32 Id);
    FAbyssDroneState State;
    bool bChoiceOpen=false,bAiming=false;
    FString Status=TEXT("대기"),Guidance;
    int32 TargetSite=INDEX_NONE;
    UPROPERTY() TObjectPtr<AActor> Drone;
    UPROPERTY() TObjectPtr<AActor> Wreck;
    UPROPERTY() TObjectPtr<AActor> Workbench;
    UPROPERTY() TObjectPtr<UPointLightComponent> Indicator;
    UPROPERTY() TObjectPtr<USpotLightComponent> AssistLight;
    UPROPERTY() TArray<TObjectPtr<AActor>> Enemies;
    TSet<TWeakObjectPtr<AActor>> NoiseInvestigators;
    FVector WreckPosition=FVector::ZeroVector;
    FVector NoisePoint=FVector::ZeroVector;
    float NoiseRemaining=0,ScanClock=0,WarningCooldown=0,TravelRemaining=0;
    bool bGoingToNoise=false;
private:
    AAbyssGameMode* Game() const;
    void SpawnDrone();
    AActor* BuildBody(const FVector& Position,bool Broken);
    bool ClearSegment(const FVector& From,const FVector& To) const;
    bool MoveTowards(const FVector& Target,float Dt);
    void Scan();
    void ClearActors();
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
};
// [AI] 끝
