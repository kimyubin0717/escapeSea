// [AI: ChatGPT] 시작 - 시작 로딩·잠수함 중간 저장 구현
#include "Game/AbyssGameMode.h"
#include "Game/AbyssExperienceComponent.h"
#include "Drone/AbyssDroneComponent.h"
#include "Save/AbyssSaveService.h"
#include "Characters/AbyssDiver.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

void AAbyssGameMode::InitializeCheckpoint()
{
    TArray<AActor*> Stations,Anchors;
    UGameplayStatics::GetAllActorsWithTag(this,TEXT("EscapeSeaCheckpointStation"),Stations);
    UGameplayStatics::GetAllActorsWithTag(this,TEXT("EscapeSeaCheckpointAnchor"),Anchors);
    if(!Stations.IsEmpty()&&!CheckpointMarker)
    {
        CheckpointMarker=Stations[0];CheckpointPosition=Anchors.IsEmpty()?CheckpointMarker->GetActorLocation()+FVector(0,-180,0):Anchors[0]->GetActorLocation();
        auto* Light=NewObject<UPointLightComponent>(CheckpointMarker);Light->SetupAttachment(CheckpointMarker->GetRootComponent());Light->SetRelativeLocation(FVector(0,0,310));Light->SetIntensity(100);Light->SetAttenuationRadius(650);Light->SetLightColor(FLinearColor(.12f,1.f,.7f));Light->SetCastShadows(false);Light->RegisterComponent();Light->SetWorldLocation(CheckpointMarker->GetActorLocation()+FVector(0,-120,310));
        if(auto* Caption=Label(FVector::ZeroVector,TEXT("SAVE [E]"),FColor(110,255,210),70)){Caption->SetActorLocation(CheckpointMarker->GetActorLocation()+FVector(0,0,425));Caption->SetActorRotation(FRotator(0,-90,0));}
        return;
    }
    TArray<AActor*> Hulls;UGameplayStatics::GetAllActorsWithTag(this,TEXT("AbyssMk2Hull"),Hulls);
    if(Hulls.IsEmpty() || CheckpointMarker)return;
    FVector Center,Extent;Hulls[0]->GetActorBounds(false,Center,Extent);
    FCollisionQueryParams Query;Query.AddIgnoredActor(UGameplayStatics::GetPlayerPawn(this,0));
    bool Found=false;
    for(float Side:{280.f,400.f,520.f})
    {
        for(float Along:{0.f,.6f,-.6f})
        {
            const FVector Candidate=Center+FVector(Extent.X+Side,Extent.Y*Along,0);FHitResult Floor;
            if(!GetWorld()->LineTraceSingleByChannel(Floor,Candidate+FVector(0,0,500),Candidate-FVector(0,0,1000),ECC_WorldStatic,Query)||Floor.ImpactNormal.Z<.65f)continue;
            const FVector Point=Floor.ImpactPoint;
            if(Sites.ContainsByPredicate([&](const FAbyssSite& Site){return FVector::DistSquared2D(Point,Site.Position)<FMath::Square(200.f);}))continue;
            if(GetWorld()->OverlapBlockingTestByChannel(Point+FVector(0,0,70),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(40),Query))continue;
            CheckpointPosition=Point;Found=true;break;
        }
        if(Found)break;
    }
    if(!Found){UE_LOG(LogTemp,Warning,TEXT("CHECKPOINT no clear service position beside submarine"));return;}
    auto* Mesh=Shape(FVector::ZeroVector,FVector(.35f,.35f,.5f),FLinearColor(.12f,.8f,.65f),false);
    Mesh->SetCastShadow(false);CheckpointMarker=Mesh->GetOwner();CheckpointMarker->SetActorLocation(CheckpointPosition+FVector(0,0,45));
    CheckpointMarker->Tags.Add(TEXT("EscapeSeaCheckpoint"));
    if(AActor* Caption=Label(FVector::ZeroVector,TEXT("SAVE"),FColor(110,235,210),28))Caption->SetActorLocation(CheckpointPosition+FVector(0,0,115));
    UE_LOG(LogTemp,Display,TEXT("CHECKPOINT_READY %s"),*CheckpointPosition.ToString());
}
bool AAbyssGameMode::AtCheckpoint() const
{
    const auto* P=UGameplayStatics::GetPlayerPawn(this,0);
    if(!P || !CheckpointMarker || bMenu || bEnded || bInventory || EscapePhase>0 || RepairSite!=INDEX_NONE || SalvageSite!=INDEX_NONE || DroneSupport->bChoiceOpen || DroneSupport->bAiming ||
        FVector::DistSquared(P->GetActorLocation(),CheckpointPosition+FVector(0,0,70))>FMath::Square(260.f))return false;
    FCollisionQueryParams Query;Query.AddIgnoredActor(P);Query.AddIgnoredActor(CheckpointMarker);
    return !GetWorld()->LineTraceTestByChannel(P->GetActorLocation(),CheckpointPosition+FVector(0,0,60),ECC_Visibility,Query);
}
// [AI: ChatGPT] 시작 - 플레이 편의·튜토리얼·일시정지 UI 구현
bool AAbyssGameMode::SaveAtCheckpoint()
{
    if(!AtCheckpoint())return false;
    const int32 PreviousSeen=Experience->Progress.Seen;Experience->Mark(UAbyssExperienceComponent::Save);
    const bool Saved=FAbyssSaveService::SaveRun(this,true);
    if(!Saved)Experience->Progress.Seen=PreviousSeen;
    Notify(Saved ? TEXT("잠수함 중간 저장 완료 · 시작 메뉴의 ‘잠수함 저장 불러오기’로 돌아올 수 있습니다.") : TEXT("중간 저장 실패 · 저장 폴더의 접근 권한과 여유 공간을 확인하세요."),Saved ? TEXT("info") : TEXT("warning"),Saved ? 45 : 90);
    if(Saved)PlayCue(TEXT("ui_confirm"));
    return Saved;
}
// [AI] 끝
// [AI] 끝
