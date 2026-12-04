#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "AI/AbyssHunterTypes.h"
#include "World/AbyssCityTypes.h"
#include "World/AbyssSite.h"
#include "AbyssGameMode.generated.h"

class UAbyssInventoryComponent;
class UAbyssConditionsComponent;
class ADirectionalLight;
class AExponentialHeightFog;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPointLightComponent;
class UStaticMeshComponent;

UCLASS()
class MAMA_API AAbyssGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AAbyssGameMode();
    UPROPERTY() TObjectPtr<UAbyssInventoryComponent> Cargo;
// [AI: ChatGPT] 시작 - 플레이 편의·튜토리얼·일시정지 UI 구현
    UPROPERTY() TObjectPtr<class UAbyssExperienceComponent> Experience;
    bool bPauseMenu=false,bHasStarted=false;
    int32 NoticePriority=0;
    void OpenPauseMenu();
    void ResumeFromPause();
    int32 InteractionTarget() const;
    FString InteractionPrompt() const;
    void RunExperienceCheck();
// [AI: ChatGPT] 시작 - 탈출 연출 회귀 검사
    void RunEscapeCheck();
// [AI] 끝
// [AI] 끝
// [AI: ChatGPT] 시작 - 탐사 보조 드론 기능 구현
    UPROPERTY() TObjectPtr<UAbyssConditionsComponent> Conditions;
    UPROPERTY() TObjectPtr<class UAbyssDroneComponent> DroneSupport;
    void RunDroneCheck();
// [AI] 끝
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
// [AI: ChatGPT] 시작 - 시작 로딩·잠수함 중간 저장 구현
    bool bWorldReady=false;
    bool bStartupUIReady=false;
    UPROPERTY() TObjectPtr<AActor> CheckpointMarker;
    FVector CheckpointPosition=FVector::ZeroVector;
    void InitializeCheckpoint();
    bool AtCheckpoint() const;
    bool SaveAtCheckpoint();
    void RunCheckpointCheck();
    // [AI: ChatGPT] 시작 - 상태 일관성·중단 복구 검수
    void RunConsistencyCheck();
    bool bRunningConsistencyCheck=false;
    // [AI] 끝
// [AI] 끝
    void Interact();
    bool TryCollectPart(int32 Kind);
    void UseOxygen();
    void ToggleFlashlight();
    void AdvanceBattery(float DeltaSeconds);
    void AdvanceSalvage(float DeltaSeconds);
    void SubmitSalvage();
    void FinishSalvage(bool bSuccess);
// [AI: ChatGPT] 시작 - 플레이 편의·튜토리얼·일시정지 UI 구현
    void Notify(const FString& Message,FName Kind=TEXT("info"),int32 Priority=20);
// [AI] 끝
    int32 NearestSite() const;
    const FAbyssSite* FirstDiveTarget() const;
    const FAbyssSite* SurvivalTarget() const;
    FString SitePrompt(int32 Index) const;
    UStaticMeshComponent* Shape(const FVector& Position, const FVector& Scale, const FLinearColor& Color, bool bSolid = true, const FString& Mesh = TEXT("Cube"));
    AActor* Label(const FVector& Position, const FString& Text, const FColor& Color, float Size = 55);
    void AddSite(const FVector& Position, int32 Kind, const FString& Name);
    void BuildSeafloor();
    void BuildImportedCity();
    int32 HarborHatchIndex=INDEX_NONE;
    float FinsRemaining=0;
    bool bWelderRequired=false;
    bool bHasWelder=false;
    float SwimSpeed(bool Sprint) const;
    void SpawnCityHunters();
// [AI: ChatGPT] 시작 - 탐험 순찰 밀도 보강
    int32 AdditionalPatrols=0;
    TArray<TWeakObjectPtr<class ULightComponent>> StreetLights;
    TMap<TWeakObjectPtr<AActor>,FAbyssStreetLightInterest> StreetLightInterests;
    TMap<TWeakObjectPtr<AActor>,FAbyssCavePatrol> CavePatrols;
    bool StreetLightTarget(AActor* Enemy,FVector& Target);
// [AI] 끝
    void UpdateSubmarineModel();
    UPROPERTY() TObjectPtr<UStaticMeshComponent> SubmarineHull;
    bool NearSubmarine(float Range) const;
    bool IsInRepairBay() const;
    bool IsRepairBayPoint(const FVector& Position,float Margin=0.f) const;
    bool CrossesRepairBay(const FVector& From,const FVector& To,float Margin=0.f) const;
    FVector AvoidRepairBay(const FVector& From,const FVector& To,float Margin=0.f) const;
    FVector RepairBayOutside(const FVector& Position,float Margin=0.f) const;
    void UpdateKrakenAwareness();
    bool bKrakenTrackingLight=false;
    bool bAdminOpen=false;
    float AdminTimeScale=1.f;
    double AdminToggleTime=-1;
    void ToggleAdmin();
    void AdminAction(const FString& Action);
    void RunServiceHubReview(float Dt);
    void RunRepairSenseReview(float Dt);
    void RunComfortReview(float Dt);
    void RunFinaleReview(float Dt);
    void RunThreatReview(float Dt);
    void RunDiverComfortReview(float Dt);
    void RunOptimizationReview(float Dt);
    bool bImportedCity = false;
    float CityScale = 1.f;
    float MapHalfExtent = 3450.f * 0.55f;
    void EndRun(bool bEscape, const FString& Reason);
    bool BeginEscapeEncounter();
    void StartSubmarineDeparture();
    void TickEscapeEncounter(float Dt);
    void SteerEscape(int32 Side);
    void SkipEscapeShot();
    void ResetEscapeEncounter();
    int32 EscapePhase=0;
    float EscapeClock=0, EscapeProgress=0, EscapeTimeLeft=18, EscapeWheelAngle=0, EscapeAlarmClock=0, EscapeInputClock=0;
    int32 EscapeLastSide=0;
    bool bEscapeEncounterComplete=false;
    UPROPERTY() TObjectPtr<class ACameraActor> EscapeCamera;
    UPROPERTY() TObjectPtr<AActor> EscapeProps;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> EscapeWheel;
    UPROPERTY() TArray<TObjectPtr<class USkeletalMeshComponent>> EscapeGrips;
    UPROPERTY() TObjectPtr<class USkeletalMeshComponent> EscapeKraken;
    UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> EscapeLights;
    UPROPERTY() TArray<TObjectPtr<class USplineMeshComponent>> EscapeGripRoots;
    UPROPERTY() TArray<TObjectPtr<AActor>> EscapeVessels;
    UPROPERTY() TArray<TObjectPtr<AActor>> EscapeDoors;
    TArray<FName> EscapeVesselSockets;
    TArray<FTransform> EscapeVesselDepartureOrigins;
    TArray<FTransform> EscapeVesselOrigins,EscapeDoorOrigins;
    FVector EscapeOrigin=FVector::ZeroVector;
    FVector EscapeGripAnchor=FVector::ZeroVector;
    FVector EscapeOutsideOffset=FVector(1550,-1900,1000);
    void PlayCue(FName Cue);
    void RunPresentationCheck();
    void CreateInteractionEffects();
    void UpdateInteractionEffects(bool bReviewFullRate=false);
    int32 ReviewFloatingUpdates=0,ReviewRoofSweeps=0;
    void TriggerWorldEffect(FName Cue,const FVector& Location);
    UPROPERTY() TObjectPtr<AActor> FXAnchor;
    UPROPERTY() TArray<TObjectPtr<class UStaticMeshComponent>> FXParticles;
    UPROPERTY() TArray<TObjectPtr<class UMaterialInstanceDynamic>> FXMaterials;
    TArray<FVector> FXOrigins,FXVelocities;
    TArray<float> FXAges,FXLives;
    int32 NextFXParticle=0;
    UPROPERTY() TMap<FName,TObjectPtr<class USoundBase>> SoundCues;
    void RunSmokeTest();
    int32 NextRepairStage() const;
    void DamageDiver(float Amount);
    void UpdateBuilding();
    void TickHunter(AActor* Enemy, UPointLightComponent* Light, float& EnemyMemory, FVector& Known, int32& Route, float Dt, bool bRepairing);
    float OxygenRate(bool bSprint) const;

    UPROPERTY() TArray<FAbyssSite> Sites;
    UPROPERTY() TObjectPtr<AActor> RoamingKraken;
    TArray<FVector> KrakenRoute;
    float KrakenRouteLength=0.f;
    void BuildKrakenRoute();
    float KrakenHeight=-1.f;
    float KrakenPatrolAlong=0,KrakenInvestigateRemaining=0;
    FVector KrakenInvestigateTarget=FVector::ZeroVector;
    bool bKrakenInvestigatingNoise=false;
    void HearKrakenNoise(const FVector& Position);
    bool PlayerLightVisible(AActor* Observer,const FVector& Eye,float Range=4800.f) const;
    FVector KrakenShove=FVector::ZeroVector;
    float KrakenRadius() const;
    FVector AdvanceKraken(float Dt,bool bReviewFullRate=false);
    float KrakenClearanceAge=1.f,KrakenClearanceFloor=0.f;
    FVector KrakenClearanceAt=FVector::ZeroVector,KrakenClearanceDirection=FVector::ZeroVector;
    int32 CacheLayoutSeed=0;
    int32 ResourceLayoutVersion=2;
    void SetCacheLayout(int32 Seed);
    void AppendExplorationCaches();
    bool SpawnCacheAmbush(int32 SiteIndex);
    void RestoreCacheAmbushes();
    void RunExplorationCheck();
    void RunMovementCheck();
    void RunAuditCheck();
// [AI: ChatGPT] 시작 - 분류별 전수 검수 기록
    void RunCensusCheck(float Dt);
    // [AI: ChatGPT] 시작 - 실제 줍기·몬스터 리깅 재검수
    void RunRigRecheck(float Dt);
    // [AI] 끝
    void RunRouteReview(float Dt);
    void RunDemoReel(float Dt);
// [AI] 끝
    void RunBalanceCheck();
    UPROPERTY(EditDefaultsOnly, Category="Exploration", meta=(ClampMin="0", ClampMax="1"))
    float CacheAmbushChance = 0.15f;
    UPROPERTY(EditDefaultsOnly, Category="Exploration", meta=(ClampMin="0", ClampMax="3"))
    int32 MaximumCacheAmbushes = 3;
    UPROPERTY() TMap<int32, TObjectPtr<AActor>> CacheMonsters;
    UPROPERTY() TMap<TObjectPtr<AActor>, FVector> ExplorationHomes;
    void SetResourceDropLayout(int32 Seed);
    void InitializeRoadSupplies();
    void RefreshRoadSupplies(int32 Seed);
    void AdvanceRoadSupplies(float Dt);
    TArray<FVector> RoadSupplyCandidates;
    float RoadSupplyRemaining=60.f;
    int32 RoadSupplySeed=0;
    UPROPERTY() TArray<FAbyssCityInterior> CityInteriors;
    UPROPERTY() TObjectPtr<UMaterialInterface> CityWallGlass;
    UPROPERTY() TObjectPtr<AActor> Hunter;
    UPROPERTY() TObjectPtr<UPointLightComponent> HunterLight;
    UPROPERTY() TObjectPtr<ADirectionalLight> OceanLight;
    UPROPERTY() TObjectPtr<AExponentialHeightFog> Fog;
    UPROPERTY() TArray<FAbyssHunter> ExtraHunters;
    UPROPERTY() TMap<TObjectPtr<AActor>, FAbyssCreatureAnimation> CreatureAnimations;
    void BindCreatureAnimation(AActor* Creature);
    void UpdateCreatureAnimation(AActor* Creature, bool bMoving, bool bSearching, bool bAttacking);
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> BuildingWalls;
    UPROPERTY() TArray<TObjectPtr<UMaterialInterface>> BuildingMaterials;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> BuildingGlass;
    FVector BuildingCenter=FVector(-935,495,0);
    FVector BuildingExtent=FVector(385,330,0);
    bool bInsideBuilding=false;
    TArray<FVector> Patrol;
    int32 PatrolIndex = 0;
    int32 Inventory[4] = {0, 0, 0, 2};
    bool Repaired[3] = {false, false, false};
    float Health = 100;
    float DamageCooldown = 0;
// [AI: ChatGPT] 시작 - 실제 피격과 무적 시간 표시 분리
    float HurtFeedbackRemaining=0;
// [AI] 끝
    float MissingPartsUntil = 0;
    int32 MissingPart = INDEX_NONE;
    int32 SmokeRepairStage = 0;
    static constexpr float OxygenCapacity = 200.f;
    static constexpr float OxygenRefill = 55.f;
    static constexpr float BatteryRefill = 60.f;
    float Oxygen = OxygenCapacity;
    UPROPERTY(EditDefaultsOnly, Category="Survival", meta=(ClampMin="1"))
    float FlashlightDuration = 120;
    UPROPERTY(EditDefaultsOnly, Category="Survival", meta=(ClampMin="0.1"))
    float BubbleInterval = 1.2f;
    float BatteryRemaining = 120;
    int32 SalvageSite = INDEX_NONE;
    float SalvageTime = 0;
    float SalvageSpeed = 1;
    float SalvageTarget = 0.45f;
    UPROPERTY(EditDefaultsOnly, Category="Salvage", meta=(ClampMin="0.5"))
    float SalvageDuration = 2.4f;
    UPROPERTY(EditDefaultsOnly, Category="Salvage", meta=(ClampMin="0.05", ClampMax="0.5"))
    float SalvageWindow = 0.17f;
    float Elapsed = 0;
    float RepairProgress = 0;
    int32 RepairSite = INDEX_NONE;
    float Alert = 0;
    float Memory = 0;
    FVector LastKnown = FVector::ZeroVector;
    float NoticeTime = 0;
    FString Notice;
    FString Ending;
    bool bInventory = false;
    bool bMenu = false;
    int32 NoticeSerial = 0;
    FString NoticeKind;
    bool bHidden = false;
    bool bEnded = false;
    bool bWon = false;
    bool bLight = true;
    bool bChasing = false;
    bool bSmokeTest = false;
    int32 SmokeStage = 0;
    float SmokeDeadline = 0;
    FVector SmokeStart = FVector::ZeroVector;
    float SmokeOxygen = 0;
};
