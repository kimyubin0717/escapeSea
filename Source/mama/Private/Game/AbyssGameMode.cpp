#include "Game/AbyssGameMode.h"
// [AI: ChatGPT] 시작 - 탐사 보조 드론 기능 구현
#include "Drone/AbyssDroneComponent.h"
// [AI] 끝
// [AI: ChatGPT] 시작 - 플레이 편의·튜토리얼·일시정지 UI 구현
#include "Game/AbyssExperienceComponent.h"
// [AI] 끝
#include "Characters/AbyssDiver.h"
#include "Player/AbyssController.h"
#include "UI/AbyssHUD.h"
#include "Inventory/AbyssInventoryComponent.h"
#include "Status/AbyssConditionsComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/SphereComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/OverlapResult.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/RotatingMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "InputCoreTypes.h"
#include "TimerManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "GameFramework/PlayerInput.h"
#include "UnrealClient.h"
#include "InputKeyEventArgs.h"
#include "Engine/Texture.h"

#include "Common/AbyssShared.h"
#include "World/AbyssExplorationComponent.h"
// [AI: ChatGPT] 시작 - 검수 전용 프레임·메모리 계측
void AbyssRecordReviewFrame(AAbyssGameMode* Game);
// [AI] 끝
// [AI: ChatGPT] 시작 - 연속 QTE의 위치·속도 차이 보장
namespace
{
float RandomApart(float Previous,float Min,float Max,float Gap)
{
    Gap=FMath::Min(Gap,(Max-Min)*.4f);
    const float Low=FMath::Clamp(Previous-Gap,Min,Max),High=FMath::Clamp(Previous+Gap,Min,Max);
    const float Roll=FMath::FRandRange(Min,Max-(High-Low));
    return Roll<Low ? Roll : Roll+High-Low;
}
}
// [AI] 끝
AAbyssGameMode::AAbyssGameMode()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bTickEvenWhenPaused = true;  // the ESC menu pauses the world; this tick keeps the pause in sync
    DefaultPawnClass = AAbyssDiver::StaticClass();
    PlayerControllerClass = AAbyssController::StaticClass();
    HUDClass = AAbyssHUD::StaticClass();
    Cargo = CreateDefaultSubobject<UAbyssInventoryComponent>(TEXT("Cargo"));
// [AI: ChatGPT] 시작 - 플레이 편의·튜토리얼·일시정지 UI 구현
    Experience=CreateDefaultSubobject<UAbyssExperienceComponent>(TEXT("Experience"));
// [AI] 끝
// [AI: ChatGPT] 시작 - 탐사 보조 드론 기능 구현
    Conditions = CreateDefaultSubobject<UAbyssConditionsComponent>(TEXT("Conditions"));
    DroneSupport = CreateDefaultSubobject<UAbyssDroneComponent>(TEXT("DroneSupport"));
// [AI] 끝
    Exploration = CreateDefaultSubobject<UAbyssExplorationComponent>(TEXT("Exploration"));
}

// [AI: ChatGPT] 시작 - 플레이 편의·튜토리얼·일시정지 UI 구현
void AAbyssGameMode::BeginPlay()
{
    Super::BeginPlay();
// [AI: ChatGPT] 시작 - 탐사 보조 드론 기능 구현
    BuildSeafloor();
    DroneSupport->Initialize();
// [AI] 끝
    HarborHatchIndex=Sites.IndexOfByPredicate([](const FAbyssSite& Site){return Site.Kind==8;});
    BatteryRemaining=FlashlightDuration;
    bSmokeTest = FParse::Param(FCommandLine::Get(), TEXT("AbyssSmokeTest"));
    bMenu = !bSmokeTest && !UGameplayStatics::HasOption(OptionsString, TEXT("AbyssNew"));
    Cargo->Sync(Inventory);
    Conditions->Reset();
    if (bSmokeTest && bImportedCity) SmokeStage=-3;
    if (APawn* P = UGameplayStatics::GetPlayerPawn(this,0))
    {
        FVector Start=bImportedCity ? FVector(6000*CityScale,3500*CityScale,74) : Abyss::Map(FVector(430,0,70));
        TArray<AActor*> Starts;
        UGameplayStatics::GetAllActorsWithTag(this,TEXT("AbyssPlayerSpawn"),Starts);
        if (!Starts.IsEmpty()) Start=Starts[0]->GetActorLocation();
        P->SetActorLocation(Start);
    }
// [AI: ChatGPT] 시작 - 시작 로딩·잠수함 중간 저장 구현
    InitializeCheckpoint();
// [AI: ChatGPT] 시작 - 플레이 편의·튜토리얼·일시정지 UI 구현
    Experience->Initialize();bHasStarted=!bMenu;
    UpdateSubmarineModel();
// [AI] 끝
    bWorldReady=true;
    bStartupUIReady=IsRunningCommandlet() || FParse::Param(FCommandLine::Get(),TEXT("nullrhi"));
// [AI] 끝
    Notify(TEXT("Search buildings for locked caches. Repair the white Nautilus Mk2 and escape."));
    UE_LOG(LogTemp, Display, TEXT("ABYSS_READY: %d interaction sites. Diver, hunter and seafloor initialized."), Sites.Num());
    if (FParse::Param(FCommandLine::Get(), TEXT("AbyssCapture")))
    {
        bMenu=false;
        if (APlayerController* PC=UGameplayStatics::GetPlayerController(this,0)) PC->ConsoleCommand(TEXT("DisableAllScreenMessages"));
        FTimerHandle CaptureTimer;
        GetWorldTimerManager().SetTimer(CaptureTimer, [this]()
        {
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots/AbyssPreview.png"),true,false);
        }, 12.f, false);
        FTimerHandle InventoryTimer;
        GetWorldTimerManager().SetTimer(InventoryTimer,[this]() { bInventory=true; },16.f,false);
        FTimerHandle InventoryCapture;
        GetWorldTimerManager().SetTimer(InventoryCapture,[]()
        { FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots/AbyssInventory.png"),true,false); },18.f,false);
        if (FParse::Param(FCommandLine::Get(),TEXT("AbyssCaptureExit")))
        {
            FTimerHandle ExitCapture;
            GetWorldTimerManager().SetTimer(ExitCapture,[](){ FPlatformMisc::RequestExit(false); },22.f,false);
        }
    }
}
// [AI] 끝

// [AI: ChatGPT] 시작 - 플레이 편의·튜토리얼·일시정지 UI 구현
void AAbyssGameMode::Notify(const FString& Message,FName Kind,int32 Priority)
{
    if(!bSmokeTest && NoticeTime>0 && Priority<NoticePriority)return;
    Notice=Message;NoticeTime=Priority>=80 ? 4.f : 6.f;NoticeKind=Kind.ToString();NoticePriority=Priority;++NoticeSerial;
}
void AAbyssGameMode::OpenPauseMenu()
{
    if(bMenu)return;
    DroneSupport->CloseChoice();bInventory=false;bPauseMenu=bHasStarted&&!bEnded;bMenu=true;
    Experience->SetPaused(true);
}
void AAbyssGameMode::ResumeFromPause()
{
    if(!bMenu || !bPauseMenu || bEnded)return;
    bMenu=false;bPauseMenu=false;
    Experience->SetPaused(false);
    if(auto* PC=UGameplayStatics::GetPlayerController(this,0))if(PC->PlayerInput)PC->PlayerInput->FlushPressedKeys();
}
// [AI] 끝
const FAbyssSite* AAbyssGameMode::FirstDiveTarget() const
{
    const APawn* Player=UGameplayStatics::GetPlayerPawn(this,0);
    if (!bWelderRequired || !Player || NextRepairStage()!=0 ||
        Sites.ContainsByPredicate([](const FAbyssSite& Site){return Site.Kind==FAbyssSite::LootCache && Site.bUsed;})) return nullptr;
    const bool NeedsFins=Sites.ContainsByPredicate([](const FAbyssSite& Site){return Site.Kind==FAbyssSite::Fins && !Site.bUsed;});
    const int32 Goal=NeedsFins ? FAbyssSite::Fins : bHasWelder ? FAbyssSite::LootCache : FAbyssSite::Welder;
    const FAbyssSite* Target=nullptr;
    double Best=TNumericLimits<double>::Max();
    for (const FAbyssSite& Site:Sites)
    {
        if (Site.Kind!=Goal || Site.bUsed) continue;
        const double Distance=FVector::DistSquared2D(Player->GetActorLocation(),Site.Position);
        if (Distance<Best) { Best=Distance; Target=&Site; }
    }
    return Target;
}
const FAbyssSite* AAbyssGameMode::SurvivalTarget() const
{
    const APawn* Player=UGameplayStatics::GetPlayerPawn(this,0);
    if (!Player) return nullptr;
    const bool Air=Oxygen<=OxygenCapacity*.3f;
    if (!Air && BatteryRemaining>FlashlightDuration*.25f) return nullptr;
    const FAbyssSite* Best=nullptr;
    double Distance=TNumericLimits<double>::Max();
    for (const FAbyssSite& Site:Sites)
    {
        if (Site.bUsed || Site.Kind!=3 || Site.ResourceDrop!=(Air ? EAbyssResourceDrop::Oxygen : EAbyssResourceDrop::Battery)) continue;
        const double D=FVector::DistSquared2D(Player->GetActorLocation(),Site.Position);
        if (D<Distance) { Distance=D; Best=&Site; }
    }
    return Best;
}
float AAbyssGameMode::SwimSpeed(bool Sprint) const
{
    return BaseSwimSpeed*(Sprint ? 612.f/378.f : 1.f)*(FinsRemaining>0 ? 1.5f : 1.f)*Conditions->MovementMultiplier();
}
float AAbyssGameMode::OxygenRate(bool bSprint) const
{
    if(IsInRepairBay())return 0.f;
    return (bSprint ? 1.95f : 0.65f)*Conditions->OxygenMultiplier();
}
bool AAbyssGameMode::IsInRepairBay() const
{
    const auto* Player=UGameplayStatics::GetPlayerPawn(this,0);
    if(!Player)return false;
    return IsRepairBayPoint(Player->GetActorLocation());
}
bool AAbyssGameMode::NearSubmarine(float Range) const
{
    const auto* Player=UGameplayStatics::GetPlayerPawn(this,0);
    return Player&&SubmarineHull&&FVector::DistSquared(Player->GetActorLocation(),SubmarineHull->Bounds.GetBox().GetClosestPointTo(Player->GetActorLocation()))<=FMath::Square(Range);
}
void AAbyssGameMode::UpdateSubmarineModel()
{
    for (const FName Tag : {FName(TEXT("AbyssMk2Hull")),FName(TEXT("AbyssMk2Cabin"))})
    {
        TArray<AActor*> Vessels;
        UGameplayStatics::GetAllActorsWithTag(this,Tag,Vessels);
        const bool Hull=Tag==TEXT("AbyssMk2Hull");
        const FString Base=Hull ? TEXT("SM_Sub2") : TEXT("SM_Sub2_Interior");
        const FString Path=TEXT("/Game/IntegratedCity/NautilusMk2/Meshes/")+Base+((Hull?Repaired[1]:Repaired[0]) ? TEXT("_Repaired") : TEXT(""));
        for (AActor* Vessel : Vessels)
            if (auto* Part=Vessel->FindComponentByClass<UStaticMeshComponent>())
                if (auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Path))
                {
                    Part->SetMobility(EComponentMobility::Movable);
                    if(Part->GetStaticMesh()!=Mesh){Part->EmptyOverrideMaterials();Part->SetStaticMesh(Mesh);}
                    if(Hull)SubmarineHull=Part;
                    auto* Glow=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/IntegratedCity/Effects/M_FXGlint"));
                    if(Glow&&Hull)for(int32 System=0;System<3;++System)
                    {
                        const FName Name(*FString::Printf(TEXT("RepairSystemLamp%d"),System));
                        UStaticMeshComponent* Indicator=nullptr;TInlineComponentArray<UStaticMeshComponent*> Existing(Vessel);
                        for(auto* Component:Existing)if(Component->GetFName()==Name)Indicator=Component;
                        if(!Indicator)
                        {
                            Indicator=NewObject<UStaticMeshComponent>(Vessel,Name);Indicator->SetupAttachment(Part);Indicator->SetMobility(EComponentMobility::Movable);
                            Indicator->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Game/IntegratedCity/Effects/SM_FX_Glint")));
                            Indicator->SetCollisionEnabled(ECollisionEnabled::NoCollision);Indicator->SetCastShadow(false);Indicator->RegisterComponent();
                        }
                        Indicator->SetRelativeLocation(FVector(-100+System*80,-186,225));Indicator->SetRelativeScale3D(FVector(.18f));
                        auto* Mat=UMaterialInstanceDynamic::Create(Glow,Indicator);
                        Mat->SetVectorParameterValue(TEXT("Tint"),Repaired[System]?FLinearColor(.1f,1.f,.4f):FLinearColor(.6f,.12f,.025f));
                        Mat->SetScalarParameterValue(TEXT("Strength"),Repaired[System]?3.f:.35f);Indicator->SetMaterial(0,Mat);
                    }
                    if(Hull)for(int32 System=0;System<2;++System)
                    {
                        const FName LightName=System==0?TEXT("RepairPowerLight"):TEXT("RepairDriveLight");
                        UPointLightComponent* Lamp=nullptr;
                        TInlineComponentArray<UPointLightComponent*> Lamps(Vessel);
                        for(auto* Existing:Lamps)if(Existing->GetFName()==LightName)Lamp=Existing;
                        if(!Lamp){Lamp=NewObject<UPointLightComponent>(Vessel,LightName);Lamp->SetupAttachment(Part);Lamp->SetMobility(EComponentMobility::Movable);Lamp->RegisterComponent();}
                        Lamp->SetRelativeLocation(System==0?FVector(20,-175,240):FVector(-440,0,140));
                        Lamp->SetLightColor(System==0?FLinearColor(.15f,.8f,1.f):FLinearColor(.1f,1.f,.55f));
                        Lamp->SetIntensity(System==0?500.f:900.f);Lamp->SetAttenuationRadius(350);Lamp->SetCastShadows(false);
                        Lamp->SetVisibility(System==0?Repaired[0]:Repaired[2]);
                    }
                    if(Hull)UpdateSubmarineStageLook(Vessel,Part);
                }
    }
}
// ST-048: each repair stage must read from across the bay, not only from the HUD.
// 0 broken: fouled dark paint on the damaged hull (torn plates/cables are modelled in SM_Sub2).
// 1 power: four headlight beams and lens glints. 2 hull: clean repaired hull. 3 drive: spinning propeller.
template<class T> static T* FindOrAddStageComponent(AActor* Owner,USceneComponent* Parent,const FName Name,const FName Socket=NAME_None)
{
    TInlineComponentArray<T*> Existing(Owner);
    for(T* C:Existing)if(C->GetFName()==Name)return C;
    T* C=NewObject<T>(Owner,Name);C->SetupAttachment(Parent,Socket);C->SetMobility(EComponentMobility::Movable);C->RegisterComponent();
    return C;
}
void AAbyssGameMode::UpdateSubmarineStageLook(AActor* Vessel,UStaticMeshComponent* Part)
{
    int32 FouledSlots=0;
    if(!Repaired[1])
        for(const TCHAR* Slot:{TEXT("M_Sub2_PaintWhite"),TEXT("M_Sub2_PaintOrange"),TEXT("M_Sub2_Antifoul"),TEXT("M_Sub2_Metal")})
        {
            // Slot names may differ from material names after FBX import; match by the material asset name too.
            int32 Index=Part->GetMaterialIndex(Slot);
            for(int32 I=0;Index==INDEX_NONE&&I<Part->GetNumMaterials();++I)
            {
                UMaterialInterface* M=Part->GetMaterial(I);if(auto* D=Cast<UMaterialInstanceDynamic>(M))M=D->Parent;
                if(M&&M->GetName()==Slot)Index=I;
            }
            if(Index==INDEX_NONE)continue;
            UMaterialInterface* Source=Part->GetMaterial(Index);
            if(auto* Existing=Cast<UMaterialInstanceDynamic>(Source))Source=Existing->Parent;
            FLinearColor Paint;if(!Source||!Source->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("Param")),Paint))continue;
            ++FouledSlots;
            auto* Fouled=UMaterialInstanceDynamic::Create(Source,Part);
            const bool Coat=FCString::Strstr(Slot,TEXT("Paint"))!=nullptr;  // painted panels get the heaviest grime
            Fouled->SetVectorParameterValue(TEXT("Param"),Paint*(Coat?FLinearColor(.28f,.32f,.24f):FLinearColor(.5f,.52f,.42f)));Part->SetMaterial(Index,Fouled);
        }
    auto* Glow=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/IntegratedCity/Effects/M_FXGlint"));
    auto* GlintMesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/IntegratedCity/Effects/SM_FX_Glint"));
    for(int32 I=1;I<=4;++I)
    {
        const FName Socket(*FString::Printf(TEXT("Headlight_%d"),I));if(!Part->DoesSocketExist(Socket))continue;
        auto* Beam=FindOrAddStageComponent<USpotLightComponent>(Vessel,Part,*FString::Printf(TEXT("RepairHeadlight%d"),I),Socket);
        Beam->SetUsingAbsoluteScale(true);Beam->SetRelativeRotation(FRotator(-6,0,0));
        Beam->SetLightColor(FLinearColor(1.f,.93f,.78f));Beam->SetIntensity(2600.f);Beam->SetAttenuationRadius(2600.f);
        Beam->SetInnerConeAngle(10.f);Beam->SetOuterConeAngle(24.f);Beam->SetCastShadows(false);Beam->SetVisibility(Repaired[0]);
        auto* Lens=FindOrAddStageComponent<UStaticMeshComponent>(Vessel,Part,*FString::Printf(TEXT("RepairHeadlightLens%d"),I),Socket);
        if(GlintMesh&&Lens->GetStaticMesh()!=GlintMesh){Lens->SetStaticMesh(GlintMesh);Lens->SetCollisionEnabled(ECollisionEnabled::NoCollision);Lens->SetCastShadow(false);}
        Lens->SetUsingAbsoluteScale(true);Lens->SetWorldScale3D(FVector(.16f));
        if(Glow){auto* Mat=UMaterialInstanceDynamic::Create(Glow,Lens);Mat->SetVectorParameterValue(TEXT("Tint"),FLinearColor(1.f,.9f,.7f));Mat->SetScalarParameterValue(TEXT("Strength"),4.f);Lens->SetMaterial(0,Mat);}
        Lens->SetVisibility(Repaired[0]);
    }
    // The propeller is a separate mesh so the drive stage can visibly turn it; only the repaired hull has the PropAxis socket.
    const bool Drive=Repaired[2]&&Part->DoesSocketExist(TEXT("PropAxis"));
    auto* Prop=FindOrAddStageComponent<UStaticMeshComponent>(Vessel,Part,TEXT("RepairPropeller"),TEXT("PropAxis"));
    if(Prop->GetAttachSocketName()!=TEXT("PropAxis"))Prop->AttachToComponent(Part,FAttachmentTransformRules::SnapToTargetNotIncludingScale,TEXT("PropAxis"));
    if(auto* Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/IntegratedCity/NautilusMk2/Meshes/SM_Sub2_Propeller"));Mesh&&Prop->GetStaticMesh()!=Mesh)
    {Prop->SetStaticMesh(Mesh);Prop->SetCollisionEnabled(ECollisionEnabled::NoCollision);}
    Prop->SetUsingAbsoluteScale(true);Prop->SetWorldScale3D(Part->GetComponentScale());Prop->SetVisibility(Drive);
    auto* Spin=Vessel->FindComponentByClass<URotatingMovementComponent>();
    if(!Spin){Spin=NewObject<URotatingMovementComponent>(Vessel,TEXT("RepairPropellerSpin"));Spin->RegisterComponent();}
    Spin->SetUpdatedComponent(Prop);Spin->RotationRate=FRotator(0,0,420);Spin->bRotationInLocalSpace=true;Spin->SetComponentTickEnabled(Drive);
    Part->UpdateChildTransforms(EUpdateTransformFlags::PropagateFromParent);  // sockets move when the hull mesh is swapped
    UE_LOG(LogTemp,Display,TEXT("SUB_STAGE_LOOK stage=%d%d%d mesh=%s fouled=%d headlights=%d prop=%d"),Repaired[0],Repaired[1],Repaired[2],*GetNameSafe(Part->GetStaticMesh()),FouledSlots,Part->DoesSocketExist(TEXT("Headlight_1"))?4:0,Drive);
}
// [AI: ChatGPT] 시작 - 플레이 편의·튜토리얼·일시정지 UI 구현
namespace
{
    constexpr float InteractionReach=160.f;
    constexpr float WorkReach=195.f;
}

int32 AAbyssGameMode::NearestSite() const
{
    APawn* P = UGameplayStatics::GetPlayerPawn(this,0);
    if (!P) return INDEX_NONE;
    float Best = FMath::Square(InteractionReach);
    int32 Result = INDEX_NONE;
    for (int32 I=0; I<Sites.Num(); ++I)
    {
        const FAbyssSite& Site = Sites[I];
        const bool bCache = Site.Kind==FAbyssSite::LootCache;
        if (Site.bUsed && (Site.Kind<5 || Site.Kind>=FAbyssSite::LootCache)) continue;
        if(Site.Kind==3 && ((Site.ResourceDrop==EAbyssResourceDrop::Oxygen && Oxygen>=OxygenCapacity) || (Site.ResourceDrop==EAbyssResourceDrop::Battery && BatteryRemaining>=FlashlightDuration)))continue;
        const FVector Pos = P->GetActorLocation();
        const float D = bCache ? FVector::DistSquared(Pos,Site.Position) : FVector::DistSquared2D(Pos,Site.Position);
        if (D>=Best) continue;
        if(FMath::Abs(Pos.Z-Site.Position.Z)>180.f)continue;
        // [AI: ChatGPT] 시작 - 플레이 편의·튜토리얼·일시정지 UI 구현
        {
            FCollisionQueryParams Query;
            Query.AddIgnoredActor(P);
            if (Site.Visual) Query.AddIgnoredActor(Site.Visual);
            if (Site.OpenedVisual)Query.AddIgnoredActor(Site.OpenedVisual);
// [AI: ChatGPT] 시작 - 떠 있는 보급품의 시야 목표 복구
            // Saved anchors can sit below a raised floor; aim at the visible pickup above its floor marker.
            const FVector SightTarget=!bCache && Site.GroundFX ? Site.GroundFX->GetActorLocation()+FVector(0,0,35) : Site.Position;
            if (GetWorld()->LineTraceTestByChannel(Pos,SightTarget,ECC_Visibility,Query)) continue;
// [AI] 끝
        }
        Best=D; Result=I;
        // [AI] 끝
    }
    return Result;
}
// [AI] 끝
// [AI: ChatGPT] 시작 - 플레이 편의·튜토리얼·일시정지 UI 구현
int32 AAbyssGameMode::InteractionTarget() const
{
    const auto* P=UGameplayStatics::GetPlayerPawn(this,0);if(!P || bMenu || bEnded)return INDEX_NONE;
    int32 Target=NearestSite();float Best=Sites.IsValidIndex(Target) ? FVector::DistSquared2D(P->GetActorLocation(),Sites[Target].Position) : MAX_flt;
    if(NextRepairStage()<3&&NearSubmarine(InteractionReach)&&(!Sites.IsValidIndex(Target)||(Sites[Target].Kind>=5&&Sites[Target].Kind<=8)))
    {
        const int32 Repair=Sites.IndexOfByPredicate([&](const FAbyssSite& Site){return Site.Kind==5+NextRepairStage();});
        if(Repair!=INDEX_NONE)return Repair;
    }
    if(NextRepairStage()==3&&NearSubmarine(190.f)&&Sites.IsValidIndex(HarborHatchIndex)&&(!Sites.IsValidIndex(Target)||(Sites[Target].Kind>=5&&Sites[Target].Kind<=8)))return HarborHatchIndex;
    if(AtCheckpoint())
    {
        const float D=FVector::DistSquared2D(P->GetActorLocation(),CheckpointPosition);
        if(D<Best){Best=D;Target=-2;}
    }
    if(DroneSupport->NearWreck())
    {
        const float D=FVector::DistSquared2D(P->GetActorLocation(),DroneSupport->WreckPosition);
        if(D<Best){Best=D;Target=-3;}
    }
    // ST-063 정비소 문: 다른 대상이 문보다 가까우면 그쪽이 먼저다. -4 정문, -5 옆문.
    if(const int32 Door=NearestBayDoor();Door!=INDEX_NONE&&(!Sites.IsValidIndex(Target)&&Target>-2||Best>FMath::Square(160.f)))Target=-4-Door;
    return Target;
}
FString AAbyssGameMode::InteractionPrompt() const
{
    const int32 Target=InteractionTarget();
    if(Target<=-4&&BayDoors.IsValidIndex(-4-Target)){const auto& D=BayDoors[-4-Target];return FString::Printf(TEXT("[E] 정비소 %s %s"),*D.Name,D.bClosed?TEXT("열기"):TEXT("닫기"));}
    return Target==-2 ? TEXT("[E] 잠수함 중간 저장 · 자동 저장과 별도 보관") : Target==-3 ? TEXT("[E] 탐사 드론 잔해 회수") : SitePrompt(Target);
}
// [AI] 끝
FString AAbyssGameMode::SitePrompt(int32 I) const
{
    if (!Sites.IsValidIndex(I)) return TEXT("");
    const FAbyssSite& S = Sites[I];
    if (S.Kind==FAbyssSite::Fins) return TEXT("[E] Equip fins / +50% swim speed for 60s");
    if (S.Kind==FAbyssSite::Welder) return TEXT("[E] Take underwater welder / repair tool");
    if (S.Kind<3) return FString::Printf(TEXT("[E] SALVAGE %s / timing check"), *S.Name);
    if (S.Kind==3)
    {
        if (S.ResourceDrop == EAbyssResourceDrop::Battery) return TEXT("[E] RECHARGE FLASHLIGHT");
        if (S.ResourceDrop == EAbyssResourceDrop::Oxygen) return TEXT("[E] REFILL OXYGEN");
        return TEXT("[E] COLLECT RESERVE TANK");
    }
    if (S.Kind==4) return bHidden ? TEXT("[E] LEAVE KELP") : TEXT("[E] HIDE IN KELP / light off");
    if (S.Kind==FAbyssSite::LootCache) return FString::Printf(TEXT("[E] UNLOCK %s / timing check"),*S.Name);
    if (S.Kind==8) return Repaired[0]&&Repaired[1]&&Repaired[2] ? TEXT("[E] 잠수함 탑승 · 1인칭 운전석") : TEXT("HATCH LOCKED / repair all 3 systems");
    int32 K = NextRepairStage();
    if (K==3) return TEXT("ALL STAGES UNLOCKED / ENTER HATCH");
    if (bWelderRequired && !bHasWelder) return TEXT("Welder needed / collect it on the harbor deck");
    if (S.Kind!=5+K) return FString::Printf(TEXT("Next repair: stage %02d / %s"),K+1,Abyss::Items[K]);
    if (RepairSite!=INDEX_NONE) return TEXT("REPAIRING / stay near the submarine");
    return FString::Printf(TEXT("[E] UNLOCK REPAIR STAGE %d / %s (%d/2)"), K+1, Abyss::Items[K],Inventory[K]);
}
int32 AAbyssGameMode::NextRepairStage() const
{
    for (int32 K=0;K<3;++K) if (!Repaired[K]) return K;
    return 3;
}
// [AI: ChatGPT] 시작 - 플레이 편의·튜토리얼·일시정지 UI 구현
void AAbyssGameMode::DamageDiver(float Amount)
{
    if (bEnded || bAdminOpen || IsInRepairBay() || DamageCooldown>0 || Experience->LoadGrace>0) return;
// [AI: ChatGPT] 시작 - 탐사 보조 드론 기능 구현
    Health=FMath::Clamp(Health-Amount,0.f,100.f); DamageCooldown=1.5f;
// [AI: ChatGPT] 시작 - 실제 피격과 무적 시간 표시 분리
    HurtFeedbackRemaining=1.5f;
// [AI] 끝
    DroneSupport->RecordHurt();
// [AI] 끝
    PlayCue(TEXT("diver_hurt"));
    if (auto* Diver=Cast<AAbyssDiver>(UGameplayStatics::GetPlayerPawn(this,0))) Diver->PlayAction(TEXT("Hit"));
    if (Health<=0) EndRun(false,TEXT("DIVER LOST / health depleted."));
    else { Notify(TEXT("적에게 공격받았습니다. 시야를 끊고 안전한 곳으로 이동하세요."),TEXT("warning"),100); }
}
// [AI] 끝
// [AI: ChatGPT] 시작 - 플레이 편의·튜토리얼·일시정지 UI 구현
void AAbyssGameMode::Interact()
{
// [AI: ChatGPT] 시작 - 탐사 보조 드론 기능 구현
    if (bEnded || bMenu || bInventory || DroneSupport->bChoiceOpen || DroneSupport->bAiming || EscapePhase>0 || SalvageSite!=INDEX_NONE) return;
// [AI: ChatGPT] 시작 - 시작 로딩·잠수함 중간 저장 구현
    const int32 Target=InteractionTarget();
    if(Target==-2){SaveAtCheckpoint();return;}
// [AI] 끝
    if(Target==-3){DroneSupport->TryRecover();return;}
    if(Target<=-4){ToggleBayDoor(-4-Target);if(auto* Diver=Cast<AAbyssDiver>(UGameplayStatics::GetPlayerPawn(this,0)))Diver->PlayFirstPerson(TEXT("FP_Pickup"));return;}
// [AI] 끝
    int32 I = Target;
    if (I==INDEX_NONE) return;
    Experience->Mark(UAbyssExperienceComponent::Interact);
    FAbyssSite& S = Sites[I];
    if (S.Kind<3 || S.Kind==FAbyssSite::LootCache)
    {
        SalvageSite=I; SalvageTime=0;
        // [AI: ChatGPT] 시작 - 전 시도와 비슷한 QTE 재추첨 방지
        SalvageSpeed=RandomApart(SalvageSpeed,.75f,1.55f,.3f);
        bInventory=false;
        SalvageTarget=RandomApart(SalvageTarget,.2f,FMath::Min(.72f,1.f-SalvageWindow-.05f),.18f);
        // [AI] 끝
        bHidden=false;
        Notify(TEXT("SALVAGE CHECK / Press SPACE inside the green zone. Failure attracts the stalker."));
        PlayCue(TEXT("cache_open"));
    }
    else if (S.Kind==FAbyssSite::Fins || S.Kind==FAbyssSite::Welder)
    {
        S.bUsed=true;
        PlayCue(TEXT("pickup"));
        if (auto* Diver=Cast<AAbyssDiver>(UGameplayStatics::GetPlayerPawn(this,0))) Diver->PlayGearPickup(S.Visual);
        else if (S.Visual) S.Visual->SetActorHiddenInGame(true);
        if (S.LabelVisual) S.LabelVisual->SetActorHiddenInGame(true);
        if (S.Kind==FAbyssSite::Fins) { FinsRemaining=60; Notify(TEXT("Fins equipped / swim speed +50% for 60 seconds")); }
        else { bHasWelder=true; Notify(TEXT("Welder secured / ready for submarine repairs")); }
    }
    else if (S.Kind==3)
    {
        if (S.ResourceDrop == EAbyssResourceDrop::Battery)
        {
            if (BatteryRemaining >= FlashlightDuration) { Notify(TEXT("Flashlight battery is full.")); return; }
            const float Restored = FMath::Min(BatteryRefill, FlashlightDuration-BatteryRemaining);
            BatteryRemaining += Restored;
            Notify(FString::Printf(TEXT("Flashlight charged. +%d seconds. Press F to toggle."), FMath::CeilToInt(Restored)));
        }
        else if (S.ResourceDrop == EAbyssResourceDrop::Oxygen)
        {
            if (Oxygen >= OxygenCapacity) { Notify(TEXT("Oxygen is full.")); return; }
            const float Restored = FMath::Min(OxygenRefill, OxygenCapacity-Oxygen);
            Oxygen += Restored;
            Notify(FString::Printf(TEXT("Oxygen refilled. +%d oxygen."), FMath::CeilToInt(Restored)));
        }
        else
        {
            if(!TryCollectPart(3))return;
            Notify(TEXT("Reserve tank collected. Press Q to use it."));
        }
        S.bUsed = true;
        PlayCue(S.ResourceDrop==EAbyssResourceDrop::Battery ? TEXT("battery_charge") : TEXT("oxygen_use"));
        if (auto* Diver=Cast<AAbyssDiver>(UGameplayStatics::GetPlayerPawn(this,0))) Diver->PlayAction(TEXT("Pickup"));
        if (S.Visual) S.Visual->SetActorHiddenInGame(true);
        if (S.LabelVisual) S.LabelVisual->SetActorHiddenInGame(true);
    }
    else if (S.Kind==4)
    {
        bHidden=!bHidden;
        HideAnchor=S.Position; // 숨으면 다이버가 해초 무더기 가운데로 미끄러져 들어간다(AbyssDiver Tick).
        PlayCue(TEXT("hide"));
        if (auto* Diver=Cast<AAbyssDiver>(UGameplayStatics::GetPlayerPawn(this,0))) Diver->PlayAction(bHidden ? TEXT("Hide_Enter") : TEXT("Hide_Exit"));
        Notify(bHidden ? TEXT("Hidden. Stay still. A hunter that already saw you may still find you.") : TEXT("Left cover."));
    }
    else if (S.Kind==8)
    {
        if (Repaired[0]&&Repaired[1]&&Repaired[2]) {if(!BeginEscapeEncounter())EndRun(true,TEXT("NAUTILUS RESTORED. You escaped the drowned city."));}
        else Notify(TEXT("Repair POWER, HULL and DRIVE beside the submarine first."));
    }
    else
    {
        int32 K=NextRepairStage();
        if (K==3 || RepairSite!=INDEX_NONE) return;
        if (bWelderRequired && !bHasWelder) { Notify(TEXT("Find the underwater welder on the harbor deck.")); return; }
        if (S.Kind!=5+K) { Notify(FString::Printf(TEXT("Next repair: stage %02d / %s"),K+1,Abyss::Items[K])); return; }
        if (Inventory[K]<2)
        {
            MissingPart=K; MissingPartsUntil=Elapsed+5;
            bInventory=true;
            Notify(FString::Printf(TEXT("STAGE %d LOCKED / Need 2 %s. Missing part highlighted in inventory."),K+1,Abyss::Items[K]));
        }
        else
        {
            RepairSite=I; RepairProgress=0; bHidden=false;
            PlayCue(TEXT("repair_start"));
            if (auto* Diver=Cast<AAbyssDiver>(UGameplayStatics::GetPlayerPawn(this,0))) Diver->PlayAction(TEXT("Repair_Start"));
            Notify(TEXT("REPAIR STARTED / stay here for 4 seconds. Next stage unlocks automatically."));
        }
    }
}
// [AI] 끝
void AAbyssGameMode::AdvanceSalvage(float Dt)
{
    if (SalvageSite==INDEX_NONE) return;
    if (bEnded) { SalvageSite=INDEX_NONE; return; }
    APawn* P=UGameplayStatics::GetPlayerPawn(this,0);
    SalvageTime+=Dt*SalvageSpeed;
    if (!P || !Sites.IsValidIndex(SalvageSite) ||
        FVector::DistSquared2D(P->GetActorLocation(),Sites[SalvageSite].Position)>FMath::Square(WorkReach) || SalvageTime>=SalvageDuration)
        FinishSalvage(false);
}
void AAbyssGameMode::SubmitSalvage()
{
    if (SalvageSite==INDEX_NONE || bEnded) return;
    Experience->Mark(UAbyssExperienceComponent::Timing);
    APawn* P=UGameplayStatics::GetPlayerPawn(this,0);
    float Phase=SalvageTime/SalvageDuration;
    bool bInRange=P && Sites.IsValidIndex(SalvageSite) && FVector::DistSquared2D(P->GetActorLocation(),Sites[SalvageSite].Position)<=FMath::Square(WorkReach);
    FinishSalvage(bInRange && Phase>=SalvageTarget && Phase<=SalvageTarget+SalvageWindow && Phase<1);
}
// [AI: ChatGPT] 시작 - 플레이 편의·튜토리얼·일시정지 UI 구현
bool AAbyssGameMode::TryCollectPart(int32 Kind)
{
    if(Kind<0||Kind>3)return false;
    Cargo->Sync(Inventory);
    if(!Cargo->Add(Kind))
    {
        Notify(TEXT("화물칸 공간이 부족합니다. 아이템을 재배치하거나 부품을 사용한 뒤 다시 회수하세요."),TEXT("warning"),70);
        return false;
    }
    ++Inventory[Kind];return true;
}
void AAbyssGameMode::FinishSalvage(bool bSuccess)
{
    if (!Sites.IsValidIndex(SalvageSite)) { SalvageSite=INDEX_NONE; return; }
    const int32 SiteIndex = SalvageSite;
    FAbyssSite& S=Sites[SiteIndex];
    SalvageSite=INDEX_NONE;
    if(bSuccess&&!S.bUsed&&!TryCollectPart(S.Kind==FAbyssSite::LootCache?S.CacheReward:S.Kind))return;
    if (bSuccess && !S.bUsed)
    {
        PlayCue(TEXT("pickup"));
        if (auto* Diver=Cast<AAbyssDiver>(UGameplayStatics::GetPlayerPawn(this,0)))
        {
            Diver->PlayAction(TEXT("Pickup"));
            // ST-063 1인칭: 금고는 다이얼 돌려 손잡이 당기기, 상자는 두 손으로 뚜껑 젖히기.
            if (S.Kind==FAbyssSite::LootCache)
                Diver->PlayFirstPerson(S.Visual && S.Visual->ActorHasTag(TEXT("AbyssCacheSafe")) ? TEXT("FP_OpenSafe") : TEXT("FP_OpenChest"));
        }
    }
    if (bSuccess && !S.bUsed && S.Kind==FAbyssSite::LootCache)
    {
        const int32 Reward = S.CacheReward;
        S.bUsed=true;
        if (S.OpenedVisual)
        {
            if (S.Visual) S.Visual->SetActorHiddenInGame(true);
            S.OpenedVisual->SetActorHiddenInGame(false);
        }
        Notify(FString::Printf(TEXT("%s opened / %s added to equipment."),*S.Name,Abyss::Items[Reward]));
        if (bSmokeTest ? SpawnCacheAmbush(SiteIndex) : Experience->WarnAmbush(SiteIndex))
        {
            if(bSmokeTest)Notify(TEXT("상자에서 괴물이 기어나왔습니다! 거리를 벌리세요."),TEXT("warning"),85);
        }
    }
    else if (bSuccess && !S.bUsed && S.Kind<3)
    {
        S.bUsed=true;
        if (S.Visual) S.Visual->SetActorHiddenInGame(true);
        if (S.LabelVisual) S.LabelVisual->SetActorHiddenInGame(true);
        Notify(FString::Printf(TEXT("CHECK SUCCESS / %s stored in inventory."),*S.Name));
    }
    else if (!bSuccess)
    {
        PlayCue(TEXT("qte_fail"));
        const FVector Noise=S.Position;
        HearKrakenNoise(Noise);
        auto Hear=[&](AActor* Actor, float& Recall, FVector& Target)
        {
            if (Actor && FVector::DistSquared2D(Actor->GetActorLocation(),Noise)<=FMath::Square(2800.f))
            {
                Recall=18;
                Target=Noise;
                bChasing=true;
                Alert=1;
            }
        };
        Hear(Hunter,Memory,LastKnown);
        for (FAbyssHunter& Enemy:ExtraHunters) Hear(Enemy.Actor,Enemy.Memory,Enemy.LastKnown);
        Notify(TEXT("회수 실패 · 금속 소리가 심해로 퍼졌습니다. 크라켄이 다가옵니다!"),TEXT("warning"),90);
    }
}
// [AI] 끝
// [AI: ChatGPT] 시작 - 플레이 편의·튜토리얼·일시정지 UI 구현
void AAbyssGameMode::UseOxygen()
{
    if (Inventory[3]<=0) { Notify(TEXT("No oxygen tanks. Find green canisters in the city.")); return; }
    if (Oxygen>=OxygenCapacity) { Notify(TEXT("Oxygen is full. Save your tank.")); return; }
    --Inventory[3]; Oxygen=FMath::Min(OxygenCapacity,Oxygen+OxygenRefill);
    Experience->Mark(UAbyssExperienceComponent::Oxygen);
    PlayCue(TEXT("oxygen_use"));
    Notify(TEXT("Reserve oxygen tank used."));
}
// [AI] 끝
// [AI: ChatGPT] 시작 - 플레이 편의·튜토리얼·일시정지 UI 구현
void AAbyssGameMode::ToggleFlashlight()
{
    if (BatteryRemaining<=0) { bLight=false; Notify(TEXT("FLASHLIGHT BATTERY EMPTY. Find a spare battery.")); return; }
    bLight=!bLight;
    Experience->Mark(UAbyssExperienceComponent::Light);
    if (auto* Diver=Cast<AAbyssDiver>(UGameplayStatics::GetPlayerPawn(this,0))) Diver->PlayFirstPerson(TEXT("FP_LightToggle"));
    PlayCue(TEXT("flashlight"));
}
// [AI] 끝
// [AI: ChatGPT] 시작 - 플레이 편의·튜토리얼·일시정지 UI 구현
void AAbyssGameMode::AdvanceBattery(float Dt)
{
    if (bLight && !bHidden && !bEnded)
    {
        float Before=BatteryRemaining;
        BatteryRemaining=FMath::Max(0.f,BatteryRemaining-Dt);
        if (Before>20 && BatteryRemaining<=20) Notify(TEXT("FLASHLIGHT LOW / less than 20 seconds. Press F to conserve power."),TEXT("warning"),70);
        if (BatteryRemaining<=0)
        {
            bLight=false;
            if (AAbyssDiver* P=Cast<AAbyssDiver>(UGameplayStatics::GetPlayerPawn(this,0)))
            { P->Flashlight->SetVisibility(false); P->DiveGlow->SetIntensity(12); }
            Notify(TEXT("FLASHLIGHT BATTERY DEPLETED. Find a spare battery."),TEXT("warning"),70);
        }
    }
}
// [AI] 끝
void AAbyssGameMode::EndRun(bool bEscape, const FString& Reason)
{
    // [AI: ChatGPT] 시작 - 종료 결과 고정과 진행 중 작업 정리
    if(bEnded)return;
    // [AI] 끝
    if (bEscape && !bSmokeTest && !bEscapeEncounterComplete && BeginEscapeEncounter()) return;
    Conditions->Reset();
    bEnded=true; bWon=bEscape; Ending=Reason; SalvageSite=INDEX_NONE;
    // [AI: ChatGPT] 시작 - 사망 이후 수리·추적·드론·공격 잔류 방지
    RepairSite=INDEX_NONE;RepairProgress=0;SalvageTime=0;
    bHidden=false;bInventory=false;bChasing=false;Alert=0;Memory=0;LastKnown=FVector::ZeroVector;
    for(auto& Enemy:ExtraHunters){Enemy.Memory=0;Enemy.LastKnown=FVector::ZeroVector;}
    KrakenInvestigateRemaining=0;bKrakenInvestigatingNoise=false;bKrakenTrackingLight=false;KrakenInvestigateTarget=FVector::ZeroVector;
    CavePatrols.Empty();StreetLightInterests.Empty();
    DroneSupport->NoiseInvestigators.Empty();DroneSupport->Suspend();
    for(auto& Pair:CreatureAnimations){Pair.Value.AttackEnds=0;UpdateCreatureAnimation(Pair.Key,false,false,false);}
    // [AI] 끝
    PlayCue(bEscape ? TEXT("escape") : TEXT("failure"));
    if (!bEscape)
        if (auto* Diver=Cast<AAbyssDiver>(UGameplayStatics::GetPlayerPawn(this,0))) Diver->PlayAction(TEXT("Death"));
    UE_LOG(LogTemp,Display,TEXT("ABYSS_END: %s"),*Reason);
}

// [AI: ChatGPT] 시작 - 플레이 편의·튜토리얼·일시정지 UI 구현
void AAbyssGameMode::Tick(float Dt)
{
    Super::Tick(Dt);
    // ESC 메뉴는 진짜 일시정지: 월드 전체(몬스터·애니메이션·효과·물리·타이머)를 멈춘다. 메뉴가 어떤 경로로 닫혀도 여기서 풀린다.
    if(const bool bWantPause=bMenu&&bPauseMenu&&!bEnded;UGameplayStatics::IsGamePaused(this)!=bWantPause)UGameplayStatics::SetGamePaused(this,bWantPause);
    UpdateInteriorBeacons();
    ReviewFloatingUpdates=ReviewRoofSweeps=0;
// [AI: ChatGPT] 시작 - 검수 전용 프레임·메모리 계측
    AbyssRecordReviewFrame(this);
// [AI] 끝
// [AI: ChatGPT] 시작 - 시작 로딩·잠수함 중간 저장 구현
    if(!bWorldReady || (!bStartupUIReady && !bSmokeTest))return;
    // [AI: ChatGPT] 시작 - 격리된 상태 일관성 검수 진입
    if(FParse::Param(FCommandLine::Get(),TEXT("AbyssConsistencyCheck")) && !bRunningConsistencyCheck){RunConsistencyCheck();return;}
    // [AI] 끝
// [AI: ChatGPT] 시작 - 분류별 전수 검수 기록
    static const bool bCensusReview=FParse::Param(FCommandLine::Get(),TEXT("AbyssCensusCheck"));
    if(bCensusReview)RunCensusCheck(Dt);
    // [AI: ChatGPT] 시작 - 실제 줍기·몬스터 리깅 재검수
    if(FParse::Param(FCommandLine::Get(),TEXT("AbyssRigRecheck")))RunRigRecheck(Dt);
    if(FParse::Param(FCommandLine::Get(),TEXT("AbyssServiceHubReview")))RunServiceHubReview(Dt);
    if(FParse::Param(FCommandLine::Get(),TEXT("AbyssOptimizationReview"))){RunOptimizationReview(Dt);return;}
    if(FParse::Param(FCommandLine::Get(),TEXT("AbyssRepairSenseReview"))&&!FParse::Param(FCommandLine::Get(),TEXT("AbyssServiceHubReview")))RunRepairSenseReview(Dt);
    // [AI] 끝
    static const bool bRouteReview=FParse::Param(FCommandLine::Get(),TEXT("AbyssRouteReview"));
    if(bRouteReview)RunRouteReview(Dt);
// [AI] 끝

// [AI] 끝
// [AI: ChatGPT] 시작 - 탐사 보조 드론 기능 구현
    if (bMenu || bAdminOpen || bEnded || EscapePhase>0)DroneSupport->Suspend();
    const float Darkness=FMath::Clamp(Elapsed/180.f,0.f,1.f);
    if(OceanLight)OceanLight->GetLightComponent()->SetIntensity((bImportedCity?FMath::Lerp(1.4f,.8f,Darkness)*AmbientDarken:FMath::Lerp(1.6f,.12f,Darkness))*Conditions->LightMultiplier()*(Experience->bDarkLighting?.3f:1.f));
    if (bMenu || bAdminOpen || DroneSupport->bChoiceOpen) return;
// [AI: ChatGPT] 시작 - 실제 피격과 무적 시간 표시 분리
    HurtFeedbackRemaining=FMath::Max(0.f,HurtFeedbackRemaining-Dt);
// [AI] 끝
// [AI] 끝
    if (EscapePhase>0) { TickEscapeEncounter(Dt); return; }
    if (bSmokeTest) RunSmokeTest();
    AAbyssDiver* P = Cast<AAbyssDiver>(UGameplayStatics::GetPlayerPawn(this,0));
    APlayerController* PC = UGameplayStatics::GetPlayerController(this,0);
    if (!P || !PC || bEnded) return;
    Elapsed+=Dt; NoticeTime=FMath::Max(0.f,NoticeTime-Dt);
    AdvanceRoadSupplies(Dt);
    TickBayDoors(Dt);
    UpdateInteractionEffects();
    if (!bSmokeTest) Conditions->Advance(Dt, Elapsed);
    FinsRemaining=FMath::Max(0.f,FinsRemaining-Dt);
    if(IsInRepairBay())
    {
        Oxygen=FMath::Min(OxygenCapacity,Oxygen+8.f*Dt);
        Health=FMath::Min(100.f,Health+4.f*Dt);
        BatteryRemaining=FMath::Min(FlashlightDuration,BatteryRemaining+6.f*Dt);
        // 메인 산소가 가득 차면 예비 산소통을 시작 때처럼 2개까지 하나씩(2.5초마다) 채운다.
        if(Oxygen>=OxygenCapacity&&Inventory[3]<StartingReserveTanks)
        {
            TankRefillClock+=Dt;
            if(TankRefillClock>=2.5f)
            {
                TankRefillClock=0;Cargo->Sync(Inventory);
                if(Cargo->Add(3)){++Inventory[3];PlayCue(TEXT("oxygen_use"));Notify(FString::Printf(TEXT("예비 산소통 충전 · %d / %d"),Inventory[3],StartingReserveTanks));}
                else if(!bTankRefillBlocked){bTankRefillBlocked=true;Notify(TEXT("화물칸이 가득 차 예비 산소통을 충전할 수 없습니다."),TEXT("warning"),70);}
            }
        }
        else TankRefillClock=0;
    }
    else {bTankRefillBlocked=false;AdvanceBattery(Dt);}
    AdvanceSalvage(Dt);
    UpdateBuilding();
    Experience->Advance(Dt);
    Exploration->Advance(Dt);
    const float OxygenUseRate=OxygenRate(P->bSprinting);
    const float SuffocationTime=OxygenUseRate>0?FMath::Clamp(Dt-Oxygen/OxygenUseRate,0.f,Dt):0.f;
    Oxygen=FMath::Max(0.f,Oxygen-Dt*OxygenUseRate);
    if (Oxygen<=0)
    {
        Health=FMath::Max(0.f,Health-SuffocationTime*5.f);
        if (Health<=0) { EndRun(false,TEXT("OXYGEN DEPLETED. The deep takes another diver.")); return; }
    }
    DamageCooldown=FMath::Max(0.f,DamageCooldown-Dt);
    if (Fog) Fog->GetComponent()->SetFogDensity(bImportedCity ? FMath::Lerp(0.012f,0.022f,Darkness) : FMath::Lerp(0.032f,0.075f,Darkness));
    int32 I=RepairSite;
    bool bRepairing=false;
    if (Sites.IsValidIndex(I) && (FVector::DistSquared2D(P->GetActorLocation(),Sites[I].Position)<=FMath::Square(WorkReach)||NearSubmarine(WorkReach)))
    {
        int32 K=NextRepairStage();
        if (K<3 && Sites[I].Kind==5+K && (!bWelderRequired || bHasWelder) && Inventory[K]>=2)
        {
            if (RepairSite!=I) RepairProgress=0;
            RepairSite=I; RepairProgress+=Dt; bRepairing=true; bHidden=false;
            if (RepairProgress>=4)
            {
                Inventory[K]-=2; Repaired[K]=true; RepairProgress=0; RepairSite=INDEX_NONE;
                PlayCue(K==0 ? TEXT("battery_charge") : K==2 ? TEXT("departure_engine") : TEXT("repair_complete"));
                Experience->Mark(UAbyssExperienceComponent::Repair);
                P->PlayAction(TEXT("Install"));
                UpdateSubmarineModel();
                Notify(FString::Printf(TEXT("%s installed. %s"), Abyss::Items[K], Repaired[0]&&Repaired[1]&&Repaired[2] ? TEXT("수리 완료 · 잠수함 가까이에서 [E] 탑승 후 운전석에서 [F] 출항") : TEXT("Subsystem restored.")),TEXT("repair"),45);
            }
        }
    }
    if (!bRepairing) { RepairProgress=0; RepairSite=INDEX_NONE; }
    bChasing=false; Alert=FMath::FInterpTo(Alert,0.f,Dt,3);
    if (RoamingKraken)
    {
        UpdateKrakenAwareness();
        const FVector Next=AdvanceKraken(Dt);
        FVector Heading=Next-RoamingKraken->GetActorLocation();
        if (Heading.IsNearlyZero()) Heading=RoamingKraken->GetActorRightVector();
        RoamingKraken->SetActorLocationAndRotation(Next,FMath::RInterpTo(RoamingKraken->GetActorRotation(),Heading.Rotation()+FRotator(0,90,0),Dt,2.5f));
        const bool bSearching = !bInsideBuilding && !bHidden && FVector::DistSquared2D(Next, P->GetActorLocation()) < FMath::Square(1300.f);
        FCollisionQueryParams KrakenSight;
        KrakenSight.AddIgnoredActor(P);
        KrakenSight.AddIgnoredActor(RoamingKraken);
        const bool bAttack = DamageCooldown <= 0.f && bSearching &&
            FVector::Dist2D(Next, P->GetActorLocation()) < 650 && FMath::Abs(Next.Z-P->GetActorLocation().Z) < 900 &&
            !GetWorld()->LineTraceTestByChannel(Next,P->GetActorLocation(),ECC_Visibility,KrakenSight);
        UpdateCreatureAnimation(RoamingKraken, true, bSearching, bAttack);
        if (bAttack) DamageDiver(35);
    }
    TickHunter(Hunter,HunterLight,Memory,LastKnown,PatrolIndex,Dt,bRepairing);
// [AI: ChatGPT] 시작 - 탐사 보조 드론 기능 구현
    for (FAbyssHunter& Enemy:ExtraHunters)
        TickHunter(Enemy.Actor,Enemy.Light,Enemy.Memory,Enemy.LastKnown,Enemy.PatrolIndex,Dt,bRepairing);
    // [AI: ChatGPT] 시작 - 같은 Tick의 치명상 뒤 드론 재활성화 방지
    if(bEnded)return;
    // [AI] 끝
    DroneSupport->Advance(Dt);
// [AI] 끝
}
// [AI] 끝

float AAbyssGameMode::KrakenRadius() const
{
    const auto* Skin=RoamingKraken ? RoamingKraken->FindComponentByClass<USkeletalMeshComponent>() : nullptr;
    if (!Skin || !Skin->GetSkeletalMeshAsset()) return 300.f;
    const FBoxSphereBounds Bounds=Skin->GetSkeletalMeshAsset()->GetBounds();
    return FMath::Clamp(FMath::Min(Bounds.BoxExtent.X,Bounds.BoxExtent.Y)*Skin->GetComponentScale().X*.6f,150.f,600.f);
}

void AAbyssGameMode::HearKrakenNoise(const FVector& Position)
{
    if(!RoamingKraken||IsRepairBayPoint(Position))return;
    bKrakenTrackingLight=false;
    KrakenInvestigateTarget=Position;bKrakenInvestigatingNoise=true;
    KrakenClearanceAge=1.f;
    KrakenInvestigateRemaining=FMath::Clamp(FVector::Dist2D(RoamingKraken->GetActorLocation(),Position)/900.f+18.f,18.f,180.f);
}

FVector AAbyssGameMode::AdvanceKraken(float Dt,bool bReviewFullRate)
{
    const FVector Current=RoamingKraken->GetActorLocation();FVector Goal;
    if(KrakenInvestigateRemaining>0)
    {
        KrakenInvestigateRemaining=FMath::Max(0.f,KrakenInvestigateRemaining-Dt);
        Goal=FVector(KrakenInvestigateTarget.X,KrakenInvestigateTarget.Y,FMath::Max(550.f,float(KrakenInvestigateTarget.Z)+600.f));
        if(FVector::DistSquared2D(Current,Goal)<FMath::Square(400.f))KrakenInvestigateRemaining=FMath::Min(KrakenInvestigateRemaining,5.f);
        if(KrakenInvestigateRemaining<=0)
        {
            bKrakenInvestigatingNoise=false;
            double Best=TNumericLimits<double>::Max();float Along=0;
            for(int32 I=1;I<KrakenRoute.Num();++I)
            {
                Along+=FVector::Dist(KrakenRoute[I-1],KrakenRoute[I]);const double D=FVector::DistSquared(Current,KrakenRoute[I]);
                if(D<Best){Best=D;KrakenPatrolAlong=Along;}
            }
        }
    }
    else if(KrakenRoute.Num()>1&&KrakenRouteLength>0)
    {
        float Along=FMath::Fmod(KrakenPatrolAlong,KrakenRouteLength);Goal=KrakenRoute.Last();
        for(int32 I=1;I<KrakenRoute.Num();++I)
        {
            const float Length=FVector::Dist(KrakenRoute[I-1],KrakenRoute[I]);
            if(Along<=Length){Goal=FMath::Lerp(KrakenRoute[I-1],KrakenRoute[I],Length>0?Along/Length:0.f);break;}Along-=Length;
        }
        if(FVector::DistSquared2D(Current,Goal)<FMath::Square(300.f))KrakenPatrolAlong+=800.f*Dt;
    }
    else
    {
        const float Phase=Elapsed*.032f;Goal=FVector(18500.f*FMath::Sin(Phase),16500.f*FMath::Sin(2*Phase),550);
    }
    const float Speed=KrakenInvestigateRemaining>0?1000.f:800.f;
    FVector Next=FMath::VInterpConstantTo(Current,Goal,Dt,Speed);
    FCollisionQueryParams Query;Query.AddIgnoredActor(RoamingKraken);Query.AddIgnoredActor(UGameplayStatics::GetPlayerPawn(this,0));
    const FCollisionShape Core=FCollisionShape::MakeSphere(KrakenRadius()*.5f);
    constexpr float CruiseCap=18000.f;
    const FVector Direction=(Goal-Current).GetSafeNormal2D();
    KrakenClearanceAge+=Dt;
    // Look ahead and gain clearance before crossing a roof; never teleport to the sound.
    // Cache only the roof search, at most 0.1s / 1m. Actual movement collision is swept every frame.
    if(bReviewFullRate || KrakenClearanceAge>=.1f || FVector::DistSquared2D(Next,KrakenClearanceAt)>=FMath::Square(100.f) ||
        (Direction-KrakenClearanceDirection).SizeSquared()>.01f)
    {
        TArray<FHitResult> Roofs;
        KrakenClearanceFloor=0.f;
        for(float Ahead:{0.f,500.f,1200.f})
        {
            const FVector At=Next+Direction*FMath::Min(Ahead,float(FVector::Dist2D(Next,Goal)));
            Roofs.Reset();
            GetWorld()->SweepMultiByChannel(Roofs,FVector(At.X,At.Y,20000),FVector(At.X,At.Y,-200),FQuat::Identity,ECC_WorldStatic,Core,Query);
            ++ReviewRoofSweeps;
            for(const FHitResult& Roof:Roofs)
                if(!Roof.bStartPenetrating&&Roof.Location.Z+120.f<=CruiseCap){KrakenClearanceFloor=FMath::Max(KrakenClearanceFloor,float(Roof.Location.Z)+120.f);break;}
        }
        KrakenClearanceAt=Next;KrakenClearanceDirection=Direction;KrakenClearanceAge=0.f;
    }
    const float Floor=FMath::Max(float(Goal.Z),KrakenClearanceFloor);
    Next.Z=FMath::FInterpConstantTo(float(Current.Z),Floor,Dt,Floor>Current.Z?2000.f:700.f);
    FHitResult Hit;
    Next=AvoidRepairBay(Current,Next,KrakenRadius());
    if(GetWorld()->SweepSingleByChannel(Hit,Current,Next,FQuat::Identity,ECC_WorldStatic,Core,Query))
    {
        Next=Current;
        const FVector Rise=Current+FVector(0,0,2000.f*Dt);
        if(Current.Z<CruiseCap&&!GetWorld()->SweepTestByChannel(Current,Rise,FQuat::Identity,ECC_WorldStatic,Core,Query))Next=Rise;
    }
    KrakenHeight=Next.Z;return Next;
}

void AAbyssGameMode::UpdateBuilding()
{
    APawn* P=UGameplayStatics::GetPlayerPawn(this,0);
    if (!P) return;
    if (bImportedCity)
    {
        bInsideBuilding=false;
        const FVector Pos=P->GetActorLocation();
        for (FAbyssCityInterior& Interior : CityInteriors)
        {
            const FVector Offset=Pos-Interior.Center;
            // ST-063 1인칭 전용이라 벽·지붕 투명 처리는 없다. 실내에 있는지만 기록한다(조명·추적 판정용).
            const bool bInside=EscapePhase==0 && FMath::Abs(Offset.X)<Interior.Extent.X-20 &&
                FMath::Abs(Offset.Y)<Interior.Extent.Y-20 && Offset.Z<0 && Offset.Z>-1200;
            bInsideBuilding |= bInside;
            if (bInside==Interior.bInside) continue;
            Interior.bInside=bInside;
            UE_LOG(LogTemp,Display,TEXT("INTERIOR_ENTER %s inside=%d phase=%d"),*Interior.Roof->GetName(),bInside?1:0,EscapePhase);
        }
        return;
    }
    const FVector D=P->GetActorLocation()-BuildingCenter;
    bInsideBuilding=FMath::Abs(D.X)<BuildingExtent.X && FMath::Abs(D.Y)<BuildingExtent.Y;
}

