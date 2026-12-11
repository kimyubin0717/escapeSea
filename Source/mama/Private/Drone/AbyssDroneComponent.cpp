// [AI: ChatGPT] 시작 - 탐사 보조 드론 기능 구현
#include "Drone/AbyssDroneComponent.h"
#include "Game/AbyssGameMode.h"
#include "Game/AbyssExperienceComponent.h"
#include "Characters/AbyssDiver.h"
#include "Save/AbyssSaveService.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"
#include "Kismet/GameplayStatics.h"

UAbyssDroneComponent::UAbyssDroneComponent(){PrimaryComponentTick.bCanEverTick=false;}
AAbyssGameMode* UAbyssDroneComponent::Game() const{return Cast<AAbyssGameMode>(GetOwner());}

AActor* UAbyssDroneComponent::BuildBody(const FVector& Position,bool Broken)
{
    auto* A=GetWorld()->SpawnActor<AActor>();A->Tags.Add(TEXT("EscapeSeaDroneRuntime"));
    auto* Root=NewObject<USceneComponent>(A);A->SetRootComponent(Root);Root->RegisterComponent();A->SetActorLocation(Position);
    auto* Steel=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/IntegratedCity/RepairBay/Materials/M_BaySteel"));
    auto* Ivory=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/IntegratedCity/RepairBay/Materials/M_BayIvory"));
    auto Part=[&](const TCHAR* Shape,FVector At,FVector Scale,UMaterialInterface* Mat,FRotator Rot=FRotator::ZeroRotator)
    {
        auto* C=NewObject<UStaticMeshComponent>(A);C->SetupAttachment(Root);C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*(FString(TEXT("/Engine/BasicShapes/"))+Shape)));
        C->SetRelativeLocation(At);C->SetRelativeScale3D(Scale);C->SetRelativeRotation(Rot);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(false);if(Mat)C->SetMaterial(0,Mat);C->RegisterComponent();
    };
    Part(TEXT("Sphere"),FVector::ZeroVector,FVector(.52f,.4f,.28f),Ivory);
    Part(TEXT("Cube"),FVector(0,0,13),FVector(.3f,.23f,.05f),Steel);
    Part(TEXT("Sphere"),FVector(24,0,0),FVector(.08f,.16f,.12f),Steel);
    for(float Side:{-1.f,1.f})
    {
        Part(TEXT("Cube"),FVector(0,Side*23,0),FVector(.08f,.2f,.05f),Steel);
        Part(TEXT("Cylinder"),FVector(Broken && Side<0 ? -18.f : 0.f,Side*32,Broken && Side<0 ? -10.f : 0.f),FVector(.19f,.19f,.12f),Steel,FRotator(90,0,0));
    }
    if(Broken)A->SetActorRotation(FRotator(12,30,22));
    return A;
}
void UAbyssDroneComponent::Initialize()
{
    if(!Game() || !Game()->bImportedCity)return;
    TArray<AActor*> Anchors;UGameplayStatics::GetAllActorsWithTag(this,TEXT("EscapeSeaDroneWreck"),Anchors);
    if(Anchors.IsEmpty())return;
    TArray<AActor*> Benches;UGameplayStatics::GetAllActorsWithTag(this,TEXT("EscapeSeaDroneBench"),Benches);if(!Benches.IsEmpty())Workbench=Benches[0];
    const FVector Anchor=Anchors[0]->GetActorLocation();bool Safe=false;
    FCollisionQueryParams PlacementQuery;PlacementQuery.AddIgnoredActor(UGameplayStatics::GetPlayerPawn(this,0));
    for(FVector Offset:{FVector::ZeroVector,FVector(250,0,0),FVector(0,-250,0),FVector(250,-250,0),FVector(0,-500,0)})
    {
        const FVector Candidate=Anchor+Offset;FHitResult Floor;
        if(!GetWorld()->LineTraceSingleByChannel(Floor,Candidate+FVector(0,0,300),Candidate-FVector(0,0,250),ECC_WorldStatic,PlacementQuery)||Floor.ImpactNormal.Z<.65f)continue;
        const FVector Ground=Floor.ImpactPoint;
        if(Game()->Sites.ContainsByPredicate([&](const FAbyssSite& S){return FVector::DistSquared2D(S.Position,Ground)<FMath::Square(240.f);}))continue;
        if(Game()->ExtraHunters.ContainsByPredicate([&](const FAbyssHunter& H){return H.Actor && FVector::DistSquared2D(H.Actor->GetActorLocation(),Ground)<FMath::Square(500.f);}))continue;
        if(GetWorld()->OverlapBlockingTestByChannel(Ground+FVector(0,0,50),FQuat::Identity,ECC_WorldStatic,FCollisionShape::MakeSphere(35),PlacementQuery))continue;
        WreckPosition=Ground;Safe=true;break;
    }
    if(!Safe){UE_LOG(LogTemp,Warning,TEXT("DRONE_WRECK no clear placement near authored anchor"));return;}
    Wreck=BuildBody(WreckPosition+FVector(0,0,35),true);
    Enemies.Empty();if(Game()->Hunter)Enemies.Add(Game()->Hunter);
    for(const auto& Enemy:Game()->ExtraHunters)if(Enemy.Actor)Enemies.AddUnique(Enemy.Actor);
    if(Game()->RoamingKraken)Enemies.AddUnique(Game()->RoamingKraken);
}
bool UAbyssDroneComponent::NearWreck() const
{
    const auto* P=UGameplayStatics::GetPlayerPawn(this,0);
    if(!P || !Wreck || State.bRecovered || FVector::DistSquared(P->GetActorLocation(),WreckPosition+FVector(0,0,35))>FMath::Square(260.f))return false;
    FCollisionQueryParams Q;Q.AddIgnoredActor(P);Q.AddIgnoredActor(Wreck);
    if(Workbench)Q.AddIgnoredActor(Workbench);
    return !GetWorld()->LineTraceTestByChannel(P->GetActorLocation(),WreckPosition+FVector(0,0,25),ECC_Visibility,Q);
}
FString UAbyssDroneComponent::Prompt() const{return NearWreck() ? (Game()&&Game()->Repaired[0] ? TEXT("[E] 정비대에서 탐사 드론 수리") : TEXT("드론 정비 · 잠수함 1단계 전력 수리 필요")) : FString();}
bool UAbyssDroneComponent::TryRecover()
{
    auto* G=Game();if(!G || G->bMenu || G->bEnded || G->bInventory || G->SalvageSite!=INDEX_NONE || G->RepairSite!=INDEX_NONE || G->EscapePhase>0 || !NearWreck())return false;
    if(!G->Repaired[0]){G->Notify(TEXT("잠수함 1단계 전력을 먼저 수리하면 드론 정비대를 사용할 수 있습니다."));return false;}
    State.bRecovered=true;State.Seed=int32(HashCombineFast(GetTypeHash(G->CacheLayoutSeed),GetTypeHash(FMath::RoundToInt(G->Elapsed*10))));
    FAbyssDroneNeed Need;Need.Oxygen=G->Oxygen/G->OxygenCapacity;Need.Battery=G->BatteryRemaining/G->FlashlightDuration;Need.HurtAge=State.HurtAge;Need.ChaseAge=State.ChaseAge;Need.bLight=G->bLight;
    const int32 Stage=G->NextRepairStage();Need.Missing=Stage<3 ? FMath::Max(0,2-G->Inventory[Stage]) : 0;
    State.Candidates=Draw(Scores(Need),State.Seed);State.Reasons.Empty();
    for(int32 Id:State.Candidates)
    {
        FString Reason;
        if(Id==0)Reason=FString::Printf(TEXT("회수 당시 산소 %d%% · 배터리 %d%%. 더 부족한 보급을 우선합니다."),FMath::RoundToInt(Need.Oxygen*100),FMath::RoundToInt(Need.Battery*100));
        if(Id==1)Reason=Need.Missing>0 ? FString::Printf(TEXT("회수 당시 다음 수리 단계의 부품이 %d개 부족했습니다."),Need.Missing) : TEXT("회수 당시 다음 수리에 필요한 부품이 충분했습니다. 이후 단계 탐색에 사용할 수 있습니다.");
        if(Id==2)Reason=Need.HurtAge<45 ? TEXT("회수 전 45초 안에 피격됐습니다. 근거리 위험 경보가 도움이 됩니다.") : Need.ChaseAge<45 ? TEXT("회수 전 45초 안에 추격을 받았습니다.") : TEXT("회수 전 45초 동안 확인된 피격·추격이 없습니다. 예방 경보 기능입니다.");
        if(Id==3)Reason=Need.ChaseAge<45 ? TEXT("회수 전 45초 안에 추격을 받았습니다. 보이지 않는 적을 다른 곳으로 유인할 수 있습니다.") : TEXT("최근 추격 기록은 없습니다. 다음 위험 상황에서 소음으로 우회할 수 있습니다.");
        if(Id==4)Reason=FString::Printf(TEXT("회수 당시 배터리 %d%% · 손전등 %s. 보조광은 배터리를 소모하지 않지만 적에게 노출됩니다."),FMath::RoundToInt(Need.Battery*100),Need.bLight ? TEXT("켜짐") : TEXT("꺼짐"));
        State.Reasons.Add(Reason);
    }
    if(Wreck)Wreck->SetActorHiddenInGame(true);
    G->PlayCue(TEXT("pickup"));if(auto* P=Cast<AAbyssDiver>(UGameplayStatics::GetPlayerPawn(this,0)))P->PlayAction(TEXT("Pickup"));
    bChoiceOpen=true;G->bInventory=false;G->Experience->SetPaused(true);FAbyssSaveService::SaveRun(this);return true;
}
void UAbyssDroneComponent::OpenChoice()
{
    auto* G=Game();if(!G || G->bMenu || G->bEnded || G->bInventory || G->EscapePhase>0 || !State.bRecovered || State.Selected!=INDEX_NONE)return;
    bChoiceOpen=true;bAiming=false;G->Experience->SetPaused(true);
}
void UAbyssDroneComponent::CloseChoice(){bChoiceOpen=false;bAiming=false;if(auto* G=Game())G->Experience->SetPaused(G->bMenu);FAbyssSaveService::SaveRun(this);}
bool UAbyssDroneComponent::Choose(int32 Feature)
{
    auto* G=Game();if(!G || G->bMenu || !bChoiceOpen || !State.bRecovered || State.Selected!=INDEX_NONE || !State.Candidates.Contains(Feature))return false;
    State.Selected=Feature;bChoiceOpen=false;bAiming=false;G->Experience->SetPaused(false);SpawnDrone();G->PlayCue(TEXT("repair_complete"));
    G->Notify(TEXT("탐사 드론 복구 완료 · ")+FeatureName(Feature)+TEXT(" · 선택한 기능만 작동합니다."));FAbyssSaveService::SaveRun(this);return true;
}
bool UAbyssDroneComponent::ClearSegment(const FVector& From,const FVector& To) const
{
    FCollisionQueryParams Q;Q.AddIgnoredActor(Drone);Q.AddIgnoredActor(Wreck);Q.AddIgnoredActor(UGameplayStatics::GetPlayerPawn(this,0));
    return !GetWorld()->SweepTestByChannel(From,To,FQuat::Identity,ECC_WorldStatic,FCollisionShape::MakeSphere(48),Q);
}
void UAbyssDroneComponent::SpawnDrone()
{
    if(Drone || State.Selected<0)return;
    auto* P=UGameplayStatics::GetPlayerPawn(this,0);if(!P)return;
    FVector Spawn=P->GetActorLocation()+FVector(0,0,50);bool Safe=false;
    for(FVector Offset:{FVector(0,0,50),FVector(0,80,40),FVector(0,-80,40),FVector(-90,0,40)})
        if(ClearSegment(P->GetActorLocation()+FVector(0,0,30),P->GetActorLocation()+Offset)){Spawn=P->GetActorLocation()+Offset;Safe=true;break;}
    if(!Safe){Status=TEXT("대기 · 주변 공간 부족");return;}
    Drone=BuildBody(Spawn,false);
    Indicator=NewObject<UPointLightComponent>(Drone);Indicator->SetupAttachment(Drone->GetRootComponent());Indicator->SetIntensity(30);Indicator->SetAttenuationRadius(100);Indicator->SetLightColor(FLinearColor(.12f,.7f,.7f));Indicator->SetCastShadows(false);Indicator->RegisterComponent();
    AssistLight=NewObject<USpotLightComponent>(Drone);AssistLight->SetupAttachment(Drone->GetRootComponent());AssistLight->SetRelativeLocation(FVector(25,0,0));AssistLight->SetIntensity(1100);AssistLight->SetAttenuationRadius(950);AssistLight->SetInnerConeAngle(16);AssistLight->SetOuterConeAngle(38);AssistLight->SetLightColor(FLinearColor(.55f,.8f,1));AssistLight->SetCastShadows(true);AssistLight->RegisterComponent();AssistLight->SetVisibility(false);
}
bool UAbyssDroneComponent::MoveTowards(const FVector& Target,float Dt)
{
    if(!Drone)return false;const FVector From=Drone->GetActorLocation(),Delta=Target-From;
    if(Delta.SizeSquared()<FMath::Square(35.f))return true;
    FVector Step=Delta.GetClampedToMaxSize(FMath::Min(430.f*Dt,Delta.Size()*FMath::Clamp(Dt*4.f,0.f,1.f)));
    bool Moved=false;
    if(ClearSegment(From,From+Step)){Drone->SetActorLocation(From+Step);Moved=true;}
    else
        for(float Angle:{60.f,-60.f,90.f,-90.f})
        {
            const FVector Side=Step.RotateAngleAxis(Angle,FVector::UpVector);
            if(FVector::DotProduct(Side,Delta)>0 && ClearSegment(From,From+Side)){Drone->SetActorLocation(From+Side);Moved=true;break;}
        }
    if(Moved)Drone->SetActorRotation(FMath::RInterpTo(Drone->GetActorRotation(),Delta.Rotation(),Dt,5));
    else Status=TEXT("대기 · 장애물 앞");
    return false;
}
void UAbyssDroneComponent::BeginAim()
{
    auto* G=Game();if(!G || G->bMenu || G->bEnded || G->bInventory || G->EscapePhase>0 || bChoiceOpen || State.Selected!=3 || !Drone)return;
    if(State.Cooldown>0){G->Notify(FString::Printf(TEXT("소음 유인 재사용까지 %d초"),FMath::CeilToInt(State.Cooldown)));return;}
    bAiming=!bAiming;
}
bool UAbyssDroneComponent::Deploy(float U,float V)
{
    if(!bAiming || !FMath::IsFinite(U)||!FMath::IsFinite(V)||U<0||U>1||V<0||V>1)return false;
    auto* PC=UGameplayStatics::GetPlayerController(this,0);if(!PC)return false;
    int32 W,H;PC->GetViewportSize(W,H);FVector Start,Direction;
    if(!PC->DeprojectScreenPositionToWorld(U*W,V*H,Start,Direction))return false;
    FCollisionQueryParams Q;Q.AddIgnoredActor(Drone);Q.AddIgnoredActor(Wreck);Q.AddIgnoredActor(PC->GetPawn());FHitResult Hit;
    if(!GetWorld()->LineTraceSingleByChannel(Hit,Start,Start+Direction*20000,ECC_WorldStatic,Q) || Hit.ImpactNormal.Z<.65f)return false;
    return DeployAt(Hit.ImpactPoint+FVector(0,0,90));
}
bool UAbyssDroneComponent::DeployAt(const FVector& Point)
{
    auto* G=Game();auto* P=UGameplayStatics::GetPlayerPawn(this,0);
    if(!G || !P || G->bMenu || G->bEnded || G->EscapePhase>0 || State.Selected!=3 || !Drone || State.Cooldown>0 || Point.ContainsNaN() || FVector::DistSquared(Point,P->GetActorLocation())>FMath::Square(1400.f) || FMath::Abs(Point.Z-P->GetActorLocation().Z)>160.f || !ClearSegment(Drone->GetActorLocation(),Point))return false;
    for(const auto& Room:G->CityInteriors)
    {
        const FVector D=Point-Room.Center;
        if(Room.bRefuge && FMath::Abs(D.X)<Room.Extent.X && FMath::Abs(D.Y)<Room.Extent.Y && D.Z<0 && D.Z> -1200)return false;
    }
    NoisePoint=Point;bGoingToNoise=true;NoiseRemaining=0;TravelRemaining=5;State.Cooldown=25;bAiming=false;Status=TEXT("기능 수행 · 유인 지점 이동");FAbyssSaveService::SaveRun(this);return true;
}
bool UAbyssDroneComponent::NoiseFor(AActor* Enemy,FVector& Position) const
{
    if(State.Selected!=3 || !Drone || !Enemy || NoiseRemaining<=0 || FVector::DistSquared(Enemy->GetActorLocation(),NoisePoint)>FMath::Square(1400.f))return false;
    FCollisionQueryParams Q;Q.AddIgnoredActor(Drone);Q.AddIgnoredActor(Enemy);
    if(GetWorld()->LineTraceTestByChannel(Enemy->GetActorLocation()+FVector(0,0,55),NoisePoint,ECC_Visibility,Q))return false;
    Position=NoisePoint;return true;
}
bool UAbyssDroneComponent::PlayerLightExposed() const
{
    const auto* G=Game();const auto* P=UGameplayStatics::GetPlayerPawn(this,0);
    return State.Selected==4 && Drone && AssistLight && AssistLight->IsVisible() && G && !G->bHidden && P && FVector::DistSquared(Drone->GetActorLocation(),P->GetActorLocation())<FMath::Square(450.f) && ClearSegment(Drone->GetActorLocation(),P->GetActorLocation());
}
void UAbyssDroneComponent::Scan()
{
    auto* G=Game();auto* P=UGameplayStatics::GetPlayerPawn(this,0);if(!G || !P || !Drone)return;
    TargetSite=INDEX_NONE;Guidance.Empty();
    const int32 Stage=G->NextRepairStage();const bool NeedAir=G->Oxygen/G->OxygenCapacity<=G->BatteryRemaining/G->FlashlightDuration;
    float Best=FMath::Square(3500.f);
    if(State.Selected==0 || State.Selected==1)
        for(int32 I=0;I<G->Sites.Num();++I)
        {
            const auto& S=G->Sites[I];if(S.bUsed || (S.Visual && !IsValid(S.Visual)))continue;
            const bool Match=State.Selected==0 ? S.Kind==3 && (NeedAir ? S.ResourceDrop==EAbyssResourceDrop::Oxygen && G->Oxygen<G->OxygenCapacity : S.ResourceDrop==EAbyssResourceDrop::Battery && G->BatteryRemaining<G->FlashlightDuration) :
                Stage<3 && G->Inventory[Stage]<2 && (S.Kind==Stage || (S.Kind==FAbyssSite::LootCache && S.CacheReward==Stage));
            if(!Match)continue;
            const float D=FVector::DistSquared(Drone->GetActorLocation(),S.Position);if(D<Best){Best=D;TargetSite=I;}
        }
    if(G->Sites.IsValidIndex(TargetSite))
    {
        const auto& S=G->Sites[TargetSite];const FVector D=S.Position-P->GetActorLocation();
        const TCHAR* Direction=FMath::Abs(D.X)>FMath::Abs(D.Y) ? (D.X>0 ? TEXT("동쪽") : TEXT("서쪽")) : (D.Y>0 ? TEXT("북쪽") : TEXT("남쪽"));
        const TCHAR* PartNames[]={TEXT("전력 전지"),TEXT("선체 합금"),TEXT("추진 부품")};
        Guidance=FString::Printf(TEXT("%s · %s %dm · 입구를 통해 접근하세요"),State.Selected==0 ? (NeedAir ? TEXT("산소 보급") : TEXT("배터리 보급")) : PartNames[FMath::Clamp(Stage,0,2)],Direction,FMath::RoundToInt(D.Size()/100));
    }
    else if(State.Selected==0 || State.Selected==1)Guidance=State.Selected==1 && (Stage>=3 || G->Inventory[Stage]>=2) ? TEXT("현재 수리 부품 충분 · 다음 단계 대기") : TEXT("35m 내 유효한 대상 없음 · 탐색 대기");
    if(State.Selected==2 && WarningCooldown<=0)
    {
        for(auto It=G->CacheMonsters.CreateConstIterator();It;++It)if(IsValid(It.Value()))Enemies.AddUnique(It.Value());
        for(AActor* Enemy:Enemies)
        {
            if(!IsValid(Enemy) || Enemy->IsHidden() || FVector::DistSquared(Drone->GetActorLocation(),Enemy->GetActorLocation())>FMath::Square(1200.f))continue;
            FCollisionQueryParams Q;Q.AddIgnoredActor(Drone);Q.AddIgnoredActor(Enemy);Q.AddIgnoredActor(P);
            if(GetWorld()->LineTraceTestByChannel(Drone->GetActorLocation(),Enemy->GetActorLocation()+FVector(0,0,55),ECC_Visibility,Q))continue;
            G->Notify(TEXT("드론 경보 · 가까운 곳에서 적의 움직임을 감지했습니다."),TEXT("warning"),80);G->PlayCue(TEXT("qte_fail"));WarningCooldown=8;break;
        }
    }
}
void UAbyssDroneComponent::Suspend()
{
    if(AssistLight)AssistLight->SetVisibility(false);if(Indicator)Indicator->SetVisibility(false);bAiming=false;
    if(Game() && (Game()->bEnded || Game()->EscapePhase>0)){bChoiceOpen=false;NoiseRemaining=0;bGoingToNoise=false;if(Drone)Drone->SetActorHiddenInGame(true);}
}
void UAbyssDroneComponent::Advance(float Dt)
{
    auto* G=Game();auto* P=UGameplayStatics::GetPlayerPawn(this,0);if(!G || !P)return;
    State.HurtAge=FMath::Min(120.f,State.HurtAge+Dt);State.ChaseAge=G->bChasing ? 0 : FMath::Min(120.f,State.ChaseAge+Dt);
    State.Cooldown=FMath::Max(0.f,State.Cooldown-Dt);WarningCooldown=FMath::Max(0.f,WarningCooldown-Dt);
    if(State.Selected<0)return;if(!Drone)SpawnDrone();if(!Drone)return;
    Drone->SetActorHiddenInGame(false);if(Indicator)Indicator->SetVisibility(true);
    if(AssistLight){AssistLight->SetVisibility(State.Selected==4 && !G->bHidden);AssistLight->SetWorldRotation(P->GetActorRotation()+FRotator(-12,0,0));}
    Status=TEXT("추종");
    if(bGoingToNoise)
    {
        Status=TEXT("기능 수행 · 유인 지점 이동");TravelRemaining-=Dt;
        if(MoveTowards(NoisePoint,Dt)){bGoingToNoise=false;NoiseRemaining=6;G->PlayCue(TEXT("cache_open"));}
        else if(TravelRemaining<=0){bGoingToNoise=false;Status=TEXT("복귀 · 이동 경로 막힘");}
    }
    else if(NoiseRemaining>0)
    {
        Status=TEXT("기능 수행 · 소음 유인");const int32 Previous=FMath::CeilToInt(NoiseRemaining);NoiseRemaining=FMath::Max(0.f,NoiseRemaining-Dt);
        if(FMath::CeilToInt(NoiseRemaining)!=Previous)G->PlayCue(TEXT("cache_open"));
    }
    else
    {
        const FVector Goal=P->GetActorLocation()-P->GetActorForwardVector()*100+P->GetActorRightVector()*100+FVector(0,0,45);
        Status=FVector::DistSquared(Drone->GetActorLocation(),Goal)>FMath::Square(300.f) ? TEXT("복귀") : TEXT("추종");
        if(MoveTowards(Goal,Dt))Status=TEXT("대기");
    }
    ScanClock-=Dt;if(ScanClock<=0){ScanClock=1.25f;Scan();}
    if(G->Sites.IsValidIndex(TargetSite) && (G->Sites[TargetSite].bUsed || (G->Sites[TargetSite].Visual && !IsValid(G->Sites[TargetSite].Visual)))){TargetSite=INDEX_NONE;Guidance=TEXT("대상 변경 · 다시 탐색 중");ScanClock=0;}
    if(Indicator)Indicator->SetLightColor(State.Selected==2 && WarningCooldown>5 ? FLinearColor(1,.08f,.02f) : FLinearColor(.12f,.7f,.7f));
}
void UAbyssDroneComponent::ClearActors()
{
    if(Drone)Drone->Destroy();Drone=nullptr;Indicator=nullptr;AssistLight=nullptr;
    NoiseRemaining=0;bGoingToNoise=false;bAiming=false;bChoiceOpen=false;TargetSite=INDEX_NONE;Guidance.Empty();ScanClock=0;WarningCooldown=0;NoiseInvestigators.Empty();
}
void UAbyssDroneComponent::Restore(const FAbyssDroneState& In)
{
    ClearActors();State=In;if(Wreck)Wreck->SetActorHiddenInGame(State.bRecovered);if(State.Selected>=0)SpawnDrone();
}
void UAbyssDroneComponent::EndPlay(const EEndPlayReason::Type Reason){ClearActors();if(Wreck)Wreck->Destroy();Super::EndPlay(Reason);}
// [AI] 끝
