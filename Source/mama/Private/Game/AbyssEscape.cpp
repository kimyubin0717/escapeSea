#include "Game/AbyssGameMode.h"
#include "Game/AbyssExperienceComponent.h"
#include "Characters/AbyssDiver.h"
#include "Save/AbyssSaveService.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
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
#include "EngineUtils.h"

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
            FTransform Closed=Mount->GetSocketTransform(Socket);Closed.SetScale3D(A->GetActorScale3D());Closed.SetRotation(Mount->GetComponentQuat());
            A->AttachToComponent(Mount,FAttachmentTransformRules::KeepWorldTransform,Socket);A->SetActorTransform(Closed);
        }
    }
    EscapeVesselDepartureOrigins.Empty();for(AActor* A:EscapeVessels)EscapeVesselDepartureOrigins.Add(A->GetActorTransform());
    EscapeOrigin=EscapeVessels[0]->GetActorLocation();EscapeGripAnchor=EscapeOrigin+FVector(0,-2600,2000);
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
            if(const auto* Anim=CreatureAnimations.Find(RoamingKraken))EscapeKraken->PlayAnimation(Anim->Attack ? Anim->Attack.Get() : Anim->Movement.Get(),true);
        }
    if(RoamingKraken&&!RoamingKraken->IsHidden())
    {EscapeProps->Tags.Add(TEXT("RestoreRoamingKraken"));RoamingKraken->SetActorHiddenInGame(true);}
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
    if(EscapePhase==1)EscapeClock=6.5f;
    if(EscapePhase==3)EscapeClock=4.5f;
    if(EscapePhase==5){EscapePhase=2;EscapeClock=0;EscapeProgress=0;EscapeTimeLeft=18;EscapeLastSide=0;EscapeAlarmClock=0;}
}
// [AI: ChatGPT] 시작 - 플레이 편의·튜토리얼·일시정지 UI 구현
void AAbyssGameMode::TickEscapeEncounter(float Dt)
{
    // [AI: ChatGPT] 시작 - 종료 후 탈출 연출 지연 실행 방지
    if(bEnded)return;
    // [AI] 끝
    if(!EscapeCamera || EscapeVessels.IsEmpty())return;
    EscapeClock+=Dt;EscapeInputClock+=Dt;
    const auto Ease=[](float V){return FMath::SmoothStep(0.f,1.f,FMath::Clamp(V,0.f,1.f));};
    FVector Offset=EscapePhase==4?FVector::ZeroVector:FVector(0,-2600,2000);
    if(EscapePhase==1)
    {
        Offset=FVector(0,-2600*Ease((EscapeClock-1.1f)/3.4f),2000*Ease((EscapeClock-1.9f)/1.2f));
        for(int32 I=0;I<EscapeDoors.Num();++I)
        {
            FTransform T=EscapeDoorOrigins[I];
            if(EscapeDoors[I]->ActorHasTag(TEXT("EscapeSeaBayDoor")))T.AddToTranslation(FVector(0,0,290*Ease(EscapeClock/1.3f)));
            else T.ConcatenateRotation(FQuat(FVector::RightVector,FMath::DegreesToRadians(-85.f*Ease(EscapeClock/1.3f))));
            EscapeDoors[I]->SetActorTransform(T);
        }
        if(EscapeClock>=6.5f)
        {EscapePhase=2;EscapeClock=0;EscapeAlarmClock=0;PlayCue(TEXT("hull_strain"));PlayCue(TEXT("emergency_voice"));}
    }
    else if(EscapePhase==2)
    {
        EscapeTimeLeft=FMath::Max(0.f,EscapeTimeLeft-Dt);EscapeProgress=FMath::Max(0.f,EscapeProgress-Dt*.012f);
        if(EscapeTimeLeft<=0){EscapePhase=5;EscapeClock=0;PlayCue(TEXT("hull_strain"));}
    }
    else if(EscapePhase==3)Offset+=FVector(0,-6500,4200)*Ease(EscapeClock/4.5f);
    const FQuat Heading(FVector::UpVector,PI*(EscapePhase==4?0.f:EscapePhase==1?Ease(EscapeClock/1.2f):1.f));
    FTransform Motion=EscapeVesselDepartureOrigins[0];
    Motion.SetLocation(EscapeOrigin+Offset);Motion.SetRotation(Heading*Motion.GetRotation());
    if(EscapePhase==2||EscapePhase==5)Motion.ConcatenateRotation(FQuat(FVector::ForwardVector,FMath::DegreesToRadians(FMath::Sin(EscapeClock*5.f)*1.2f*Experience->Shake)));
    for(int32 I=0;I<EscapeVessels.Num();++I)
        EscapeVessels[I]->SetActorTransform(EscapeVesselDepartureOrigins[I].GetRelativeTransform(EscapeVesselDepartureOrigins[0])*Motion);
    const FTransform Vessel=EscapeVessels[0]->GetActorTransform();const FVector Center=Vessel.GetLocation()+FVector(0,0,350);
    const bool Emergency=EscapePhase==2||EscapePhase==5;
    const bool Cabin=EscapePhase==4||Emergency||(EscapePhase==1&&EscapeClock<2.8f);
    FVector Cam,Look;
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
        if(EscapeClock<2.8f){Cam=Center+EscapeOutsideOffset;Look=Center;}
        else
        {
            const float Push=Ease((EscapeClock-2.8f)/3.7f);
            Cam=Center+FMath::Lerp(FVector(2900,1900,1400),FVector(2600,1700,1250),Push);
            Look=Center+FVector(450,-500,50);
            const float Impact=EscapeClock>=4.7f?FMath::Exp(-(EscapeClock-4.7f)*7.f)*Experience->Shake:0;
            Cam+=FVector(0,FMath::Sin(EscapeClock*73)*18,FMath::Sin(EscapeClock*91)*12)*Impact;
        }
    }
    else
    {
        Cam=EscapeGripAnchor+FVector(1800,1200,1000)+FVector(0,-1000,550)*Ease(EscapeClock/4.5f);Look=Center;
    }
    if(!Cabin)
    {
        FCollisionQueryParams Q;Q.AddIgnoredActor(UGameplayStatics::GetPlayerPawn(this,0));Q.AddIgnoredActor(EscapeProps);
        for(AActor* A:EscapeVessels)Q.AddIgnoredActor(A);
        FHitResult Hit;
        if(GetWorld()->SweepSingleByChannel(Hit,Look,Cam,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(20),Q))Cam=Hit.Location+Hit.Normal*25;
    }
    EscapeCamera->SetActorLocation(Cam);EscapeCamera->SetActorRotation((Look-Cam).Rotation());
    const float Fov=Cabin?80.f:EscapePhase==1&&EscapeClock<2.8f?58.f:EscapePhase==1?68.f:62.f;
    EscapeCamera->GetCameraComponent()->SetFieldOfView(Fov);
    TInlineComponentArray<USpotLightComponent*> Keys(EscapeProps);
    for(auto* Key:Keys)
    {
        const bool Rim=Key->ComponentHasTag(TEXT("EscapeRim"));
        if(Key->ComponentHasTag(TEXT("EscapeKrakenKey"))&&EscapeKraken)
        {
            const FVector Target=EscapeKraken->Bounds.Origin,At=Target+FVector(900,1100,1000);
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
    const FVector Hold=EscapePhase==1?Vessel.GetLocation():EscapeGripAnchor;
    const float Approach=EscapePhase==1?Ease((EscapeClock-2.6f)/2.5f):1.f;
    const float Retreat=EscapePhase==3?Ease(EscapeClock/1.8f):0.f;
    const FVector Body=Hold+FMath::Lerp(FVector(2400,-2400,650),FVector(600,-850,150),Approach)+FVector(-1500,0,-500)*Retreat;
    if(EscapeKraken)
    {
        EscapeKraken->SetVisibility(EscapePhase!=4&&(EscapePhase!=1||EscapeClock>2.8f)&&(EscapePhase!=3||EscapeClock<2.2f));
        const FQuat Rotation=FRotator(8*Approach-20*Retreat,(Hold-Body).Rotation().Yaw-90.f,5*FMath::Sin(Approach*PI)).Quaternion();
        const FVector MeshCenter=EscapeKraken->GetSkeletalMeshAsset()->GetBounds().Origin;
        EscapeKraken->SetWorldLocationAndRotation(Body-Rotation.RotateVector(MeshCenter*EscapeKraken->GetComponentScale()),Rotation);
    }
    for(int32 I=0;I<EscapeGrips.Num();++I)
    {
        auto* Grip=EscapeGrips[I].Get();auto* Link=EscapeGripRoots[I].Get();
        const float Close=EscapePhase==1?Ease((EscapeClock-3.4f-I*.24f)/1.7f):1.f;
        const float Release=EscapePhase==3?Ease((EscapeClock-I*.12f)/1.2f):0;
        const float Open=FMath::Max(1-Close,Release);
        const bool Visible=EscapePhase!=4&&(EscapePhase!=1||EscapeClock>3.4f+I*.24f)&&(EscapePhase!=3||EscapeClock<1.5f);
        Grip->SetVisibility(Visible);Link->SetVisibility(Visible&&EscapeKraken);
        Grip->SetWorldLocation(Hold+FVector(0,I?210:-210,-Release*550));
        Grip->SetWorldRotation(FRotator(0,I?180:0,0));Grip->SetMorphTarget(TEXT("Release"),Open);
        // Match the first ring of the actual morph, so the arm never detaches from its body or coil.
        const FVector Tip=Grip->GetComponentTransform().TransformPosition(FMath::Lerp(FVector(0,150,70),FVector(900,0,300),Open));
        const FVector Base=EscapeKraken?EscapeKraken->GetSocketLocation(I?TEXT("kr_tentL_1"):TEXT("kr_tentR_1")):Body;
        const FVector Direction=(Tip-Base).GetSafeNormal();
        Link->SetStartScale(FVector2D(.95f),false);Link->SetEndScale(FVector2D(.84f),false);
        Link->SetStartAndEnd(Base,Direction*650+FVector(0,0,320),Tip,Grip->GetComponentQuat().RotateVector(FVector(500,0,0)),true);
    }
    if(EscapePhase==3 && EscapeClock>=4.5f)
    {bEscapeEncounterComplete=true;EscapePhase=0;EndRun(true,TEXT("크라켄의 촉수를 떨쳐냈습니다. 노틸러스가 심해를 탈출했습니다."));}
}
// [AI] 끝
void AAbyssGameMode::ResetEscapeEncounter()
{
    for(int32 I=0;I<EscapeVessels.Num();++I)if(IsValid(EscapeVessels[I])&&EscapeVesselOrigins.IsValidIndex(I))
    {
        AActor* A=EscapeVessels[I];
        if(USceneComponent* Parent=A->GetRootComponent()->GetAttachParent())A->AttachToComponent(Parent,FAttachmentTransformRules::KeepWorldTransform,EscapeVesselSockets[I]);
        A->SetActorTransform(EscapeVesselOrigins[I]);
    }
    for(int32 I=0;I<EscapeDoors.Num();++I)if(IsValid(EscapeDoors[I]) && EscapeDoorOrigins.IsValidIndex(I))EscapeDoors[I]->SetActorTransform(EscapeDoorOrigins[I]);
    if(RoamingKraken&&EscapeProps&&EscapeProps->ActorHasTag(TEXT("RestoreRoamingKraken")))RoamingKraken->SetActorHiddenInGame(false);
    if(EscapeCamera)EscapeCamera->Destroy();if(EscapeProps)EscapeProps->Destroy();
    EscapeCamera=nullptr;EscapeProps=nullptr;EscapeWheel=nullptr;EscapeKraken=nullptr;EscapeGrips.Empty();EscapeGripRoots.Empty();EscapeLights.Empty();EscapeVessels.Empty();EscapeDoors.Empty();EscapeVesselOrigins.Empty();EscapeVesselSockets.Empty();EscapeVesselDepartureOrigins.Empty();EscapeDoorOrigins.Empty();
    EscapePhase=0;bEscapeEncounterComplete=false;EscapeProgress=0;EscapeLastSide=0;EscapeWheelAngle=0;
    if(auto* PC=UGameplayStatics::GetPlayerController(this,0))if(APawn* P=PC->GetPawn()){P->SetActorHiddenInGame(false);P->SetActorEnableCollision(true);PC->SetViewTarget(P);}
}
