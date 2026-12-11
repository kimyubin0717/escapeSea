#include "Game/AbyssGameMode.h"
#include "Game/AbyssExperienceComponent.h"
#include "Characters/AbyssDiver.h"
#include "Characters/AbyssBlendAnimInstance.h"
#include "Save/AbyssSaveService.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SplineMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/SkinnedAssetCommon.h"
#include "Animation/AnimSequence.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "EngineUtils.h"

// ST-062 맵에 '열린 상태'로 저장된 잠수함 격납 문·해치 덮개·사물함 문·전원 레버가 선체 밖 정비소 공중에 떠 보였다.
// 게임 시작 때부터 선체의 실제 장착 소켓에 닫아 붙인다(출항 때도 같은 처리).
void AAbyssGameMode::SealSubmarineFittings()
{
    TArray<AActor*> Hulls,Cabin,Attachments;
    UGameplayStatics::GetAllActorsWithTag(this,TEXT("AbyssMk2Hull"),Hulls);
    UGameplayStatics::GetAllActorsWithTag(this,TEXT("AbyssMk2Cabin"),Cabin);
    UGameplayStatics::GetAllActorsWithTag(this,TEXT("AbyssMk2Attachment"),Attachments);
    if(Hulls.IsEmpty())return;
    int32 Sealed=0;
    for(AActor* A:Attachments)
    {
        auto* Part=A->FindComponentByClass<UStaticMeshComponent>();if(!Part||!Part->GetStaticMesh())continue;
        const FName Name=Part->GetStaticMesh()->GetFName();FName Socket;AActor* Parent=nullptr;
        if(Name==TEXT("SM_Sub_BayDoor")){Socket=TEXT("BayDoorHinge");Parent=Hulls[0];}
        else if(Name==TEXT("SM_Sub_HatchLid")){Socket=TEXT("HatchHinge");Parent=Hulls[0];}
        else if(Name==TEXT("SM_Sub2_LockerDoor")&&!Cabin.IsEmpty()){Socket=TEXT("LockerDoorHinge");Parent=Cabin[0];}
        else if(Name==TEXT("SM_Sub2_PowerLever")&&!Cabin.IsEmpty()){Socket=TEXT("PowerLeverPivot");Parent=Cabin[0];}
        if(Parent)if(auto* Mount=Cast<UStaticMeshComponent>(Parent->GetRootComponent());Mount&&Mount->DoesSocketExist(Socket))
        {
            // FBX mount sockets contain a 100x marker scale; the already-sized part must keep its world scale.
            Part->SetMobility(EComponentMobility::Movable);
            FTransform Closed=Mount->GetSocketTransform(Socket);Closed.SetScale3D(A->GetActorScale3D());Closed.SetRotation(Mount->GetComponentQuat());
            A->AttachToComponent(Mount,FAttachmentTransformRules::KeepWorldTransform,Socket);A->SetActorTransform(Closed);++Sealed;
        }
    }
    UE_LOG(LogTemp,Display,TEXT("SUB_FITTINGS_SEALED %d/%d"),Sealed,Attachments.Num());
}
bool AAbyssGameMode::BeginEscapeEncounter()
{
    // [AI: ChatGPT] 시작 - 종료 후 늦은 탈출 호출 차단
    if(bEnded)return false;
    // [AI] 끝
    if (EscapePhase>0) return true;
    TArray<AActor*> Hulls;UGameplayStatics::GetAllActorsWithTag(this,TEXT("AbyssMk2Hull"),Hulls);
    for(AActor* A:Hulls)EscapeVessels.Add(A);
    if (EscapeVessels.IsEmpty()) return false;
    FAbyssSaveService::SaveRun(this);
    TArray<AActor*> Cabin;UGameplayStatics::GetAllActorsWithTag(this,TEXT("AbyssMk2Cabin"),Cabin);
    for (AActor* A:Cabin) EscapeVessels.AddUnique(A);
    TArray<AActor*> Attachments;UGameplayStatics::GetAllActorsWithTag(this,TEXT("AbyssMk2Attachment"),Attachments);
    for(AActor* A:Attachments)EscapeVessels.AddUnique(A);
    EscapeVesselOrigins.Empty();EscapeVesselSockets.Empty();
    for (AActor* A:EscapeVessels)
    {
        EscapeVesselOrigins.Add(A->GetActorTransform());EscapeVesselSockets.Add(A->GetAttachParentSocketName());
        if(auto* C=A->FindComponentByClass<UStaticMeshComponent>())C->SetMobility(EComponentMobility::Movable);
    }
    // The saved berth pose leaves doors open. Seal the ship at its actual mount sockets before departure.
    SealSubmarineFittings();
    EscapeVesselDepartureOrigins.Empty();for(AActor* A:EscapeVessels)EscapeVesselDepartureOrigins.Add(A->GetActorTransform());
    EscapeOrigin=EscapeVessels[0]->GetActorLocation();EscapeGripAnchor=EscapeOrigin+FVector(0,-4200,2000);
    {
        FCollisionQueryParams ViewQuery;
        for(AActor* A:EscapeVessels)ViewQuery.AddIgnoredActor(A);
        ViewQuery.AddIgnoredActor(UGameplayStatics::GetPlayerPawn(this,0));
        const FVector Ends[]={EscapeOrigin+FVector(0,0,350),EscapeGripAnchor+FVector(0,0,350)};
        const TArray<FVector> Candidates={FVector(900,-1200,250),FVector(-900,-1200,250),FVector(900,1200,250),FVector(-900,1200,250),FVector(1550,-1900,1000),FVector(-1900,-1550,1000),FVector(-1900,1550,1000),FVector(1550,1900,1000),FVector(0,-2200,2200)};
        const auto Clear=[&](const FVector& Center,const FVector& C)
        {
            const FVector At=Center+C;
            return !GetWorld()->OverlapBlockingTestByChannel(At,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(20),ViewQuery)&&
                !GetWorld()->LineTraceTestByChannel(At,Center,ECC_Visibility,ViewQuery);
        };
        // An empty spot above the roof can still leave beams between the camera and the boat.
        const FVector* Pick=Candidates.FindByPredicate([&](const FVector& C){return Clear(Ends[0],C)&&Clear(Ends[1],C);});
        if(!Pick)Pick=Candidates.FindByPredicate([&](const FVector& C){return Clear(Ends[1],C);});
        if(Pick)EscapeOutsideOffset=*Pick;
    }
    TArray<AActor*> Doors;UGameplayStatics::GetAllActorsWithTag(this,TEXT("EscapeSeaBayDoor"),Doors);
    for(AActor* A:Doors)EscapeDoors.Add(A);
    TArray<AActor*> Gates;UGameplayStatics::GetAllActorsWithTag(this,TEXT("EscapeSeaBayGate"),Gates);
    for(AActor* A:Gates)EscapeDoors.AddUnique(A);
    for(AActor* A:EscapeDoors)EscapeDoorOrigins.Add(A->GetActorTransform());
    EscapeCamera=GetWorld()->SpawnActor<ACameraActor>();EscapeCamera->GetCameraComponent()->SetFieldOfView(58);
    auto& Grade=EscapeCamera->GetCameraComponent()->PostProcessSettings;
    Grade.bOverride_AutoExposureBias=true;Grade.AutoExposureBias=.25f;
    Grade.bOverride_VignetteIntensity=true;Grade.VignetteIntensity=.28f;
    Grade.bOverride_MotionBlurAmount=true;Grade.MotionBlurAmount=Experience->Shake*.12f;
    EscapeProps=GetWorld()->SpawnActor<AActor>();
    auto* Root=NewObject<USceneComponent>(EscapeProps);EscapeProps->SetRootComponent(Root);Root->RegisterComponent();
    for(int32 I=0;I<2;++I)
    {
        auto* C=NewObject<USkeletalMeshComponent>(EscapeProps);C->SetupAttachment(Root);
        C->SetSkeletalMesh(LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/IntegratedCity/RepairBay/SK_KrakenGrip")));
        if(C->GetSkeletalMeshAsset())C->SkinCacheUsage.Init(ESkinCacheUsage::Disabled,C->GetSkeletalMeshAsset()->GetLODNum());
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(true);C->RegisterComponent();C->SetVisibility(false);EscapeGrips.Add(C);
        auto* Link=NewObject<USplineMeshComponent>(EscapeProps);Link->SetupAttachment(Root);
        Link->SetMobility(EComponentMobility::Movable);Link->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));
        Link->SetForwardAxis(ESplineMeshAxis::Z,false);Link->SetMaterial(0,C->GetMaterial(0));
        Link->SetCollisionEnabled(ECollisionEnabled::NoCollision);Link->SetCastShadow(true);Link->RegisterComponent();Link->SetVisibility(false);EscapeGripRoots.Add(Link);
    }
    if(RoamingKraken)
        if(auto* Source=RoamingKraken->FindComponentByClass<USkeletalMeshComponent>())
        {
            EscapeKraken=NewObject<USkeletalMeshComponent>(EscapeProps);EscapeKraken->SetupAttachment(Root);EscapeKraken->SetSkeletalMesh(Source->GetSkeletalMeshAsset());
            if(EscapeKraken->GetSkeletalMeshAsset())EscapeKraken->SkinCacheUsage.Init(ESkinCacheUsage::Disabled,EscapeKraken->GetSkeletalMeshAsset()->GetLODNum());
            for(int32 I=0;I<Source->GetNumMaterials();++I)EscapeKraken->SetMaterial(I,Source->GetMaterial(I));
            EscapeKraken->SetCollisionEnabled(ECollisionEnabled::NoCollision);EscapeKraken->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;EscapeKraken->RegisterComponent();EscapeKraken->SetVisibility(false);EscapeKraken->SetWorldScale3D(FVector(900.f/FMath::Max(1.f,Source->GetSkeletalMeshAsset()->GetBounds().BoxExtent.GetMax())));
            EscapeGrabClip=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/IntegratedCity/Monsters/Kraken/SK_Kraken_Anim_Armature_KR_Grab"));
            if(const auto* Anim=CreatureAnimations.Find(RoamingKraken))
                if(auto* Blend=UAbyssBlendAnimInstance::Ensure(EscapeKraken))Blend->Play(Anim->Movement,true,0);
        }
    if(RoamingKraken&&!RoamingKraken->IsHidden())
    {EscapeProps->Tags.Add(TEXT("RestoreRoamingKraken"));RoamingKraken->SetActorHiddenInGame(true);}
    // Blood cloud for the crush ending: dark, opaque puffs read in murky water where an additive glow would not.
    EscapeBlood=NewObject<UInstancedStaticMeshComponent>(EscapeProps);EscapeBlood->SetupAttachment(Root);
    EscapeBlood->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere")));
    if(UMaterialInterface* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
    {auto* Blood=UMaterialInstanceDynamic::Create(Base,EscapeProps);Blood->SetVectorParameterValue(TEXT("Color"),FLinearColor(.32f,.01f,.012f));EscapeBlood->SetMaterial(0,Blood);}
    EscapeBlood->SetCollisionEnabled(ECollisionEnabled::NoCollision);EscapeBlood->SetCastShadow(false);EscapeBlood->SetMobility(EComponentMobility::Movable);EscapeBlood->RegisterComponent();
    for(int32 I=0;I<96;++I)EscapeBlood->AddInstance(FTransform(FQuat::Identity,FVector::ZeroVector,FVector(.001f)),true);
    EscapeBlood->SetVisibility(false);
    EscapeWheel=NewObject<UStaticMeshComponent>(EscapeProps);EscapeWheel->SetupAttachment(Root);
    EscapeWheel->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Game/IntegratedCity/RepairBay/SM_RepairBay_SteeringWheel")));
    EscapeWheel->SetCollisionEnabled(ECollisionEnabled::NoCollision);EscapeWheel->RegisterComponent();EscapeWheel->SetVisibility(false);
    for(int32 I=0;I<2;++I)
    {
        auto* C=NewObject<UPointLightComponent>(EscapeProps);C->SetupAttachment(Root);C->SetLightColor(FLinearColor(1,.025f,.01f));C->SetAttenuationRadius(900);C->SetIntensity(0);C->SetCastShadows(false);C->RegisterComponent();EscapeLights.Add(C);
    }
    for(int32 I=0;I<3;++I)
    {
        auto* Key=NewObject<USpotLightComponent>(EscapeProps);Key->SetupAttachment(Root);
        Key->SetLightColor(I==2?FLinearColor(1.f,.38f,.22f):I?FLinearColor(.18f,.48f,1.f):FLinearColor(.62f,.86f,1.f));
        Key->SetIntensity(I==2?1400000.f:I?180000.f:210000.f);Key->SetAttenuationRadius(6500);Key->SetOuterConeAngle(65);Key->SetInnerConeAngle(35);
        Key->SetSourceRadius(160);Key->SetCastShadows(false);Key->RegisterComponent();
        Key->ComponentTags.Add(I==2?TEXT("EscapeKrakenKey"):I?TEXT("EscapeRim"):TEXT("EscapeKey"));
    }
    if(auto* P=Cast<AAbyssDiver>(UGameplayStatics::GetPlayerPawn(this,0)))
    {P->SetActorHiddenInGame(true);P->SetActorEnableCollision(false);P->Flashlight->SetVisibility(false);}
    if(auto* PC=UGameplayStatics::GetPlayerController(this,0))PC->SetViewTarget(EscapeCamera);
    bInventory=false;bHidden=false;SalvageSite=INDEX_NONE;RepairSite=INDEX_NONE;
    EscapePhase=4;EscapeClock=0;EscapeInputClock=1;EscapeLastSide=0;EscapeProgress=0;EscapeTimeLeft=18;EscapeAlarmClock=0;
    TickEscapeEncounter(0);return true;
}

void AAbyssGameMode::StartSubmarineDeparture()
{
    // [AI: ChatGPT] 시작 - 사망 후 출항 입력 차단
    if(bEnded||bMenu||EscapePhase!=4)return;
    // [AI] 끝
    EscapePhase=1;EscapeClock=0;EscapeLastSide=0;PlayCue(TEXT("departure_engine"));
}

void AAbyssGameMode::SteerEscape(int32 Side)
{
    // [AI: ChatGPT] 시작 - 종료 후 늦은 탈출 호출 차단
    if(bEnded)return;
    // [AI] 끝
    if(!bMenu&&(EscapePhase==4||EscapePhase==1)&&(Side==-1||Side==1)){EscapeLastSide=Side;return;}
    if(bMenu || EscapePhase!=2 || (Side!=-1 && Side!=1) || EscapeInputClock<.075f)return;
    EscapeInputClock=0;
    if(Side==EscapeLastSide)EscapeProgress=FMath::Max(0.f,EscapeProgress-.02f);
    else {EscapeProgress=FMath::Min(1.f,EscapeProgress+.055f);PlayCue(TEXT("steering_turn"));}
    EscapeLastSide=Side;
    if(EscapeProgress>=1){EscapePhase=3;EscapeClock=0;PlayCue(TEXT("tentacle_release"));PlayCue(TEXT("departure_engine"));}
}
void AAbyssGameMode::SkipEscapeShot()
{
    // [AI: ChatGPT] 시작 - 사망 후 스킵 입력 차단
    if(bEnded||bMenu)return;
    // [AI] 끝
    if(EscapePhase==1)EscapeClock=EscapeDepartTime;
    if(EscapePhase==3)EscapeClock=EscapeReleaseTime;
    if(EscapePhase==5)EscapeClock=EscapeCrushTime;  // a failed steer is final; skipping only shortens the crush
}
// [AI: ChatGPT] 시작 - 플레이 편의·튜토리얼·일시정지 UI 구현
void AAbyssGameMode::TickEscapeEncounter(float Dt)
{
    // [AI: ChatGPT] 시작 - 종료 후 탈출 연출 지연 실행 방지
    if(bEnded)return;
    // [AI] 끝
    UpdateBuilding(); // 탈출 중에는 실내 투명 벽을 원래 재질로 되돌린다(상태가 바뀔 때만 재질을 바꿈).
    if(!EscapeCamera || EscapeVessels.IsEmpty())return;
    EscapeClock+=Dt;EscapeInputClock+=Dt;
    const auto Ease=[](float V){return FMath::SmoothStep(0.f,1.f,FMath::Clamp(V,0.f,1.f));};
    FVector Offset=EscapePhase==4?FVector::ZeroVector:FVector(0,-4200,2000);
    // Departure beats (user storyboard): the hull already faces the exit, so F sails straight out through the door,
    // then a slow diagonal climb (tension) while the kraken closes in from behind, whips its arms and wraps the hull.
    const float GrabStart=EscapeGrabStart,GrabStagger=.22f,GrabWind=.4f,GrabStrike=.4f,GrabHit=GrabStart+GrabWind+GrabStrike;
    const float ClimbStart=EscapeCabinCut,ClimbTime=5.5f;
    const float T1=EscapePhase==1?EscapeClock:0.f;
    const float Jolt=EscapePhase==1&&T1>=GrabHit?FMath::Exp(-(T1-GrabHit)*4.5f)*FMath::Sin((T1-GrabHit)*11.f)*Experience->Shake:0.f;
    const float Climb=EscapePhase==1?Ease((T1-ClimbStart)/ClimbTime):1.f;
    const float Crush=EscapePhase==5?Ease(EscapeClock/2.2f):0.f;
    if(EscapePhase==1)
    {
        // Low run through the door (tail clears the roof edge by 2.5 s), then climb forward and up together.
        Offset=FVector(0,-2800*Ease((T1-.2f)/2.3f)-1400*Climb,80*Ease(T1/.8f)+1920*Climb)+FVector(0,220,-110)*Jolt;
        for(int32 I=0;I<EscapeDoors.Num();++I)
        {
            FTransform T=EscapeDoorOrigins[I];
            if(EscapeDoors[I]->ActorHasTag(TEXT("EscapeSeaBayDoor")))
            {
                // 셔터는 지붕 위로 솟지 않고 윗변(지붕 밑면)을 고정한 채 말려 올라간다(ST-056 단차 수정).
                EscapeDoors[I]->SetActorTransform(T);const float Top=EscapeDoors[I]->GetComponentsBoundingBox().Max.Z;
                T.SetScale3D(T.GetScale3D()*FVector(1,1,FMath::Lerp(1.f,.02f,Ease(EscapeClock/.9f))));EscapeDoors[I]->SetActorTransform(T);
                T.AddToTranslation(FVector(0,0,Top-EscapeDoors[I]->GetComponentsBoundingBox().Max.Z));
            }
            else T.ConcatenateRotation(FQuat(FVector::RightVector,FMath::DegreesToRadians(-85.f*Ease(EscapeClock/.9f))));
            EscapeDoors[I]->SetActorTransform(T);
        }
        if(EscapeClock>=EscapeDepartTime)
        {EscapePhase=2;EscapeClock=0;EscapeAlarmClock=0;PlayCue(TEXT("hull_strain"));PlayCue(TEXT("emergency_voice"));}
    }
    else if(EscapePhase==2)
    {
        EscapeTimeLeft=FMath::Max(0.f,EscapeTimeLeft-Dt);EscapeProgress=FMath::Max(0.f,EscapeProgress-Dt*.012f);
        if(EscapeTimeLeft<=0){EscapePhase=5;EscapeClock=0;PlayCue(TEXT("hull_strain"));}
    }
    else if(EscapePhase==3)Offset+=FVector(0,-6500,4200)*Ease(EscapeClock/EscapeReleaseTime);
    else if(EscapePhase==5)Offset+=FVector(FMath::Sin(EscapeClock*41.f),FMath::Sin(EscapeClock*53.f),FMath::Sin(EscapeClock*47.f))*22.f*Crush;
    // Facing the exit from the moment of boarding; the swap happens behind the boarding cut.
    const FQuat Heading(FVector::UpVector,PI);
    FTransform Motion=EscapeVesselDepartureOrigins[0];
    Motion.SetLocation(EscapeOrigin+Offset);Motion.SetRotation(Heading*Motion.GetRotation());
    // Nose up while climbing and kick on the tentacle hit; all terms return to zero before phase 2.
    if(EscapePhase==1)Motion.ConcatenateRotation(FRotator(6.f*FMath::Sin(PI*Climb)-3.f*Jolt,0,4.f*Jolt).Quaternion());
    if(EscapePhase==2||EscapePhase==5)Motion.ConcatenateRotation(FQuat(FVector::ForwardVector,FMath::DegreesToRadians(FMath::Sin(EscapeClock*5.f)*1.2f*Experience->Shake+6.f*Crush*FMath::Sin(EscapeClock*29.f))));
    // The arms crumple the hull: pinched across the beam and height, stretched slightly along the keel.
    if(EscapePhase==5)Motion.SetScale3D(Motion.GetScale3D()*FVector(1.f+.08f*Crush,1.f-.34f*Crush,1.f-.42f*Crush));
    for(int32 I=0;I<EscapeVessels.Num();++I)
        EscapeVessels[I]->SetActorTransform(EscapeVesselDepartureOrigins[I].GetRelativeTransform(EscapeVesselDepartureOrigins[0])*Motion);
    const FTransform Vessel=EscapeVessels[0]->GetActorTransform();const FVector Center=Vessel.GetLocation()+FVector(0,0,350);
    const bool Emergency=EscapePhase==2||EscapePhase==5;
    const bool Cabin=EscapePhase==4||EscapePhase==2||(EscapePhase==1&&EscapeClock<EscapeCabinCut)||(EscapePhase==3&&EscapeClock<.24f);    FVector Cam,Look;
    if(Cabin)
    {
        Cam=Vessel.TransformPosition(FVector(138,36,184));Look=Vessel.TransformPosition(FVector(300,0,180));
        EscapeWheel->SetWorldLocation(Vessel.TransformPosition(FVector(168,36,155)));
        EscapeWheelAngle=FMath::FInterpTo(EscapeWheelAngle,EscapeLastSide*35.f,Dt,12.f);
        EscapeWheel->SetWorldRotation(Vessel.GetRotation()*FQuat(FVector::ForwardVector,FMath::DegreesToRadians(EscapeWheelAngle))*FQuat(FVector::RightVector,HALF_PI));
        EscapeWheel->SetWorldScale3D(FVector(1.1f));
        if(Emergency)EscapeAlarmClock-=Dt;if(Emergency&&EscapeAlarmClock<=0){PlayCue(TEXT("emergency_alarm"));EscapeAlarmClock=2.4f;}
    }
    else if(EscapePhase==1)
    {
        // From the open lane ahead of the hull: it climbs toward us while the kraken rises out of the dark behind it.
        const float Push=Ease((EscapeClock-EscapeCabinCut)/(EscapeDepartTime-EscapeCabinCut));
        Cam=Center+FMath::Lerp(FVector(1700,-2500,600),FVector(1300,-1900,450),Push);
        Look=Center+FVector(-250,600,50);
        const float Impact=EscapeClock>=GrabHit?FMath::Exp(-(EscapeClock-GrabHit)*6.f)*Experience->Shake:0;
        Cam+=FVector(0,FMath::Sin(EscapeClock*73)*18,FMath::Sin(EscapeClock*91)*12)*Impact;
    }
    else if(EscapePhase==5)
    {
        // Close, shaking outside shot while the arms crush the hull.
        Cam=Center+FMath::Lerp(FVector(1900,-700,800),FVector(1300,-450,450),Crush)+FVector(0,FMath::Sin(EscapeClock*67)*26,FMath::Sin(EscapeClock*83)*18)*Crush*Experience->Shake;
        Look=Center;
    }
    else
    {
        Cam=EscapeGripAnchor+FVector(1800,1200,1000)+FVector(0,-1000,550)*Ease(EscapeClock/EscapeReleaseTime);Look=Center;
    }
    if(!Cabin)
    {
        FCollisionQueryParams Q;Q.AddIgnoredActor(UGameplayStatics::GetPlayerPawn(this,0));Q.AddIgnoredActor(EscapeProps);
        for(AActor* A:EscapeVessels)Q.AddIgnoredActor(A);
        FHitResult Hit;
        if(GetWorld()->SweepSingleByChannel(Hit,Look,Cam,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(20),Q))Cam=Hit.Location+Hit.Normal*25;
    }
    EscapeCamera->SetActorLocation(Cam);EscapeCamera->SetActorRotation((Look-Cam).Rotation());
    const float Fov=Cabin?80.f:EscapePhase==1?62.f:EscapePhase==5?55.f:62.f;
    EscapeCamera->GetCameraComponent()->SetFieldOfView(Fov);
    // Cover the authored camera cuts, then hand a black frame to the ascent epilogue.
    float Fade=0;
    if(EscapePhase==1)Fade=FMath::Max(1-Ease((FMath::Abs(EscapeClock-EscapeCabinCut)-.04f)/.16f),Ease((EscapeClock-(EscapeDepartTime-.25f))/.25f));
    if(EscapePhase==2)Fade=1-Ease(EscapeClock/.2f);
    if(EscapePhase==3)Fade=FMath::Max(EscapeClock<.24f?Ease(EscapeClock/.16f):1-Ease((EscapeClock-.24f)/.16f),Ease((EscapeClock-(EscapeReleaseTime-.4f))/.4f));
    if(EscapePhase==5)Fade=FMath::Max(1-Ease(EscapeClock/.2f),Ease((EscapeClock-(EscapeCrushTime-.45f))/.4f));
    if(auto* PC=UGameplayStatics::GetPlayerController(this,0))if(PC->PlayerCameraManager)PC->PlayerCameraManager->SetManualCameraFade(Fade,FLinearColor::Black,false);
    TInlineComponentArray<USpotLightComponent*> Keys(EscapeProps);
    for(auto* Key:Keys)
    {
        const bool Rim=Key->ComponentHasTag(TEXT("EscapeRim"));
        if(Key->ComponentHasTag(TEXT("EscapeKrakenKey"))&&EscapeKraken)
        {
            const FVector Target=EscapeKraken->Bounds.Origin,At=Target+FVector(900,1100,1000);
            // Like the opening, the beast is revealed by light out of the murk instead of popping in fully lit.
            Key->SetIntensity(1400000.f*(EscapePhase==1?Ease((T1-3.f)/1.5f):1.f));
            Key->SetWorldLocation(At);Key->SetWorldRotation((Target-At).Rotation());Key->SetVisibility(!Cabin&&EscapeKraken->IsVisible());continue;
        }
        const FVector At=Center+(Rim?FVector(-1100,-600,1800):FVector(900,1400,1100));
        Key->SetWorldLocation(At);Key->SetWorldRotation((Center+FVector(0,-600,-100)-At).Rotation());Key->SetVisibility(!Cabin);
    }
    EscapeWheel->SetVisibility(Cabin);
    for(int32 I=0;I<EscapeLights.Num();++I)
    {
        EscapeLights[I]->SetWorldLocation(Vessel.TransformPosition(FVector(I ? -110 : 80,I ? -90 : 90,220)));
        EscapeLights[I]->SetLightColor(Emergency?FLinearColor(1,.025f,.01f):FLinearColor(.35f,.8f,1.f));
        EscapeLights[I]->SetIntensity(Emergency?250.f+1000.f*FMath::Square(FMath::Sin(EscapeClock*PI*1.7f)):Cabin?650.f:0.f);
    }
    const FVector Hold=EscapePhase==1||EscapePhase==5?Vessel.GetLocation():EscapeGripAnchor;
    // Closes in from behind and below the climbing hull (outside the bay, west side), then lunges as the arms strike.
    const float Approach=EscapePhase==1?Ease((T1-3.f)/3.f):1.f;
    const float Retreat=EscapePhase==3?Ease(EscapeClock/1.8f):0.f;
    FVector Body=Hold+FMath::Lerp(FVector(-3000,900,-300),FVector(-700,700,100),Approach)+FVector(-1500,0,-500)*Retreat
        +FVector(0,0,45.f*FMath::Sin(EscapeClock*1.3f))*(1-Retreat);
    Body.Z=FMath::Max(Body.Z,EscapeOrigin.Z+500.f);  // the hull now leaves low (ST-051a); keep the beast off the seabed
    if(EscapeKraken)
    {
        if(const auto* Anim=CreatureAnimations.Find(RoamingKraken))if(auto* Blend=UAbyssBlendAnimInstance::Ensure(EscapeKraken))
        {
            const bool Attack=EscapePhase==1&&EscapeClock>=GrabStart;
            UAnimSequence* Clip=Emergency&&EscapeGrabClip?EscapeGrabClip.Get():Attack?Anim->Attack.Get():Anim->Movement.Get();
            if(Clip&&(Blend->Current()!=Clip||Blend->bToLoop==Attack))Blend->Play(Clip,!Attack,.25f);
        }
        EscapeKraken->SetVisibility(EscapePhase!=4&&(EscapePhase!=1||EscapeClock>EscapeCabinCut)&&(EscapePhase!=3||EscapeClock<2.2f));
        const FQuat Rotation=FRotator(8*Approach-20*Retreat,(Hold-Body).Rotation().Yaw-90.f,5*FMath::Sin(Approach*PI)).Quaternion();
        const FVector MeshCenter=EscapeKraken->GetSkeletalMeshAsset()->GetBounds().Origin;
        EscapeKraken->SetWorldLocationAndRotation(Body-Rotation.RotateVector(MeshCenter*EscapeKraken->GetComponentScale()),Rotation);
    }
    for(int32 I=0;I<EscapeGrips.Num();++I)
    {
        auto* Grip=EscapeGrips[I].Get();auto* Link=EscapeGripRoots[I].Get();
        // Per arm: wind-up (rise and pull back) -> one fast whip strike (ease-in) -> hit -> wrap the hull.
        const float Start=GrabStart+I*GrabStagger,Hit=Start+GrabWind+GrabStrike;
        const float Wind=EscapePhase==1?Ease((T1-Start)/GrabWind):1.f;
        const float Strike=EscapePhase==1?FMath::Clamp((T1-Start-GrabWind)/GrabStrike,0.f,1.f):1.f;
        const float Close=EscapePhase==1?Ease((T1-Hit)/.6f):1.f;
        const float Release=EscapePhase==3?Ease((EscapeClock-I*.12f)/1.2f):0;
        const float Open=FMath::Max(1-Close,Release);
        const bool Visible=EscapePhase!=4&&(EscapePhase!=1||T1>Start)&&(EscapePhase!=3||EscapeClock<1.5f);
        Grip->SetVisibility(Visible);Link->SetVisibility(Visible&&EscapeKraken);
        const FVector Base=EscapeKraken?EscapeKraken->GetSocketLocation(I?TEXT("kr_tentL_1"):TEXT("kr_tentR_1")):Body;
        const FVector Target=Hold+FVector(0,(I?210.f:-210.f)*(1.f-.3f*Crush),0);
        const FVector Raised=Base+FVector(0,0,650)+(Base-Target).GetSafeNormal2D()*350;
        const FVector Reach=Strike>0?FMath::Lerp(Raised,Target,Strike*Strike*Strike):FMath::Lerp(Base,Raised,Wind);
        Grip->SetWorldLocation(Reach+FVector(0,0,-Release*550));
        Grip->SetWorldScale3D(FVector(EscapePhase==1?FMath::Lerp(.5f,1.f,Ease((T1-Start)/(GrabWind+GrabStrike))):FMath::Lerp(1.f,.8f,Crush)));
        Grip->SetWorldRotation(FRotator(0,I?180:0,0));Grip->SetMorphTarget(TEXT("Release"),Open);
        // Match the first ring of the actual morph, so the arm never detaches from its body or coil.
        const FVector Tip=Grip->GetComponentTransform().TransformPosition(FMath::Lerp(FVector(0,150,70),FVector(900,0,300),Open));
        const FVector Direction=(Tip-Base).GetSafeNormal();const float Length=FVector::Dist(Tip,Base);
        // In flight the arm arcs up like a whip; once it lands it blends into the approved wrap curve.
        const FVector FlightTangent=(Direction*.7f+FVector::UpVector*.7f*(1-Strike))*Length;
        Link->SetStartScale(FVector2D(.95f),false);Link->SetEndScale(FVector2D(FMath::Lerp(.6f,.84f,Close)),false);
        Link->SetStartAndEnd(Base,FMath::Lerp(FlightTangent,Direction*650+FVector(0,0,320),Close),Tip,Grip->GetComponentQuat().RotateVector(FVector(500,0,0)),true);
    }
    if(EscapeBlood)
    {
        // Blood bursts from the crushed hull at 0.9 s and spreads as a slow, rising cloud.
        const float Burst=EscapePhase==5?Ease((EscapeClock-.9f)/1.6f):0.f;
        EscapeBlood->SetVisibility(Burst>0);
        if(Burst>0)
        {
            for(int32 I=0;I<EscapeBlood->GetInstanceCount();++I)
            {
                FRandomStream R(I*7919+13);const FVector Dir=R.GetUnitVector();const float Spread=.4f+.6f*R.FRand();
                const FVector At=Center+Dir*(120.f+520.f*Burst*Spread)+FVector(0,0,140.f*Burst*R.FRand());
                // Small droplets in front, a few wider smears: stretched along their flight so they read as spray, not balls.
                const float Size=(.06f+(I%7==0?.38f:.16f)*R.FRand())*Burst;
                EscapeBlood->UpdateInstanceTransform(I,FTransform(Dir.ToOrientationQuat(),At,FVector(Size*(1.8f-.8f*Burst),Size,Size)),true,I==EscapeBlood->GetInstanceCount()-1,true);
            }
        }
    }
    if(EscapePhase==3 && EscapeClock>=EscapeReleaseTime)
    {bEscapeEncounterComplete=true;EscapePhase=0;EndRun(true,TEXT("크라켄의 촉수를 떨쳐냈습니다. 노틸러스가 심해를 탈출했습니다."));}
    if(EscapePhase==5 && EscapeClock>=EscapeCrushTime)
    {EscapePhase=0;EndRun(false,TEXT("크라켄의 촉수가 노틸러스를 짓눌렀습니다. 잠수부는 심해에서 돌아오지 못했습니다."));}
}
// [AI] 끝
void AAbyssGameMode::ResetEscapeEncounter()
{
    if(auto* PC=UGameplayStatics::GetPlayerController(this,0))if(PC->PlayerCameraManager){PC->PlayerCameraManager->SetManualCameraFade(0,FLinearColor::Black,false);PC->PlayerCameraManager->StopCameraFade();}
    for(int32 I=0;I<EscapeVessels.Num();++I)if(IsValid(EscapeVessels[I])&&EscapeVesselOrigins.IsValidIndex(I))
    {
        AActor* A=EscapeVessels[I];
        if(USceneComponent* Parent=A->GetRootComponent()->GetAttachParent())A->AttachToComponent(Parent,FAttachmentTransformRules::KeepWorldTransform,EscapeVesselSockets[I]);
        A->SetActorTransform(EscapeVesselOrigins[I]);
    }
    for(int32 I=0;I<EscapeDoors.Num();++I)if(IsValid(EscapeDoors[I]) && EscapeDoorOrigins.IsValidIndex(I))EscapeDoors[I]->SetActorTransform(EscapeDoorOrigins[I]);
    if(RoamingKraken&&EscapeProps&&EscapeProps->ActorHasTag(TEXT("RestoreRoamingKraken")))RoamingKraken->SetActorHiddenInGame(false);
    if(EscapeCamera)EscapeCamera->Destroy();if(EscapeProps)EscapeProps->Destroy();
    EscapeCamera=nullptr;EscapeProps=nullptr;EscapeWheel=nullptr;EscapeBlood=nullptr;EscapeKraken=nullptr;EscapeGrips.Empty();EscapeGripRoots.Empty();EscapeLights.Empty();EscapeVessels.Empty();EscapeDoors.Empty();EscapeVesselOrigins.Empty();EscapeVesselSockets.Empty();EscapeVesselDepartureOrigins.Empty();EscapeDoorOrigins.Empty();
    EscapeGrabClip=nullptr;EscapePhase=0;bEscapeEncounterComplete=false;EscapeProgress=0;EscapeLastSide=0;EscapeWheelAngle=0;
    if(auto* PC=UGameplayStatics::GetPlayerController(this,0))if(APawn* P=PC->GetPawn()){P->SetActorHiddenInGame(false);P->SetActorEnableCollision(true);PC->SetViewTarget(P);}
}
