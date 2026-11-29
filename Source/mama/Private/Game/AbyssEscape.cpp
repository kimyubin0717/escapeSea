#include "Game/AbyssGameMode.h"
#include "Game/AbyssExperienceComponent.h"
#include "Characters/AbyssDiver.h"
#include "Save/AbyssSaveService.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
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
    if (EscapePhase>0) return true;
    TArray<AActor*> Hulls;UGameplayStatics::GetAllActorsWithTag(this,TEXT("AbyssMk2Hull"),Hulls);
    for(AActor* A:Hulls)EscapeVessels.Add(A);
    if (EscapeVessels.IsEmpty()) return false;
    FAbyssSaveService::SaveRun(this);
    TArray<AActor*> Cabin;UGameplayStatics::GetAllActorsWithTag(this,TEXT("AbyssMk2Cabin"),Cabin);
    for (AActor* A:Cabin) EscapeVessels.AddUnique(A);
    EscapeVesselOrigins.Empty();
    for (AActor* A:EscapeVessels)
    {
        EscapeVesselOrigins.Add(A->GetActorTransform());
        if(auto* C=A->FindComponentByClass<UStaticMeshComponent>())C->SetMobility(EComponentMobility::Movable);
    }
    EscapeOrigin=EscapeVessels[0]->GetActorLocation();EscapeGripAnchor=EscapeOrigin+FVector(0,-2600,200);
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
    EscapeProps=GetWorld()->SpawnActor<AActor>();
    auto* Root=NewObject<USceneComponent>(EscapeProps);EscapeProps->SetRootComponent(Root);Root->RegisterComponent();
    for(int32 I=0;I<2;++I)
    {
        auto* C=NewObject<USkeletalMeshComponent>(EscapeProps);C->SetupAttachment(Root);
        C->SetSkeletalMesh(LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/IntegratedCity/RepairBay/SK_KrakenGrip")));
        if(C->GetSkeletalMeshAsset())C->SkinCacheUsage.Init(ESkinCacheUsage::Disabled,C->GetSkeletalMeshAsset()->GetLODNum());
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(false);C->RegisterComponent();C->SetVisibility(false);EscapeGrips.Add(C);
    }
    if(RoamingKraken)
        if(auto* Source=RoamingKraken->FindComponentByClass<USkeletalMeshComponent>())
        {
            EscapeKraken=NewObject<USkeletalMeshComponent>(EscapeProps);EscapeKraken->SetupAttachment(Root);EscapeKraken->SetSkeletalMesh(Source->GetSkeletalMeshAsset());
            if(EscapeKraken->GetSkeletalMeshAsset())EscapeKraken->SkinCacheUsage.Init(ESkinCacheUsage::Disabled,EscapeKraken->GetSkeletalMeshAsset()->GetLODNum());
            for(int32 I=0;I<Source->GetNumMaterials();++I)EscapeKraken->SetMaterial(I,Source->GetMaterial(I));
            EscapeKraken->SetCollisionEnabled(ECollisionEnabled::NoCollision);EscapeKraken->RegisterComponent();EscapeKraken->SetVisibility(false);EscapeKraken->SetWorldScale3D(Source->GetComponentScale()*1.5f);
            if(const auto* Anim=CreatureAnimations.Find(RoamingKraken))EscapeKraken->PlayAnimation(Anim->Attack ? Anim->Attack.Get() : Anim->Movement.Get(),true);
        }
    EscapeWheel=NewObject<UStaticMeshComponent>(EscapeProps);EscapeWheel->SetupAttachment(Root);
    EscapeWheel->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Game/IntegratedCity/RepairBay/SM_RepairBay_SteeringWheel")));
    EscapeWheel->SetCollisionEnabled(ECollisionEnabled::NoCollision);EscapeWheel->RegisterComponent();EscapeWheel->SetVisibility(false);
    for(int32 I=0;I<2;++I)
    {
        auto* C=NewObject<UPointLightComponent>(EscapeProps);C->SetupAttachment(Root);C->SetLightColor(FLinearColor(1,.025f,.01f));C->SetAttenuationRadius(900);C->SetIntensity(0);C->SetCastShadows(false);C->RegisterComponent();EscapeLights.Add(C);
    }
    if(auto* P=Cast<AAbyssDiver>(UGameplayStatics::GetPlayerPawn(this,0)))
    {P->SetActorHiddenInGame(true);P->SetActorEnableCollision(false);P->Flashlight->SetVisibility(false);}
    if(auto* PC=UGameplayStatics::GetPlayerController(this,0))PC->SetViewTarget(EscapeCamera);
    bInventory=false;bHidden=false;SalvageSite=INDEX_NONE;RepairSite=INDEX_NONE;
    EscapePhase=1;EscapeClock=0;EscapeInputClock=1;EscapeLastSide=0;EscapeProgress=0;EscapeTimeLeft=18;EscapeAlarmClock=0;
    PlayCue(TEXT("departure_engine"));return true;
}

void AAbyssGameMode::SteerEscape(int32 Side)
{
    if(bMenu || EscapePhase!=2 || (Side!=-1 && Side!=1) || EscapeInputClock<.075f)return;
    EscapeInputClock=0;
    if(Side==EscapeLastSide)EscapeProgress=FMath::Max(0.f,EscapeProgress-.02f);
    else {EscapeProgress=FMath::Min(1.f,EscapeProgress+.055f);PlayCue(TEXT("steering_turn"));}
    EscapeLastSide=Side;
    if(EscapeProgress>=1){EscapePhase=3;EscapeClock=0;PlayCue(TEXT("tentacle_release"));PlayCue(TEXT("departure_engine"));}
}
void AAbyssGameMode::SkipEscapeShot()
{
    if(bMenu)return;
    if(EscapePhase==1)EscapeClock=6.5f;
    if(EscapePhase==3)EscapeClock=4.5f;
    if(EscapePhase==5){EscapePhase=2;EscapeClock=0;EscapeProgress=0;EscapeTimeLeft=18;EscapeLastSide=0;EscapeAlarmClock=0;}
}
// [AI: ChatGPT] 시작 - 플레이 편의·튜토리얼·일시정지 UI 구현
void AAbyssGameMode::TickEscapeEncounter(float Dt)
{
    if(!EscapeCamera || EscapeVessels.IsEmpty())return;
    EscapeClock+=Dt;EscapeInputClock+=Dt;
    const auto Ease=[](float V){return FMath::SmoothStep(0.f,1.f,FMath::Clamp(V,0.f,1.f));};
    FVector Offset(0,-2600,200);
    if(EscapePhase==1)
    {
        Offset=FVector(0,-2600*Ease((EscapeClock-1.f)/3.f),200*Ease((EscapeClock-4.f)/1.f));
        for(int32 I=0;I<EscapeDoors.Num();++I)
        {
            FTransform T=EscapeDoorOrigins[I];
            if(EscapeDoors[I]->ActorHasTag(TEXT("EscapeSeaBayDoor")))T.SetScale3D(T.GetScale3D()*FVector(1,1,FMath::Lerp(1.f,.025f,Ease(EscapeClock/1.3f))));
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
    for(int32 I=0;I<EscapeVessels.Num();++I)
    {
        FTransform T=EscapeVesselOrigins[I];T.AddToTranslation(Offset);
        if(EscapePhase==2 || EscapePhase==5)T.ConcatenateRotation(FQuat(FVector::ForwardVector,FMath::DegreesToRadians(FMath::Sin(EscapeClock*5.f)*1.2f*Experience->Shake)));
        EscapeVessels[I]->SetActorTransform(T);
    }
    const FTransform Vessel=EscapeVessels[0]->GetActorTransform();const FVector Center=Vessel.GetLocation()+FVector(0,0,350);
    const bool Cabin=EscapePhase==2 || EscapePhase==5;
    FVector Cam,Look;
    if(Cabin)
    {
        Cam=Vessel.TransformPosition(FVector(90,0,170));Look=Vessel.TransformPosition(FVector(200,0,165));
        EscapeWheel->SetWorldLocation(Vessel.TransformPosition(FVector(130,0,145)));
        EscapeWheelAngle=FMath::FInterpTo(EscapeWheelAngle,EscapeLastSide*35.f,Dt,12.f);
        EscapeWheel->SetWorldRotation(Vessel.GetRotation()*FQuat(FVector::ForwardVector,FMath::DegreesToRadians(EscapeWheelAngle))*FQuat(FVector::RightVector,HALF_PI));
        EscapeWheel->SetWorldScale3D(FVector(1.1f));
        EscapeAlarmClock-=Dt;if(EscapeAlarmClock<=0){PlayCue(TEXT("emergency_alarm"));EscapeAlarmClock=2.4f;}
    }
    else {Cam=Center+EscapeOutsideOffset;Look=Center;}
    EscapeCamera->SetActorLocation(Cam);EscapeCamera->SetActorRotation((Look-Cam).Rotation());
    EscapeCamera->GetCameraComponent()->SetFieldOfView(Cabin ? 80.f : 58.f);
    EscapeWheel->SetVisibility(Cabin);
    for(int32 I=0;I<EscapeLights.Num();++I)
    {
        EscapeLights[I]->SetWorldLocation(Vessel.TransformPosition(FVector(I ? -110 : 80,I ? -90 : 90,220)));
        EscapeLights[I]->SetIntensity(Cabin ? 250.f+1000.f*FMath::Square(FMath::Sin(EscapeClock*PI*1.7f)) : 0);
    }
    for(int32 I=0;I<EscapeGrips.Num();++I)
    {
        auto* Grip=EscapeGrips[I].Get();const bool Visible=EscapePhase!=1 || EscapeClock>3.2f;Grip->SetVisibility(Visible);
        Grip->SetWorldLocation(EscapeGripAnchor+FVector(0,I ? 180 : -180,0));Grip->SetWorldRotation(FRotator(0,I ? 180 : 0,0));
        const float Release=EscapePhase==1 ? 1-Ease((EscapeClock-3.2f)/2.3f) : EscapePhase==3 ? Ease(EscapeClock/1.2f) : 0;
        Grip->SetMorphTarget(TEXT("Release"),Release);
    }
    if(EscapeKraken)
    {EscapeKraken->SetVisibility(EscapePhase!=1 || EscapeClock>2.7f);EscapeKraken->SetWorldLocation(EscapeGripAnchor+FVector(850,-650,750));EscapeKraken->SetWorldRotation(FRotator(0,150,0));}
    if(EscapePhase==3 && EscapeClock>=4.5f)
    {bEscapeEncounterComplete=true;EscapePhase=0;EndRun(true,TEXT("크라켄의 촉수를 떨쳐냈습니다. 노틸러스가 심해를 탈출했습니다."));}
}
// [AI] 끝
void AAbyssGameMode::ResetEscapeEncounter()
{
    for(int32 I=0;I<EscapeVessels.Num();++I)if(IsValid(EscapeVessels[I]) && EscapeVesselOrigins.IsValidIndex(I))EscapeVessels[I]->SetActorTransform(EscapeVesselOrigins[I]);
    for(int32 I=0;I<EscapeDoors.Num();++I)if(IsValid(EscapeDoors[I]) && EscapeDoorOrigins.IsValidIndex(I))EscapeDoors[I]->SetActorTransform(EscapeDoorOrigins[I]);
    if(EscapeCamera)EscapeCamera->Destroy();if(EscapeProps)EscapeProps->Destroy();
    EscapeCamera=nullptr;EscapeProps=nullptr;EscapeWheel=nullptr;EscapeKraken=nullptr;EscapeGrips.Empty();EscapeLights.Empty();EscapeVessels.Empty();EscapeDoors.Empty();EscapeVesselOrigins.Empty();EscapeDoorOrigins.Empty();
    EscapePhase=0;bEscapeEncounterComplete=false;EscapeProgress=0;EscapeLastSide=0;
    if(auto* PC=UGameplayStatics::GetPlayerController(this,0))if(APawn* P=PC->GetPawn()){P->SetActorHiddenInGame(false);P->SetActorEnableCollision(true);PC->SetViewTarget(P);}
}
