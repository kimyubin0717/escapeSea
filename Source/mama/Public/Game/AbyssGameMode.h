// AI 시작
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


enum class EAbyssRun : uint8 { NotStarted, Active, Ended };
enum class EAbyssScreen : uint8 { Game, Menu, PauseMenu, Inventory };
enum class EAbyssActivity : uint8 { Free, Hidden, Salvaging, Repairing, Escaping };

UCLASS()
class MAMA_API AAbyssGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AAbyssGameMode();
    UPROPERTY() TObjectPtr<UAbyssInventoryComponent> Cargo;
    UPROPERTY() TObjectPtr<class UAbyssExperienceComponent> Experience;
    int32 NoticePriority=0;
    void OpenPauseMenu();
    void ResumeFromPause();
    void RestartDive();
    int32 InteractionTarget() const;
    FString InteractionPrompt() const;
    void RunExperienceCheck();
    void RunEscapeCheck();
    UPROPERTY() TObjectPtr<UAbyssConditionsComponent> Conditions;
    UPROPERTY() TObjectPtr<class UAbyssExplorationComponent> Exploration;
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    bool bWorldReady=false;
    bool bStartupUIReady=false;
    UPROPERTY() TObjectPtr<AActor> CheckpointMarker;
    FVector CheckpointPosition=FVector::ZeroVector;
    void InitializeCheckpoint();
    bool AtCheckpoint() const;
    bool SaveAtCheckpoint();
    void RunCheckpointCheck();
    void RunConsistencyCheck();
    bool bRunningConsistencyCheck=false;
    void Interact();
    bool TryCollectPart(int32 Kind);
    void UseOxygen();
    void ToggleFlashlight();
    void AdvanceBattery(float DeltaSeconds);
    void AdvanceSalvage(float DeltaSeconds);
    void SubmitSalvage();
    void FinishSalvage(bool bSuccess);
    void Notify(const FString& Message,FName Kind=TEXT("info"),int32 Priority=20);
    int32 NearestSite() const;
    const FAbyssSite* FirstDiveTarget() const;
    const FAbyssSite* SurvivalTarget() const;
    FString SitePrompt(int32 Index) const;
    UStaticMeshComponent* Shape(const FVector& Position, const FVector& Scale, const FLinearColor& Color, bool bSolid = true, const FString& Mesh = TEXT("Cube"));
    AActor* Label(const FVector& Position, const FString& Text, const FColor& Color, float Size = 55);
    static AActor* HiddenSiteLabel(AActor* Caption);
    void SetLabelText(class UTextRenderComponent* T, const FString& Text);
    void AddSite(const FVector& Position, int32 Kind, const FString& Name);
    void BuildSeafloor();
    void BuildImportedCity();

    void DressCityInteriors();
    void UpdateInteriorBeacons();
    int32 HarborHatchIndex=INDEX_NONE;
    float FinsRemaining=0;
    bool bWelderRequired=false;
    bool bHasWelder=false;
    float SwimSpeed(bool Sprint) const;

    const float BaseSwimSpeed=378.f*1.2f, HunterPursuitSpeed=BaseSwimSpeed*1.1f, HunterPatrolSpeed=HunterPursuitSpeed*140.f/270.f;
    void SpawnCityHunters();
    int32 AdditionalPatrols=0;
    TArray<TWeakObjectPtr<class ULightComponent>> StreetLights;
    TMap<TWeakObjectPtr<AActor>,FAbyssStreetLightInterest> StreetLightInterests;
    TMap<TWeakObjectPtr<AActor>,FAbyssCavePatrol> CavePatrols;
    bool StreetLightTarget(AActor* Enemy,FVector& Target);
    void UpdateSubmarineModel();
    void UpdateSubmarineStageLook(AActor* Vessel,class UStaticMeshComponent* Part);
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
    void RunFinaleReview(float Dt);
    void RunThreatReview(float Dt);
    void RunDiverComfortReview(float Dt);
    void RunOptimizationReview(float Dt);
    bool bImportedCity = false;
    float CityScale = 1.f;
    float MapHalfExtent = 3450.f * 0.55f;
    void EndRun(bool bEscape, const FString& Reason);
    void SealSubmarineFittings();
    bool BeginEscapeEncounter();
    void StartSubmarineDeparture();
    void TickEscapeEncounter(float Dt);
    void SteerEscape(int32 Side);
    void SkipEscapeShot();
    void ResetEscapeEncounter();


    const float EscapeCabinCut=2.5f, EscapeGrabStart=5.6f, EscapeDepartTime=8.6f, EscapeReleaseTime=6.5f, EscapeCrushTime=3.4f;
    float EscapeClock=0, EscapeProgress=0, EscapeTimeLeft=18, EscapeWheelAngle=0, EscapeAlarmClock=0, EscapeInputClock=0;
    int32 EscapeLastSide=0;
    bool bEscapeEncounterComplete=false;
    UPROPERTY() TObjectPtr<class ACameraActor> EscapeCamera;
    UPROPERTY() TObjectPtr<AActor> EscapeProps;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> EscapeWheel;
    UPROPERTY() TArray<TObjectPtr<class USkeletalMeshComponent>> EscapeGrips;
    UPROPERTY() TObjectPtr<class USkeletalMeshComponent> EscapeKraken;
    UPROPERTY() TObjectPtr<UAnimSequence> EscapeGrabClip;
    UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> EscapeLights;
    UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> EscapeBlood;
    UPROPERTY() TObjectPtr<AActor> InteriorDressing;
    UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> BeaconMaterials;
    UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> BeaconLights;
    UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> EntryFloorGlows;
    float BeaconPulse=1.f;
    const float BeaconLightIntensity=26000.f;
    UPROPERTY() TArray<TObjectPtr<class USplineMeshComponent>> EscapeGripRoots;
    UPROPERTY() TArray<TObjectPtr<AActor>> EscapeVessels;
    UPROPERTY() TArray<TObjectPtr<AActor>> EscapeDoors;

    struct FAbyssBayDoor { TWeakObjectPtr<AActor> Actor; FString Name; FTransform Open; FVector Base=FVector::ZeroVector; float Top=0, OpenZ=1, ClosedZ=1, Widen=1, Alpha=1; bool bClosed=true; };
    TArray<FAbyssBayDoor> BayDoors;
    void SetupBayDoors();
    void PoseBayDoor(int32 Index);
    void TickBayDoors(float Dt);
    int32 NearestBayDoor() const;
    void ToggleBayDoor(int32 Index);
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
    void RunCensusCheck(float Dt);
    void RunRigRecheck(float Dt);
    void RunRouteReview(float Dt);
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
    UPROPERTY() TObjectPtr<AActor> Hunter;
    UPROPERTY() TObjectPtr<UPointLightComponent> HunterLight;
    UPROPERTY() TObjectPtr<ADirectionalLight> OceanLight;
    UPROPERTY() TObjectPtr<AExponentialHeightFog> Fog;
    UPROPERTY() TArray<FAbyssHunter> ExtraHunters;
    UPROPERTY() TMap<TObjectPtr<AActor>, FAbyssCreatureAnimation> CreatureAnimations;
    void BindCreatureAnimation(AActor* Creature);
    void UpdateCreatureAnimation(AActor* Creature, bool bMoving, bool bSearching, bool bAttacking);
    FVector BuildingCenter=FVector(-935,495,0);
    FVector BuildingExtent=FVector(385,330,0);
    bool bInsideBuilding=false;
    TArray<FVector> Patrol;
    int32 PatrolIndex = 0;
    int32 Inventory[4] = {0, 0, 0, 2};
    static constexpr float FloorGlowStrength=1.15f;
    static constexpr int32 ExtraHideCount=8;

    struct FAbyssStun { float Lit=0, Blind=0; };
    TMap<TWeakObjectPtr<AActor>,FAbyssStun> FlashStuns;
    static constexpr float FlashStunTime=10.f;
    static constexpr float FlashBlindTime=5.f;
    static constexpr float FlashStunBatteryCost=.1f;
    static constexpr float FlashStunRange=2600.f;
    static constexpr float FlashStunCone=26.f;
    bool FlashlightOnEnemy(AActor* Enemy,const FVector& Eye) const;
    FLinearColor DropBeaconColor(const struct FAbyssSite& Site) const;
    UPROPERTY() TObjectPtr<AActor> GearTable;
    FVector HideAnchor=FVector::ZeroVector;
    static constexpr float SceneDarken=.9f;
    static constexpr float AmbientDarken=.6f;
    static constexpr int32 StartingReserveTanks=2;
    float TankRefillClock=0; bool bTankRefillBlocked=false;
    bool Repaired[3] = {false, false, false};
    float Health = 100;
    float DamageCooldown = 0;
    float HurtFeedbackRemaining=0;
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
    float SalvageTime = 0;
    float SalvageSpeed = 1;
    float SalvageTarget = 0.45f;
    UPROPERTY(EditDefaultsOnly, Category="Salvage", meta=(ClampMin="0.5"))
    float SalvageDuration = 2.4f;
    UPROPERTY(EditDefaultsOnly, Category="Salvage", meta=(ClampMin="0.05", ClampMax="0.5"))
    float SalvageWindow = 0.17f;
    float Elapsed = 0;
    float RepairProgress = 0;
    float Alert = 0;
    float Memory = 0;
    FVector LastKnown = FVector::ZeroVector;
    float NoticeTime = 0;
    FString Notice;
    FString Ending;
    int32 NoticeSerial = 0;
    FString NoticeKind;

    bool HasStarted() const { return RunState!=EAbyssRun::NotStarted; }
    bool IsEnded() const { return RunState==EAbyssRun::Ended; }
    bool IsMenuOpen() const { return ScreenState==EAbyssScreen::Menu||ScreenState==EAbyssScreen::PauseMenu; }
    bool IsPauseMenu() const { return ScreenState==EAbyssScreen::PauseMenu; }
    bool IsInventoryOpen() const { return ScreenState==EAbyssScreen::Inventory; }
    bool IsDiverHidden() const { return ActivityState==EAbyssActivity::Hidden; }
    int32 GetSalvageSite() const { return ActivityState==EAbyssActivity::Salvaging?ActivitySiteIndex:INDEX_NONE; }
    int32 GetRepairSite() const { return ActivityState==EAbyssActivity::Repairing?ActivitySiteIndex:INDEX_NONE; }
    int32 GetEscapePhase() const { return ActivityState==EAbyssActivity::Escaping?EscapeStepIndex:0; }
    EAbyssRun GetRun() const { return RunState; }
    EAbyssScreen GetScreen() const { return ScreenState; }
    EAbyssActivity GetActivity() const { return ActivityState; }

    bool IsFreePlay() const { return ScreenState==EAbyssScreen::Game && RunState!=EAbyssRun::Ended && ActivityState!=EAbyssActivity::Escaping; }

    bool IsGameplayScreen() const { return ScreenState==EAbyssScreen::Game && RunState!=EAbyssRun::Ended && !bAdminOpen; }

    void SetHasStarted(bool bStarted);
    void SetEnded(bool bEndedNow);
    void SetMenuOpen(bool bOpen);
    void SetPauseMenu(bool bPause);
    void SetInventoryOpen(bool bOpen);
    void SetDiverHidden(bool bHide);
    void SetSalvageSite(int32 Site);
    void SetRepairSite(int32 Site);
    void SetEscapePhase(int32 Phase);
private:
    EAbyssRun RunState=EAbyssRun::NotStarted;
    EAbyssScreen ScreenState=EAbyssScreen::Game;
    EAbyssActivity ActivityState=EAbyssActivity::Free;
    int32 ActivitySiteIndex=INDEX_NONE;
    int32 EscapeStepIndex=0;
    void SetActivity(EAbyssActivity NewActivity,int32 Site=INDEX_NONE,int32 Step=0);
public:
    bool bWon = false;
    bool bLight = true;
    bool bChasing = false;
    bool bSmokeTest = false;
    int32 SmokeStage = 0;
    float SmokeDeadline = 0;
    FVector SmokeStart = FVector::ZeroVector;
    float SmokeOxygen = 0;
};
// AI 끝
