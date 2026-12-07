#include "Characters/AbyssDiver.h"
#include "Characters/AbyssBlendAnimInstance.h"
// [AI: ChatGPT] 시작 - 탐사 보조 드론 기능 구현
#include "Drone/AbyssDroneComponent.h"
// [AI] 끝
#include "Game/AbyssExperienceComponent.h"
#include "Status/AbyssConditionsComponent.h"
#include "Player/AbyssController.h"
#include "Game/AbyssGameLookup.h"
#include "Camera/CameraComponent.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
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

#include "Common/AbyssShared.h"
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
    CameraBoom->SetWorldRotation(FRotator(ViewPitch,ViewYaw,0));
    CameraBoom->TargetArmLength = 1800;
    CameraBoom->TargetOffset=FVector(0,0,55);
    CameraBoom->bUsePawnControlRotation = false;
    CameraBoom->bInheritPitch = false;
    CameraBoom->bInheritYaw = false;
    CameraBoom->bInheritRoll = false;
    CameraBoom->bDoCollisionTest = true;
    CameraBoom->ProbeChannel = ECC_Camera;
    CameraBoom->ProbeSize = 24.f;
    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("TopDownCamera"));
    Camera->SetupAttachment(CameraBoom,USpringArmComponent::SocketName);
    Camera->bUsePawnControlRotation = false;
    Camera->FieldOfView = 72;
    Flashlight = CreateDefaultSubobject<USpotLightComponent>(TEXT("MouseFlashlight"));
    Flashlight->SetupAttachment(HandLamp,HandLamp->DoesSocketExist(TEXT("Beam")) ? TEXT("Beam") : TEXT("SOCKET_Beam"));
    if (!HandLamp->DoesSocketExist(Flashlight->GetAttachSocketName()))
        Flashlight->SetRelativeLocation(FVector(22,0,0));
    Flashlight->SetIntensity(60000);
    Flashlight->SetAttenuationRadius(6000);
    Flashlight->SetInnerConeAngle(38);
    Flashlight->SetOuterConeAngle(65);
    Flashlight->SetLightColor(FLinearColor(0.65, 0.88, 1));
    Flashlight->SetCastShadows(true);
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
    StandingClip=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/IntegratedCity/Player/Actions/DV_StandIdle"));
    GroundPickupClip=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/IntegratedCity/Player/Actions/DV_GroundPickup"));
    SwimClip=LoadObject<UAnimSequence>(nullptr,*(ClipPath+TEXT("Swim")));
    SprintClip=LoadObject<UAnimSequence>(nullptr,*(ClipPath+TEXT("SwimFast")));
    for (const TCHAR* Name : {TEXT("Pickup"),TEXT("Install"),TEXT("Hit"),TEXT("Death"),TEXT("Hide_Enter"),TEXT("Hide_Idle"),TEXT("Hide_Exit"),TEXT("Repair_Start"),TEXT("Repair_LoopA"),TEXT("Repair_LoopB"),TEXT("Repair_LoopC"),TEXT("Repair_End"),TEXT("TurnL"),TEXT("TurnR"),TEXT("SwimTurnL"),TEXT("SwimTurnR"),TEXT("SwimFastTurnL"),TEXT("SwimFastTurnR")})
        ActionClips.Add(FName(Name),LoadObject<UAnimSequence>(nullptr,*(ClipPath+Name)));
    CurrentClip=IdleClip;
    if (CurrentClip) if (auto* Blend=UAbyssBlendAnimInstance::Ensure(DiverMesh)) Blend->Play(CurrentClip,true,0);
    // [AI: ChatGPT] 시작 - 계산 완료된 줍기 포즈의 발끝 접지
    DiverMesh->RegisterOnBoneTransformsFinalizedDelegate(FOnBoneTransformsFinalizedMultiCast::FDelegate::CreateUObject(this,&AAbyssDiver::KeepPickupAboveFloor));
    // [AI] 끝
    UE_LOG(LogTemp,Display,TEXT("DIVE_KIT diver=%s hand=%d lamp=%s beam=%s idle=%s swim=%s fast=%s"),
        *GetNameSafe(DiverMesh->GetSkeletalMeshAsset()),DiverMesh->GetBoneIndex(TEXT("hand_r")),
        *GetNameSafe(HandLamp->GetStaticMesh()),*Flashlight->GetAttachSocketName().ToString(),
        *GetNameSafe(IdleClip),*GetNameSafe(SwimClip),*GetNameSafe(SprintClip));
}

// [AI: ChatGPT] 시작 - 골반 대신 실제 발끝을 기준으로 줍기 바닥 침투 방지
void AAbyssDiver::KeepPickupAboveFloor()
{
    const auto* Blend=Cast<UAbyssBlendAnimInstance>(DiverMesh->GetAnimInstance());
    const bool bPickup=CurrentClip==GroundPickupClip || (Blend&&Blend->From==GroundPickupClip&&Blend->Alpha<1);
    auto* G=Abyss::Game(this);
    if(!bPickup||!G||G->bMenu||G->bEnded||G->bHidden||G->EscapePhase>0||G->RepairSite!=INDEX_NONE)return;
    FHitResult Floor;FCollisionQueryParams Query;Query.AddIgnoredActor(this);
    const FVector At=GetActorLocation();
    if(!GetWorld()->LineTraceSingleByChannel(Floor,At+FVector(0,0,20),At-FVector(0,0,130),ECC_Pawn,Query)||Floor.ImpactNormal.Z<.65f)return;
    double Lowest=MAX_dbl;
    for(const FName Bone:{FName(TEXT("foot_l")),FName(TEXT("foot_r")),FName(TEXT("ball_l")),FName(TEXT("ball_r"))})
        if(DiverMesh->GetBoneIndex(Bone)!=INDEX_NONE)Lowest=FMath::Min(Lowest,DiverMesh->GetBoneLocation(Bone).Z);
    if(Lowest==MAX_dbl)return;
    // Standing toes sit about 7cm above the sole. Keep that clearance through the crouch and blend out.
    const double PoseBottom=Lowest-DiverMesh->GetComponentLocation().Z;
    const double OriginZ=FMath::Max(Floor.ImpactPoint.Z+1.,Floor.ImpactPoint.Z+7.-PoseBottom);
    FVector Relative=DiverMesh->GetRelativeLocation();Relative.Z=OriginZ-At.Z;
    DiverMesh->SetRelativeLocation(Relative);
}
// [AI] 끝
void AAbyssDiver::PlayAction(FName Action)
{
    UAnimSequence* ActionClip=ActionClips.FindRef(Action);
    if (UAnimSequence* Clip=ActionClip)
    {
        ActionRemaining=Clip->GetPlayLength();
        CurrentClip=Clip;
        if (auto* Blend=UAbyssBlendAnimInstance::Ensure(DiverMesh)) Blend->Play(Clip,false,.15f);
    }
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
            BubbleOrigins[K]=GetActorLocation()+GetActorForwardVector()*28+FVector(FMath::FRandRange(-16.f,16.f),FMath::FRandRange(-16.f,16.f),35+I*6);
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

// [AI: ChatGPT] 시작 - 플레이 편의·튜토리얼·일시정지 UI 구현
void AAbyssDiver::Orbit(float DeltaX, float DeltaY)
{
    if(auto* G=Abyss::Game(this))
    {
        DeltaX*=G->Experience->MouseSensitivity;
        DeltaY*=G->Experience->MouseSensitivity*(G->Experience->bInvertY ? -1.f : 1.f);
        if(!FMath::IsNearlyZero(DeltaX)||!FMath::IsNearlyZero(DeltaY))G->Experience->Mark(UAbyssExperienceComponent::Look);
    }
    ViewYaw=FRotator::NormalizeAxis(ViewYaw+DeltaX*.65f);
    if (bFirstPersonShown) EyePitch=FMath::Clamp(EyePitch+DeltaY*.65f,-80.f,80.f);
    else if (bAngledView) ViewPitch=FMath::Clamp(ViewPitch+DeltaY*.65f,-85.f,-10.f);
    CameraBoom->SetWorldRotation(FRotator(bFirstPersonShown ? EyePitch : bAngledView ? ViewPitch : -90.f,ViewYaw,0));
}
// [AI] 끝
// [AI: ChatGPT] 시작 - 플레이 편의·튜토리얼·일시정지 UI 구현
void AAbyssDiver::ToggleView()
{
    if(bFirstPerson){ToggleFirstPerson();return;}   // 1인칭에서 V는 3인칭으로 돌아간다
    if(auto* G=Abyss::Game(this))G->Experience->Mark(UAbyssExperienceComponent::Look);
    bAngledView=!bAngledView;
    Orbit(0);
    CameraBoom->TargetArmLength=bAngledView ? 1800 : 2000;
}
// [AI] 끝
void AAbyssDiver::ToggleFirstPerson()
{
    if(auto* G=Abyss::Game(this))G->Experience->Mark(UAbyssExperienceComponent::Look);
    bFirstPerson=!bFirstPerson;
    EyePitch=0.f;
    ShowFirstPerson(bFirstPerson && ActionViewHold<=0.f);
}
void AAbyssDiver::ShowFirstPerson(bool bOn)
{
    bFirstPersonShown=bOn;
    // 팔 길이 0이면 Tick의 근접 판정이 잠수부 몸과 손전등 모델을 숨긴다.
    CameraBoom->TargetArmLength=bOn ? 0 : bAngledView ? 1800 : 2000;
    CameraBoom->TargetOffset=FVector(0,0,bOn ? 70 : 55);
    Camera->FieldOfView=bOn ? 85 : 72;
    // 숨긴 몸이 손에서 나가는 손전등 빛을 가리지 않게 한다.
    DiverMesh->SetCastShadow(!bOn);
    HandLamp->SetCastShadow(!bOn);
    if(!bOn)Flashlight->SetRelativeRotation(FRotator::ZeroRotator);
    Orbit(0);
}
// [AI: ChatGPT] 시작 - 플레이 편의·튜토리얼·일시정지 UI 구현
void AAbyssDiver::Tick(float Dt)
{
    Super::Tick(Dt);
    AAbyssController* PC = Cast<AAbyssController>(GetController());
    AAbyssGameMode* G = Abyss::Game(this);
    if(G)
    {
        Camera->PostProcessSettings.bOverride_AutoExposureBias=G->Experience->bDarkLighting;
        Camera->PostProcessSettings.AutoExposureBias=-1.f;
        // 1인칭에서 몸을 쓰는 동작(피격 제외)이 나오면 3인칭으로 보여 주고, 끝나고 잠시 뒤 돌아온다.
        const bool bBodyAction=(ActionRemaining>0.f && CurrentClip!=ActionClips.FindRef(TEXT("Hit"))) || G->bHidden ||
            G->RepairSite!=INDEX_NONE || G->SalvageSite!=INDEX_NONE || G->bEnded;
        ActionViewHold=bBodyAction ? .35f : FMath::Max(0.f,ActionViewHold-Dt);
        const bool bWantFirstPerson=bFirstPerson && ActionViewHold<=0.f;
        if(bWantFirstPerson!=bFirstPersonShown)ShowFirstPerson(bWantFirstPerson);
        // At a wall the retracted camera must not be filled by the diver's back.
        const bool Close=FVector::DistSquared(Camera->GetComponentLocation(),GetActorLocation()+CameraBoom->TargetOffset)<FMath::Square(300.f);
        DiverMesh->SetOwnerNoSee(Close);
        HandLamp->SetOwnerNoSee(Close);
    }
    if (!PC || !G) return;
// [AI: ChatGPT] 시작 - 시작 로딩·잠수함 중간 저장 구현
    if(!G->bStartupUIReady && !G->bSmokeTest){bSprinting=false;return;}
// [AI] 끝
    if (G->EscapePhase>0) { bSprinting=false; UpdateBubbles(Dt,false); return; }
// [AI: ChatGPT] 시작 - 탐사 보조 드론 기능 구현
    DiverMesh->bPauseAnims=(G->bMenu || G->bInventory || G->DroneSupport->bChoiceOpen) && !G->bEnded;
// [AI] 끝
    const bool bFocused=FApp::IsUnattended() || (FApp::HasFocus() && GEngine && GEngine->GameViewport &&
        GEngine->GameViewport->Viewport && GEngine->GameViewport->Viewport->HasFocus());
// [AI: ChatGPT] 시작 - 탐사 보조 드론 기능 구현
    const bool bPlaying = !G->bMenu && !G->bAdminOpen && !G->bInventory && !G->bEnded && !G->DroneSupport->bChoiceOpen && !G->DroneSupport->bAiming && bFocused;
// [AI] 끝
    if (!bPlaying)
    {
        FocusSettling=.15f;
        if (bHadGameplayFocus && PC->PlayerInput) PC->PlayerInput->FlushPressedKeys();
    }
    else FocusSettling=FMath::Max(0.f,FocusSettling-Dt);
    DiverMesh->bPauseAnims=(!bPlaying||FocusSettling>0.f)&&!G->bEnded;
    if (bPlaying && FocusSettling<=0.f && bHadGameplayFocus && Dt<.1f && PC->PlayerInput)
    {
        const float MouseX = PC->PlayerInput->GetRawKeyValue(EKeys::MouseX);
        const float MouseY = PC->PlayerInput->GetRawKeyValue(EKeys::MouseY);
        if (FMath::Abs(MouseX)<300.f && FMath::Abs(MouseY)<300.f &&
            (!FMath::IsNearlyZero(MouseX) || !FMath::IsNearlyZero(MouseY)))
            Orbit(MouseX * .5f, MouseY * .5f);
    }
    bHadGameplayFocus=bPlaying;
    if(!G->bMenu&&!G->bAdminOpen)UpdateBubbles(Dt,!G->bEnded && G->Oxygen>0);
    if (!bPlaying || FocusSettling>0.f) { bSprinting=false; return; }

    auto Held = [PC](FKey Primary, FKey Alternate)
    {
        return PC->IsInputKeyDown(Primary) || PC->IsInputKeyDown(Alternate) ? 1.f : 0.f;
    };
    FVector Move(Held(EKeys::W, EKeys::Up) - Held(EKeys::S, EKeys::Down),
                 Held(EKeys::D, EKeys::Right) - Held(EKeys::A, EKeys::Left), 0);
    Move = FRotator(0, ViewYaw, 0).RotateVector(Move);
    Move *= G->Conditions->InputDirection();
    const bool bDemo=Move.IsNearlyZero() && !DemoMove.IsNearlyZero();
    if (bDemo) Move=DemoMove.GetSafeNormal2D();
    bSprinting = (PC->IsInputKeyDown(EKeys::LeftShift) || (bDemo && bDemoSprint)) && !Move.IsNearlyZero();
    UAnimSequence* Clip=bSprinting ? SprintClip.Get() : Move.IsNearlyZero() ? IdleClip.Get() : SwimClip.Get();
    FHitResult StandingFloor;
    FCollisionQueryParams StandingQuery;StandingQuery.AddIgnoredActor(this);
    const bool bGrounded=GetWorld()->LineTraceSingleByChannel(StandingFloor,GetActorLocation()+FVector(0,0,20),GetActorLocation()-FVector(0,0,130),ECC_WorldStatic,StandingQuery) && StandingFloor.ImpactNormal.Z>.65f;
    const bool bStanding=bGrounded && !G->bHidden && G->RepairSite==INDEX_NONE && ActionRemaining>0 && CurrentClip==GroundPickupClip;
    if (bStanding && StandingClip) Clip=StandingClip;
    const float DesiredYaw=Move.IsNearlyZero()?ViewYaw:float(Move.Rotation().Yaw);
    const float TurnYaw=FMath::FindDeltaAngleDegrees(float(GetActorRotation().Yaw),DesiredYaw);
    const bool bTurnInPlace=Move.IsNearlyZero()&&!bGrounded&&FMath::Abs(TurnYaw)>12.f;
    if(!Move.IsNearlyZero()||bTurnInPlace)
        SetActorRotation(FMath::RInterpTo(GetActorRotation(),FRotator(0,DesiredYaw,0),Dt,6.f));
    if((!Move.IsNearlyZero()||bTurnInPlace)&&FMath::Abs(TurnYaw)>12.f)
    {
        const FString Key=(bTurnInPlace?FString(TEXT("Turn")):bSprinting?FString(TEXT("SwimFastTurn")):FString(TEXT("SwimTurn")))+(TurnYaw<0?TEXT("L"):TEXT("R"));
        if(UAnimSequence* Turn=ActionClips.FindRef(FName(*Key)))Clip=Turn;
    }
    const float MeshZ=bStanding ? StandingFloor.ImpactPoint.Z-GetActorLocation().Z+1.f : -60.f;
    // [AI: ChatGPT] 시작 - 접지 보정을 기본 높이 보간이 프레임마다 취소하지 않게 유지
    const auto* GroundBlend=Cast<UAbyssBlendAnimInstance>(DiverMesh->GetAnimInstance());
    const bool bPickupContact=CurrentClip==GroundPickupClip || (GroundBlend&&GroundBlend->From==GroundPickupClip&&GroundBlend->Alpha<1);
    if(!bPickupContact)DiverMesh->SetRelativeLocation(FVector(0,0,FMath::FInterpTo(DiverMesh->GetRelativeLocation().Z,MeshZ,Dt,8.f)));
    // [AI] 끝
    if (G->bHidden) Clip=ActionClips.FindRef(TEXT("Hide_Idle"));
    if (G->RepairSite!=INDEX_NONE)
    {
        const TCHAR* Loops[]={TEXT("Repair_LoopA"),TEXT("Repair_LoopB"),TEXT("Repair_LoopC")};
        Clip=ActionClips.FindRef(FName(Loops[FMath::Clamp(G->NextRepairStage(),0,2)]));
    }
    ActionRemaining=FMath::Max(0.f,ActionRemaining-Dt);
    // A collected item is already awarded; moving must immediately resume the swimming kick.
    if(!Move.IsNearlyZero() && CurrentClip==ActionClips.FindRef(TEXT("Pickup")))ActionRemaining=0;
    // 서기↔수영은 자세 차이가 커서 길게, 나머지는 짧게 섞는다(이전에는 즉시 바뀌어 자세가 튀었다).
    auto* Blend=UAbyssBlendAnimInstance::Ensure(DiverMesh);
    if(Blend)Blend->PlayRate=ActionRemaining>0 ? 1.f : bSprinting ? 1.15f : Move.IsNearlyZero() ? 1.f : 1.35f;
    if (ActionRemaining<=0.f && Clip && Blend && Blend->Current()!=Clip)
    {
        const bool bPosture=(Clip==StandingClip)!=(CurrentClip==StandingClip);
        const float PreviousTime=Blend->ToTime;
        const float PreviousLength=CurrentClip?CurrentClip->GetPlayLength():0;
        const bool SameKick=CurrentClip&&CurrentClip!=IdleClip&&Clip!=IdleClip&&
            CurrentClip->GetName().Contains(TEXT("_DV_Swim"))&&Clip->GetName().Contains(TEXT("_DV_Swim"))&&
            CurrentClip->GetName().Contains(TEXT("Fast"))==Clip->GetName().Contains(TEXT("Fast"));
        CurrentClip=Clip;
        Blend->Play(Clip,!bTurnInPlace,bPosture ? .45f : .25f);
        if(SameKick&&PreviousLength>0)Blend->ToTime=FMath::Fmod(PreviousTime/PreviousLength,1.f)*Clip->GetPlayLength();
    }
    HandLamp->SetWorldRotation(GetActorRotation()+FRotator(-9,0,0));
    if (!Move.IsNearlyZero())
    {
        G->bHidden = false;
        // [AI: ChatGPT] 시작 - 촬영 경유점에서 초과 이동·왕복 방지
        const float Step=G->SwimSpeed(bSprinting)*Dt;
        MoveDiver(Move.GetSafeNormal()*(bDemo ? FMath::Min(Step,DemoMove.Size2D()) : Step));
        // [AI] 끝
    }
    Flashlight->SetVisibility(G->bLight && !G->bHidden);
    if (bFirstPersonShown) Flashlight->SetWorldRotation(CameraBoom->GetComponentRotation());
    // [AI: ChatGPT] 시작 - 이동으로 바닥 높이가 달라져도 현재 포즈의 발 접지 유지
    KeepPickupAboveFloor();
    // [AI] 끝
    // Light the camera-facing side of the suit against the dark harbor hull.
    DiveGlow->SetWorldLocation(GetActorLocation()-CameraBoom->GetForwardVector()*115.f+FVector(0,0,35));
    DiveGlow->SetIntensity(G->bLight && !G->bHidden ? (G->Experience->bDarkLighting ? 75.f : 180.f) : 12.f);
}
// [AI] 끝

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
    const auto* Blend=Cast<UAbyssBlendAnimInstance>(DiverMesh ? DiverMesh->GetAnimInstance() : nullptr);
    return Blend && Blend->Current();
}
