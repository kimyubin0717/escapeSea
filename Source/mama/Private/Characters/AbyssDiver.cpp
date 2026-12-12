// 역할 — 잠수부 이동·충돌·시선과 1인칭 장비 동작을 처리한다.
#include "Characters/AbyssDiver.h"
#include "Characters/AbyssBlendAnimInstance.h"
#include "World/AbyssExplorationComponent.h"
#include "Game/AbyssExperienceComponent.h"
#include "Status/AbyssConditionsComponent.h"
#include "Player/AbyssController.h"
#include "Game/GameModeLookup.h"
#include "Camera/CameraComponent.h"
#include "Camera/CameraTypes.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkinnedAssetCommon.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/FloatingPawnMovement.h"
#include "Engine/GameViewportClient.h"
#include "Misc/App.h"
#include "Components/SphereComponent.h"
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
#include "Kismet/GameplayStatics.h"
#include "InputCoreTypes.h"
#include "TimerManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "GameFramework/PlayerInput.h"
#include "UnrealClient.h"
#include "InputKeyEventArgs.h"
#include "Engine/Texture.h"

#include "Common/GameConstants.h"
AAbyssDiver::AAbyssDiver()
{
    PrimaryActorTick.bCanEverTick = true;
    Collision = CreateDefaultSubobject<USphereComponent>(TEXT("DiverCollision"));
    SetRootComponent(Collision);
    Collision->InitSphereRadius(36);
    Collision->SetCollisionProfileName(TEXT("Pawn"));
    Collision->SetSimulatePhysics(false);
    Movement=CreateDefaultSubobject<UFloatingPawnMovement>(TEXT("DiverMovement"));
    Movement->SetUpdatedComponent(Collision);
    Movement->PrimaryComponentTick.bCanEverTick=false;
    DiverMesh=CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Diver"));
    DiverMesh->SetupAttachment(RootComponent);
    DiverMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    DiverMesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
    DiverMesh->SetRelativeLocation(FVector(0,0,-60));
    DiverMesh->SetRelativeScale3D(FVector(1.55f));
    DiverMesh->SetRelativeRotation(FRotator(0,-90,0));
    DiverMesh->SetSkeletalMesh(LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/IntegratedCity/Player/Meshes/SK_Diver.SK_Diver")));
    // 이동 자세 전환은 에디터 AnimBP(Blend Poses by EAbyssDiverPose), 단발 동작은 그 위 Slot 몽타주.
    DiverMesh->SetAnimationMode(EAnimationMode::AnimationBlueprint);
    DiverMesh->SetAnimInstanceClass(LoadClass<UAnimInstance>(nullptr,TEXT("/Game/IntegratedCity/Animation/ABP_Diver.ABP_Diver_C")));
    if (const USkeletalMesh* Model = DiverMesh->GetSkeletalMeshAsset())
        DiverMesh->SkinCacheUsage.Init(ESkinCacheUsage::Disabled, Model->GetLODNum());
    HandLamp=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HandLamp"));
    HandLamp->SetupAttachment(DiverMesh,TEXT("hand_r"));
    // The animated hand carries the FBX unit conversion. Keep the lamp at diver scale.
    HandLamp->SetUsingAbsoluteScale(true);
    HandLamp->SetRelativeScale3D(DiverMesh->GetRelativeScale3D());
    HandLamp->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Game/IntegratedCity/Equipment/Meshes/SM_DiveLight.SM_DiveLight")));
    HandLamp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("TopDownCameraBoom"));
    CameraBoom->SetupAttachment(RootComponent);
    CameraBoom->SetUsingAbsoluteRotation(true);
    CameraBoom->SetWorldRotation(FRotator(EyePitch,ViewYaw,0));
    // 1인칭 전용: 팔 길이 0, 눈높이 70cm. 몸과 손전등 모델은 본인 화면에서 숨긴다.
    CameraBoom->TargetArmLength = 0;
    CameraBoom->TargetOffset=FVector(0,0,70);
    CameraBoom->bUsePawnControlRotation = false;
    CameraBoom->bInheritPitch = false;
    CameraBoom->bInheritYaw = false;
    CameraBoom->bInheritRoll = false;
    CameraBoom->bDoCollisionTest = false;
    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("TopDownCamera"));
    Camera->SetupAttachment(CameraBoom,USpringArmComponent::SocketName);
    Camera->bUsePawnControlRotation = false;
    Camera->FieldOfView = 85;
    DiverMesh->SetOwnerNoSee(true);
    DiverMesh->SetCastShadow(false);
    HandLamp->SetOwnerNoSee(true);
    HandLamp->SetCastShadow(false);
    // 1인칭 팔: 눈(메시 기준 앞 10cm·높이 162cm)이 카메라에 오도록 두고, 손이 화면 아래쪽에 보이게 25° 들어 올린다.
    FPArms=CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("FirstPersonArms"));
    FPArms->SetupAttachment(Camera);
    USkeletalMesh* ViewMesh=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/IntegratedCity/Player/FirstPerson/Articulated/SK_Diver_FP.SK_Diver_FP"));
    FPArms->SetSkeletalMesh(ViewMesh?ViewMesh:DiverMesh->GetSkeletalMeshAsset());
    FPArms->SetAnimationMode(EAnimationMode::AnimationBlueprint);
    FPArms->SetAnimInstanceClass(LoadClass<UAnimInstance>(nullptr,TEXT("/Game/IntegratedCity/Animation/ABP_DiverFP.ABP_DiverFP_C")));
    FPArms->SetRelativeTransform(FTransform(FRotator(0,-90,0),FVector(-10,0,-162))*FTransform(FRotator(25,0,0)));
    FPArms->SetOnlyOwnerSee(true);
    FPArms->SetCastShadow(false);
    FPArms->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    FPArms->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
    FPArms->SetBoundsScale(2.f);   // 화면 가장자리에서 팔이 잘려 사라지지 않게
    FPLamp=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FirstPersonLamp"));
    FPLamp->SetupAttachment(FPArms,TEXT("hand_r"));
    FPLamp->SetUsingAbsoluteScale(true);
    FPLamp->SetRelativeScale3D(FVector(1.f));
    FPLamp->SetStaticMesh(HandLamp->GetStaticMesh());
    FPLamp->SetOnlyOwnerSee(true);
    FPLamp->SetCastShadow(false);
    FPLamp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    FPPickup=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FirstPersonPickup"));
    FPPickup->SetupAttachment(FPArms,TEXT("pickup_grip_l"));
    FPPickup->SetUsingAbsoluteScale(true);
    FPPickup->SetOnlyOwnerSee(true);
    FPPickup->SetCastShadow(false);
    FPPickup->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    FPPickup->SetVisibility(false);
    FPPickup->LightingChannels.bChannel0=false;
    FPPickup->LightingChannels.bChannel1=true;
    // 어두운 물속에서도 내 팔이 보이게 눈앞에 약한 보조광(반경 110cm라 주변 밝기에는 거의 영향 없음).
    FPFill=CreateDefaultSubobject<UPointLightComponent>(TEXT("FirstPersonFill"));
    FPFill->SetupAttachment(Camera);
    FPFill->SetRelativeLocation(FVector(15,0,5));
    FPFill->SetIntensity(150.f);
    FPFill->SetAttenuationRadius(110.f);
    FPFill->SetLightColor(FLinearColor(.75f,.9f,1.f));
    FPFill->SetCastShadows(false);
    // 손이 손전등 원뿔 바로 앞에 있어 하얗게 타므로, 1인칭 팔·손전등 모델은 조명 채널 1(보조광)만 받는다.
    FPArms->LightingChannels.bChannel0=false; FPArms->LightingChannels.bChannel1=true;
    FPLamp->LightingChannels.bChannel0=false; FPLamp->LightingChannels.bChannel1=true;
    FPFill->LightingChannels.bChannel0=false; FPFill->LightingChannels.bChannel1=true;
    Flashlight = CreateDefaultSubobject<USpotLightComponent>(TEXT("MouseFlashlight"));
    // 1인칭: 눈 바로 아래 오른쪽에서 시선 방향으로 나가는 큰 원뿔. 정면에 둥근 빛이 맺히고
    // 물속 부유물(볼류메트릭 안개)에 빛줄기가 보이도록 산란을 키운다.
    Flashlight->SetupAttachment(Camera);
    Flashlight->SetRelativeLocation(FVector(10,14,-14));
    Flashlight->SetIntensity(90000);
    Flashlight->SetAttenuationRadius(7500);
    Flashlight->SetInnerConeAngle(24);
    Flashlight->SetOuterConeAngle(38);
    Flashlight->SetLightColor(FLinearColor(0.65, 0.88, 1));
    Flashlight->SetCastShadows(true);
    Flashlight->SetVolumetricScatteringIntensity(1.5f);
    DiveGlow = CreateDefaultSubobject<UPointLightComponent>(TEXT("DiveLamp"));
    UPointLightComponent* Glow = DiveGlow;
    Glow->SetupAttachment(RootComponent);
    Glow->SetRelativeLocation(FVector(0, 0, 110));
    Glow->SetIntensity(260);
    Glow->SetAttenuationRadius(520);
    Glow->SetLightColor(Abyss::Teal);
}

void AAbyssDiver::BeginPlay()
{
    Super::BeginPlay();
    UMaterialInterface* BubbleMaterial=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/IntegratedCity/Effects/M_FXBubble"));
    // A fixed pool keeps the breathing effect bounded, even during long sessions.
    for (int32 I=0; I<24; ++I)
    {
        UStaticMeshComponent* Bubble=NewObject<UStaticMeshComponent>(this);
        Bubble->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere")));
        if(BubbleMaterial)Bubble->SetMaterial(0,BubbleMaterial);
        Bubble->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Bubble->SetCastShadow(false);
        Bubble->RegisterComponent();
        Bubble->SetVisibility(false);
        Bubbles.Add(Bubble); BubbleAges.Add(-1); BubbleOrigins.Add(FVector::ZeroVector);
    }
    const FString ClipPath=TEXT("/Game/IntegratedCity/Player/Meshes/SK_Diver_Anim_Armature_DV_");
    IdleClip=LoadObject<UAnimSequence>(nullptr,*(ClipPath+TEXT("SwimIdle")));
    SwimClip=LoadObject<UAnimSequence>(nullptr,*(ClipPath+TEXT("Swim")));
    SprintClip=LoadObject<UAnimSequence>(nullptr,*(ClipPath+TEXT("SwimFast")));
    for (const TCHAR* Name : {TEXT("Pickup"),TEXT("Install"),TEXT("Hit"),TEXT("Death"),TEXT("Hide_Enter"),TEXT("Hide_Idle"),TEXT("Hide_Exit"),TEXT("Repair_Start"),TEXT("Repair_LoopA"),TEXT("Repair_LoopB"),TEXT("Repair_LoopC"),TEXT("Repair_End"),TEXT("TurnL"),TEXT("TurnR"),TEXT("SwimTurnL"),TEXT("SwimTurnR"),TEXT("SwimFastTurnL"),TEXT("SwimFastTurnR")})
        ActionClips.Add(FName(Name),LoadObject<UAnimSequence>(nullptr,*(ClipPath+Name)));
    CurrentClip=IdleClip;
    const TCHAR* FPFolder=FPArms->GetBoneIndex(TEXT("pickup_grip_l"))!=INDEX_NONE ? TEXT("FirstPerson/Articulated") : TEXT("FirstPerson");
    for (const TCHAR* Name : {TEXT("FP_Idle"),TEXT("FP_Swim"),TEXT("FP_LightToggle"),TEXT("FP_OpenChest"),TEXT("FP_OpenSafe"),TEXT("FP_Pickup"),TEXT("FP_Repair")})
        FPClips.Add(FName(Name),LoadObject<UAnimSequence>(nullptr,*FString::Printf(TEXT("/Game/IntegratedCity/Player/%s/%s.%s"),FPFolder,Name,Name)));
    // 1인칭 팔은 머리(목 아래)·다리를 숨기고 팔과 상체만 남긴다.
    for (const TCHAR* Bone : {TEXT("neck_01"),TEXT("thigh_l"),TEXT("thigh_r")}) FPArms->HideBoneByName(Bone,PBO_None);
    if (!Cast<UAbyssDiverAnimInstance>(DiverMesh->GetAnimInstance()) || !Cast<UAbyssDiverAnimInstance>(FPArms->GetAnimInstance()))
        UE_LOG(LogTemp,Error,TEXT("DIVER_ANIMBP_MISSING ABP_Diver/ABP_DiverFP (parent must be AbyssDiverAnimInstance)"));
    UE_LOG(LogTemp,Display,TEXT("DIVE_KIT diver=%s hand=%d lamp=%s beam=%s idle=%s swim=%s fast=%s"),
        *GetNameSafe(DiverMesh->GetSkeletalMeshAsset()),DiverMesh->GetBoneIndex(TEXT("hand_r")),
        *GetNameSafe(HandLamp->GetStaticMesh()),*GetNameSafe(Flashlight->GetAttachParent()),
        *GetNameSafe(IdleClip),*GetNameSafe(SwimClip),*GetNameSafe(SprintClip));
}

void AAbyssDiver::PlayAction(FName Action)
{
    UAnimSequence* ActionClip=ActionClips.FindRef(Action);
    if (UAnimSequence* Clip=ActionClip)
    {
        ActionRemaining=Clip->GetPlayLength();
        CurrentClip=Clip;
        if (auto* Blend=UAbyssBlendAnimInstance::Ensure(DiverMesh)) { Blend->bReturnAfterAction=Action!=TEXT("Death"); Blend->Play(Clip,false,.15f); }
    }
    // 몸 동작에 맞는 1인칭 팔 동작(상자·금고는 호출한 쪽에서 따로 고른다).
    if (Action==TEXT("Pickup") || Action==TEXT("Install")) PlayFirstPerson(TEXT("FP_Pickup"));
}
void AAbyssDiver::PlayFirstPerson(FName Clip)
{
    FinishGearPickup();
    UAnimSequence* Anim=FPClips.FindRef(Clip);
    auto* Blend=Anim ? UAbyssBlendAnimInstance::Ensure(FPArms) : nullptr;
    if (!Blend) return;
    FPAction=Clip; FPActionRemaining=Anim->GetPlayLength();
    Blend->Play(Anim,false,.12f); Blend->SetTime(0.f);
    UE_LOG(LogTemp,Display,TEXT("FP_ACTION %s %.2fs"),*Clip.ToString(),FPActionRemaining);
}

void AAbyssDiver::FinishGearPickup()
{
    if(AActor* Source=GearBeforeGrip.Get())Source->SetActorHiddenInGame(true);
    GearBeforeGrip.Reset();
    FPPickup->SetVisibility(false);
    FPPickup->SetStaticMesh(nullptr);
}

void AAbyssDiver::PlayGearPickup(AActor* Source)
{
    PlayAction(TEXT("Pickup"));
    if(!Source)return;
    auto* Mesh=Source->FindComponentByClass<UStaticMeshComponent>();
    if(!Mesh || !Mesh->GetStaticMesh() || FPAction!=TEXT("FP_Pickup") || FPArms->GetBoneIndex(TEXT("pickup_grip_l"))==INDEX_NONE)
    {
        Source->SetActorHiddenInGame(true);
        return;
    }
    FPPickup->SetStaticMesh(Mesh->GetStaticMesh());
    GearBeforeGrip=Source;
}
namespace
{
    constexpr float RepairViewFov=85.f;
}

FTransform AAbyssDiver::FrameRepairView(const UStaticMeshComponent& Hull,float Aspect) const
{
    const FBox HullBox=Hull.Bounds.GetBox();
    FBox Frame=HullBox;
    Frame+=GetActorLocation()+FVector(0,0,74);
    Frame+=GetActorLocation()-FVector(0,0,58);
    const FVector Look=Frame.GetCenter();
    const FVector Extent=Frame.GetExtent();
    const float Horizontal=FMath::Tan(FMath::DegreesToRadians(RepairViewFov*.5f));
    const float Vertical=Horizontal/Aspect;
    const float Facing=(Look-GetActorLocation()).Rotation().Yaw;
    const FVector LongAxis=HullBox.GetExtent().Y>HullBox.GetExtent().X ? FVector::RightVector : FVector::ForwardVector;
    const auto* G=Abyss::Game(this);
    const bool bInsideBay=G && G->IsRepairBayPoint(HullBox.GetCenter());
    FCollisionQueryParams Query(SCENE_QUERY_STAT(RepairView),false,this);
    Query.AddIgnoredActor(Hull.GetOwner());
    TArray<AActor*> Cabins;
    UGameplayStatics::GetAllActorsWithTag(this,TEXT("AbyssMk2Cabin"),Cabins);
    Query.AddIgnoredActors(Cabins);

    FTransform Best(Camera->GetComponentTransform());
    float BestScore=MAX_flt;
    for(float Pitch:{-26.f,-33.f,-19.f,-14.f})
    {
        for(int32 Step=0;Step<24;++Step)
        {
            const FRotator Rotation(Pitch,Facing+Step*15.f,0.f);
            const FRotationMatrix Axes(Rotation);
            const FVector Forward=Axes.GetUnitAxis(EAxis::X);
            const FVector Right=Axes.GetUnitAxis(EAxis::Y);
            const FVector Up=Axes.GetUnitAxis(EAxis::Z);
            float Distance=1.f;
            for(float X:{-1.f,1.f})for(float Y:{-1.f,1.f})for(float Z:{-1.f,1.f})
            {
                const FVector Offset=Extent*FVector(X,Y,Z);
                const float HorizontalFit=FMath::Abs(FVector::DotProduct(Offset,Right))/(Horizontal*.86f);
                const float VerticalFit=FMath::Abs(FVector::DotProduct(Offset,Up))/(Vertical*.82f);
                Distance=FMath::Max(Distance,FMath::Max(HorizontalFit,VerticalFit)-float(FVector::DotProduct(Offset,Forward)));
            }
            Distance+=25.f;
            const FVector Eye=Look-Forward*Distance;
            const float SidePreference=FMath::Abs(FRotator::NormalizeAxis(Rotation.Yaw-Facing))*.8f;
            const float AlongHull=FMath::Abs(FVector::DotProduct(Forward.GetSafeNormal2D(),LongAxis));
            float Score=Distance+SidePreference+750.f*FMath::Abs(AlongHull-.45f);
            if(bInsideBay && !G->IsRepairBayPoint(Eye,-24.f))Score+=100000.f;
            if(GetWorld()->OverlapBlockingTestByChannel(Eye,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(18.f),Query))
                Score+=50000.f;
            const FVector HullCenter=HullBox.GetCenter(),HullExtent=HullBox.GetExtent();
            for(const FVector Sample:{HullCenter,HullCenter+FVector(0,HullExtent.Y*.76f,0),
                HullCenter-FVector(0,HullExtent.Y*.76f,0),HullCenter+FVector(0,0,HullExtent.Z*.65f),GetActorLocation()})
            {
                if(GetWorld()->LineTraceTestByChannel(Eye,Sample,ECC_Visibility,Query))Score+=5000.f;
            }
            if(Score<BestScore){BestScore=Score;Best=FTransform(Rotation,Eye);}
        }
    }
    return Best;
}

void AAbyssDiver::CalcCamera(float DeltaTime,FMinimalViewInfo& OutResult)
{
    Camera->GetCameraView(DeltaTime,OutResult);
    const AAbyssGameMode* G=Abyss::Game(this);
    const bool bShowRepair=G && G->SubmarineHull && G->GetRepairSite()!=INDEX_NONE && G->GetEscapePhase()==0 && !G->IsEnded();
    if(!bShowRepair)
    {
        if(bRepairView)
        {
            bRepairView=false;
            DiverMesh->SetOwnerNoSee(true);
            HandLamp->SetOwnerNoSee(true);
        }
        return;
    }
    int32 Width=0,Height=0;
    if(const auto* PC=Cast<APlayerController>(GetController()))PC->GetViewportSize(Width,Height);
    const float Aspect=Width>0 && Height>0 ? float(Width)/float(Height) : 16.f/9.f;
    if(!bRepairView || !FMath::IsNearlyEqual(RepairViewAspect,Aspect))
    {
        RepairView=FrameRepairView(*G->SubmarineHull,Aspect);
        RepairViewAspect=Aspect;
        bRepairView=true;
        DiverMesh->SetOwnerNoSee(false);
        HandLamp->SetOwnerNoSee(false);
        UE_LOG(LogTemp,Display,TEXT("REPAIR_VIEW stage=%d eye=%s view=%s"),G->NextRepairStage()+1,*RepairView.GetLocation().ToString(),*RepairView.Rotator().ToString());
    }
    FPArms->SetVisibility(false,true);
    OutResult.Location=RepairView.GetLocation();
    OutResult.Rotation=RepairView.Rotator();
    OutResult.FOV=RepairViewFov;
}

void AAbyssDiver::UpdateFirstPerson(float Dt, bool bMoving)
{
    FPActionRemaining=FMath::Max(0.f,FPActionRemaining-Dt);
    const AAbyssGameMode* G=Abyss::Game(this);
    // 평소에는 손을 숨기고, 동작(손전등·상자·금고·줍기·수리) 중에만 보인다.
    // 은신·사망·탈출 연출 중에는 동작이 있어도 숨긴다.
    const bool bShow=FPActionRemaining>0.f && G && G->GetRepairSite()==INDEX_NONE && !G->IsDiverHidden() && !G->IsEnded() && G->GetEscapePhase()==0;
    FPArms->SetVisibility(bShow,true);
    if(UStaticMesh* Held=FPPickup->GetStaticMesh())
    {
        if(!bShow)
            FinishGearPickup();
        else if(AActor* Source=GearBeforeGrip.Get())
        {
            FPPickup->SetVisibility(false);
            const auto* Pickup=FPClips.FindRef(TEXT("FP_Pickup")).Get();
            if(Pickup && Pickup->GetPlayLength()-FPActionRemaining>=.46f)
            {
                const FBox Box=Held->GetBoundingBox();
                const bool bWelder=Held->GetFName()==TEXT("SM_Welder");
                const FVector Anchor=bWelder ? FVector(Box.GetCenter().X,Box.GetCenter().Y,Box.Max.Z-3.f)
                    : FVector(Box.GetCenter().X,Box.GetCenter().Y+Box.GetExtent().Y*.65f,Box.GetCenter().Z);
                const FTransform Grip=FPArms->GetSocketTransform(TEXT("pickup_grip_l"));
                const FVector Scale(.63f);
                const FTransform HeldWorld(Grip.GetRotation(),Grip.GetLocation()-Grip.GetRotation().RotateVector(Anchor*Scale),Scale);
                FPPickup->SetWorldTransform(HeldWorld);
                Source->SetActorHiddenInGame(true);
                GearBeforeGrip.Reset();
                FPPickup->SetVisibility(true);
            }
        }
    }
    // FP_Idle의 손바닥 아래 몸통 위치를 손 뼈 기준으로 기록한다.
    if (!bFPLampGripped && FPAction.IsNone())
    {
        const FTransform Eye=Camera->GetComponentTransform();
        const FTransform Hand=FPArms->GetSocketTransform(TEXT("hand_r"));
        if (FVector::Dist(Eye.InverseTransformPosition(Hand.GetLocation()),FVector(40.f,15.39f,-12.5f))<2.f)
        {
            // SM_DiveLight 헤드(렌즈)는 +X, 원점은 꼬리. 시선보다 6° 위를 향한다.
            FPLamp->SetRelativeTransform((FTransform(FRotator(6,0,0),FVector(41.32f,9.78f,-15.71f))*Eye).GetRelativeTransform(Hand));
            FPLamp->SetRelativeScale3D(FVector(1.f));
            bFPLampGripped=true;
            UE_LOG(LogTemp,Display,TEXT("FP_LAMP_GRIP rel=%s"),*FPLamp->GetRelativeTransform().ToString());
        }
    }
    if (FPActionRemaining>0.f) return;
    FPAction=NAME_None;
    if (auto* Anim=Cast<UAbyssDiverAnimInstance>(FPArms->GetAnimInstance()))
        Anim->Pose=G && G->GetRepairSite()!=INDEX_NONE ? EAbyssDiverPose::RepairA : bMoving ? EAbyssDiverPose::Swim : EAbyssDiverPose::Idle;
}

void AAbyssDiver::UpdateBubbles(float Dt, bool bBreathing)
{
    BubbleTime+=Dt;
    BubbleClock+=Dt;
    AAbyssGameMode* G=Abyss::Game(this);
    const float Interval=G ? G->BubbleInterval : 1.2f;
    if (bBreathing && BubbleClock>=Interval && Bubbles.Num()>0)
    {
        BubbleClock=0; ++BubbleBursts;
        for (int32 I=0; I<4; ++I)
        {
            int32 K=NextBubble++ % Bubbles.Num();
            BubbleAges[K]=0;
            // 호흡기 위치(눈 바로 아래 앞)에서 나와 시야 앞을 지나 올라가야 보인다.
            const FVector Eye=Camera->GetComponentLocation();const FRotator Flat(0,Camera->GetComponentRotation().Yaw,0);
            BubbleOrigins[K]=Eye+Flat.Vector()*FMath::FRandRange(42.f,60.f)+FRotationMatrix(Flat).GetUnitAxis(EAxis::Y)*FMath::FRandRange(-12.f,12.f)+FVector(0,0,-34+I*5);
            Bubbles[K]->SetWorldScale3D(FVector(FMath::FRandRange(0.035f,0.075f)));
            Bubbles[K]->SetVisibility(true);
        }
    }
    for (int32 I=0; I<Bubbles.Num(); ++I)
    {
        if (BubbleAges[I]<0) continue;
        BubbleAges[I]+=Dt;
        if (BubbleAges[I]>=2.8f) { BubbleAges[I]=-1; Bubbles[I]->SetVisibility(false); continue; }
        const float Age=BubbleAges[I];
        Bubbles[I]->SetWorldLocation(BubbleOrigins[I]+FVector(FMath::Sin(Age*3+I)*12,FMath::Cos(Age*2+I)*12,Age*85));
    }
}

void AAbyssDiver::Orbit(float DeltaX, float DeltaY)
{
    if(auto* G=Abyss::Game(this))
    {
        DeltaX*=G->Experience->MouseSensitivity;
        DeltaY*=G->Experience->MouseSensitivity*(G->Experience->bInvertY ? -1.f : 1.f);
        if(!FMath::IsNearlyZero(DeltaX)||!FMath::IsNearlyZero(DeltaY))G->Experience->Mark(UAbyssExperienceComponent::Look);
    }
    ViewYaw=FRotator::NormalizeAxis(ViewYaw+DeltaX*.65f);
    EyePitch=FMath::Clamp(EyePitch+DeltaY*.65f,-80.f,80.f);
    CameraBoom->SetWorldRotation(FRotator(EyePitch,ViewYaw,0));
}
// AI 시작
void AAbyssDiver::Tick(float Dt)
{
    Super::Tick(Dt);
    AAbyssController* PC = Cast<AAbyssController>(GetController());
    AAbyssGameMode* G = Abyss::Game(this);
    if(G)
    {
        Camera->PostProcessSettings.bOverride_AutoExposureBias=G->Experience->bDarkLighting;
        Camera->PostProcessSettings.AutoExposureBias=-1.f;
    }
    if (!PC || !G) return;
    if(!G->bStartupUIReady && !G->bSmokeTest){bSprinting=false;return;}
    if (G->GetEscapePhase()>0) { FinishGearPickup(); bSprinting=false; UpdateBubbles(Dt,false); return; }
    if (G->IsEnded() && FPPickup->GetStaticMesh()) FinishGearPickup();
    DiverMesh->bPauseAnims=(G->IsMenuOpen() || G->IsInventoryOpen()) && !G->IsEnded();
    const bool bFocused=FApp::IsUnattended() || (FApp::HasFocus() && GEngine && GEngine->GameViewport &&
        GEngine->GameViewport->Viewport && GEngine->GameViewport->Viewport->HasFocus());
    const bool bPlaying = G->IsGameplayScreen() && bFocused;
    if (!bPlaying)
    {
        FocusSettling=.15f;
        if (bHadGameplayFocus && PC->PlayerInput) PC->PlayerInput->FlushPressedKeys();
    }
    else FocusSettling=FMath::Max(0.f,FocusSettling-Dt);
    DiverMesh->bPauseAnims=(!bPlaying||FocusSettling>0.f)&&!G->IsEnded();
    if (bPlaying && FocusSettling<=0.f && bHadGameplayFocus && Dt<.1f && PC->PlayerInput)
    {
        const float MouseX = PC->PlayerInput->GetRawKeyValue(EKeys::MouseX);
        const float MouseY = PC->PlayerInput->GetRawKeyValue(EKeys::MouseY);
        if (FMath::Abs(MouseX)<300.f && FMath::Abs(MouseY)<300.f &&
            (!FMath::IsNearlyZero(MouseX) || !FMath::IsNearlyZero(MouseY)))
            Orbit(MouseX * .5f, MouseY * .5f);
    }
    bHadGameplayFocus=bPlaying;
    if(!G->IsMenuOpen()&&!G->bAdminOpen)UpdateBubbles(Dt,!G->IsEnded() && G->Oxygen>0);
    if (!bPlaying || FocusSettling>0.f) { bSprinting=false; return; }

    auto Held = [PC](FKey Primary, FKey Alternate)
    {
        return PC->IsInputKeyDown(Primary) || PC->IsInputKeyDown(Alternate) ? 1.f : 0.f;
    };
    FVector Move(Held(EKeys::W, EKeys::Up) - Held(EKeys::S, EKeys::Down),
                 Held(EKeys::D, EKeys::Right) - Held(EKeys::A, EKeys::Left), 0);
    if (G->Exploration && G->Exploration->bMapOpen) Move = FVector::ZeroVector; // 지도 보는 동안 정지
    Move = FRotator(0, ViewYaw, 0).RotateVector(Move);
    Move *= G->Conditions->InputDirection();
    const bool bDemo=Move.IsNearlyZero() && !DemoMove.IsNearlyZero();
    if (bDemo) Move=DemoMove.GetSafeNormal2D();
    bSprinting = (PC->IsInputKeyDown(EKeys::LeftShift) || (bDemo && bDemoSprint)) && !Move.IsNearlyZero();
    // 시선(마우스)과 이동(WASD)을 분리: 몸은 항상 보는 방향을 향하고, WASD는 앞뒤·옆으로 미끄러진다.
    SetActorRotation(FRotator(0,ViewYaw,0));
    if (G->IsDiverHidden())
    {
        // 해초 무더기 가운데(빈자리)로 부드럽게 들어간다. 벽은 쓸고 지나가지 않게 sweep.
        const FVector Anchor(G->HideAnchor.X,G->HideAnchor.Y,GetActorLocation().Z);
        if(!G->HideAnchor.IsZero()&&FVector::DistSquared2D(Anchor,GetActorLocation())>4.f)SetActorLocation(FMath::VInterpTo(GetActorLocation(),Anchor,Dt,5.f),true);
    }
    // 자세 값만 정하고, 클립·섞기·재생 속도는 ABP_Diver의 Blend Poses 노드가 맡는다.
    const EAbyssDiverPose Pose=G->GetRepairSite()!=INDEX_NONE ? EAbyssDiverPose(uint8(EAbyssDiverPose::RepairA)+FMath::Clamp(G->NextRepairStage(),0,2))
        : G->IsDiverHidden() ? EAbyssDiverPose::Hide : bSprinting ? EAbyssDiverPose::SwimFast : Move.IsNearlyZero() ? EAbyssDiverPose::Idle : EAbyssDiverPose::Swim;
    auto* Anim=Cast<UAbyssDiverAnimInstance>(DiverMesh->GetAnimInstance());
    if (Anim) Anim->Pose=Pose;
    ActionRemaining=FMath::Max(0.f,ActionRemaining-Dt);
    // A collected item is already awarded; moving must immediately resume the swimming kick.
    if(!Move.IsNearlyZero() && CurrentClip==ActionClips.FindRef(TEXT("Pickup"))){ActionRemaining=0;if(Anim)Anim->StopAction();}
    if (ActionRemaining<=0.f)
    {
        UAnimSequence* PoseClips[]={IdleClip,SwimClip,SprintClip,ActionClips.FindRef(TEXT("Hide_Idle")),
            ActionClips.FindRef(TEXT("Repair_LoopA")),ActionClips.FindRef(TEXT("Repair_LoopB")),ActionClips.FindRef(TEXT("Repair_LoopC"))};
        CurrentClip=PoseClips[uint8(Pose)];
    }
    HandLamp->SetWorldRotation(GetActorRotation()+FRotator(-9,0,0));
    UpdateFirstPerson(Dt,!Move.IsNearlyZero());
    if (!Move.IsNearlyZero())
    {
        G->SetDiverHidden(false);
        const float Step=G->SwimSpeed(bSprinting)*Dt;
        MoveDiver(Move.GetSafeNormal()*(bDemo ? FMath::Min(Step,DemoMove.Size2D()) : Step));
    }
    Flashlight->SetVisibility(G->bLight && !G->IsDiverHidden());
    if(G->SubmarineHull && G->GetRepairSite()!=INDEX_NONE)
    {
        const FVector Center=G->SubmarineHull->Bounds.Origin;
        const FVector Viewer=bRepairView ? RepairView.GetLocation() : GetActorLocation();
        DiveGlow->SetWorldLocation(Center+(Viewer-Center).GetSafeNormal2D()*430.f+FVector(0,0,330));
        DiveGlow->SetAttenuationRadius(1750.f);
        DiveGlow->SetLightColor(FLinearColor(.72f,.88f,1.f));
        DiveGlow->SetIntensity(12500.f);
    }
    else
    {
        DiveGlow->SetWorldLocation(GetActorLocation()-CameraBoom->GetForwardVector()*115.f+FVector(0,0,35));
        DiveGlow->SetAttenuationRadius(520.f);
        DiveGlow->SetLightColor(Abyss::Teal);
        DiveGlow->SetIntensity(G->bLight && !G->IsDiverHidden() ? (G->Experience->bDarkLighting ? 75.f : 180.f) : 12.f);
    }
}
// AI 끝

void AAbyssDiver::MoveDiver(const FVector& Delta)
{
    AAbyssGameMode* G=Abyss::Game(this);
    if (!G || Delta.IsNearlyZero() || Delta.ContainsNaN()) return;
    FCollisionQueryParams Query;
    Query.AddIgnoredActor(this);
    const FQuat Rotation=GetActorQuat();
    FHitResult Hit;
    Movement->SafeMoveUpdatedComponent(Delta,Rotation,true,Hit);
    if (Hit.IsValidBlockingHit())
    {
        const FVector Contact=GetActorLocation();
        bool Stepped=false;
        if (G->bImportedCity && FMath::Abs(Hit.Normal.Z)<.65f)
        {
            FHitResult Up,Forward,Floor,Down;
            Movement->SafeMoveUpdatedComponent(FVector(0,0,45),Rotation,true,Up);
            if (!Up.bBlockingHit)
            {
                Movement->SafeMoveUpdatedComponent(Delta*(1-Hit.Time),Rotation,true,Forward);
                const FVector Raised=GetActorLocation();
                if (!Forward.bBlockingHit && GetWorld()->LineTraceSingleByChannel(Floor,Raised,Raised-FVector(0,0,120),ECC_WorldStatic,Query) &&
                    Floor.ImpactNormal.Z>.65f && Floor.ImpactPoint.Z+70>Contact.Z+.5f && Floor.ImpactPoint.Z+70<=Contact.Z+45.5f)
                {
                    Movement->SafeMoveUpdatedComponent(FVector(0,0,Floor.ImpactPoint.Z+70-Raised.Z),Rotation,true,Down);
                    Stepped=!Down.bStartPenetrating && FMath::Abs(GetActorLocation().Z-(Floor.ImpactPoint.Z+70))<1.f;
                }
            }
            // Roll back only to the known clear contact point when a step has no support.
            if (!Stepped) SetActorLocation(Contact);
        }
        if (!Stepped) Movement->SlideAlongSurface(Delta,1-Hit.Time,Hit.Normal,Hit,true);
    }
    FVector Position=GetActorLocation();
    FVector Target=Position;
    Target.X=FMath::Clamp(Target.X,-G->MapHalfExtent,G->MapHalfExtent);
    Target.Y=FMath::Clamp(Target.Y,-G->MapHalfExtent,G->MapHalfExtent);
    Movement->SafeMoveUpdatedComponent(Target-Position,Rotation,true,Hit);
    Position=GetActorLocation();
    FHitResult Floor;
    if (G->bImportedCity)
    {
        if (GetWorld()->LineTraceSingleByChannel(Floor,Position+FVector(0,0,20),Position-FVector(0,0,1000),ECC_WorldStatic,Query) && Floor.ImpactNormal.Z>.65f)
            Movement->SafeMoveUpdatedComponent(FVector(0,0,Floor.ImpactPoint.Z+70-Position.Z),Rotation,true,Hit);
    }
    else Movement->SafeMoveUpdatedComponent(FVector(0,0,70-Position.Z),Rotation,true,Hit);
}


bool AAbyssDiver::IsAnimating() const
{
    return DiverMesh && Cast<UAbyssDiverAnimInstance>(DiverMesh->GetAnimInstance()) && CurrentClip;
}
