// 역할 — 정비소 정문과 옆문의 배치 및 개폐를 처리한다.
// 정비소 정문(남쪽 셔터)과 동쪽 벽 옆 통로 문.
// - 둘 다 위로 말려 올라가는 셔터. 윗변을 고정한 채 높이만 줄였다 늘린다(탈출 연출의 셔터와 같은 방식).
// - 닫히면 바닥까지 내려와 충돌로 잠수부·몬스터 모두 막는다(몬스터 이동은 ECC_Pawn 쓸기 검사).
// - 근처에서 [E]로 열고 닫는다. 새 게임은 닫힌 상태로 시작한다.
#include "Game/AbyssGameMode.h"
#include "Characters/AbyssDiver.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"

namespace
{
    constexpr float MainGateWiden=1.18f;   // 셔터 폭(1631)을 바닥 틈(약 1860)보다 넓게
    constexpr float SideDoorWidth=200.f, SideDoorHeight=330.f;
    constexpr float DoorReach=360.f;       // 문 바닥 선분에서 [E]가 닿는 거리
    constexpr float DoorSpeed=1.6f;        // 초당 여닫힘 비율(약 0.6초)
}

void AAbyssGameMode::SetupBayDoors()
{
    BayDoors.Reset();
    AActor* Walls=nullptr;AActor* Shutter=nullptr;
    for(TActorIterator<AActor> It(GetWorld());It;++It)
    {
        if(!It->ActorHasTag( TEXT("AbyssInterior_RepairBay"))) continue;
        if(It->ActorHasTag( TEXT("EscapeSeaBayDoor")))Shutter=*It;
        else if(It->ActorHasTag( TEXT("AbyssInteriorWall")))Walls=*It;
    }
    if(!Walls||!Shutter) return;

    FVector WallCenter,WallExtent;Walls->GetActorBounds(false,WallCenter,WallExtent);
    const float Floor=WallCenter.Z-WallExtent.Z;

    // 높이 배율은 "윗변 고정, 아랫변이 바닥까지"가 되도록 현재 경계에서 구한다.

    auto Add=[&](AActor* Door,const TCHAR* Name,float Widen)
    {
        FAbyssBayDoor D;
        D.Actor=Door; 
        D.Name=Name; 
        D.Open=Door->GetActorTransform();

        FVector C,E;Door->GetActorBounds(false,C,E);

        D.Top=C.Z+E.Z;D.ClosedZ=FMath::Max(1.f,(D.Top-Floor)/FMath::Max(1.f,2*E.Z));
        D.Widen=Widen;
        D.Base=FVector(C.X,C.Y,Floor);

        if(auto* Mesh=Door->FindComponentByClass<UStaticMeshComponent>())
        {
            Mesh->SetMobility(EComponentMobility::Movable);
            Mesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
            Mesh->SetCollisionResponseToAllChannels(ECR_Block);
        }
        BayDoors.Add(D);
    };
    Add(Shutter,TEXT("정문"),MainGateWiden);
    // 옆 통로: 같은 셔터 메시를 작게 만들어 동쪽 벽 바깥면에 붙인다(가로가 벽을 따라 Y로 놓이게 90° 회전).
    if(auto* Mesh=Shutter->FindComponentByClass<UStaticMeshComponent>();
    Mesh&&Mesh->GetStaticMesh())
    {
        const FBox Local=Mesh->GetStaticMesh()->GetBoundingBox();
        const FVector Size=Local.GetSize();
        const FVector Scale(SideDoorWidth/FMath::Max(1.f,float(Size.X)), 40.f/FMath::Max(1.f,float(Size.Y)), 
          SideDoorHeight/FMath::Max(1.f,float(Size.Z)));
        FActorSpawnParameters Params;
        Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

        if(auto* Side=GetWorld()->SpawnActor<AStaticMeshActor>(FVector(WallCenter.X+WallExtent.X+6,18636.f,Floor),FRotator(0,90,0),Params))
        {
#if WITH_EDITOR
            Side->SetActorLabel(TEXT("ES_Bay_SideDoor"));
#endif
            Side->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
            Side->GetStaticMeshComponent()->SetStaticMesh(Mesh->GetStaticMesh());
            for(int32 I=0;I<Mesh->GetNumMaterials();++I)Side->GetStaticMeshComponent()->SetMaterial(I,Mesh->GetMaterial(I));
            Side->SetActorScale3D(Scale);
            // 메시 원점이 어디든 바닥에 아랫변이 닿게 맞춘다.
            FVector C,E;Side->GetActorBounds(false,C,E);
            Side->AddActorWorldOffset(FVector(0,0,Floor-(C.Z-E.Z)));
            Side->Tags.Add(TEXT("AbyssBaySideDoor"));
            Add(Side,TEXT("옆문"),1.f);
            // 새로 만든 문은 처음 모양이 곧 닫힌 모양이다: 열린 모양은 높이를 줄인 것.
            FAbyssBayDoor& D=BayDoors.Last();
            D.ClosedZ=1.f;D.OpenZ=.08f;
        }
    }
    for(int32 I=0; I<BayDoors.Num(); ++I)
    {
        BayDoors[I].bClosed=true;
        BayDoors[I].Alpha=1.f;PoseBayDoor(I);
    }
    UE_LOG(LogTemp,Display,TEXT("BAY_DOORS ready=%d main=%s side=%s"),BayDoors.Num(),
      BayDoors.Num()>0?*BayDoors[0].Base.ToString():TEXT("-"),BayDoors.Num()>1?*BayDoors[1].Base.ToString():TEXT("-"));
}

void AAbyssGameMode::PoseBayDoor(int32 Index)
{
    FAbyssBayDoor& D = BayDoors[Index];AActor* Door=D.Actor.Get();
    if(!Door) return;
    const float A=FMath::SmoothStep(0.f ,1.f, D.Alpha);   // 0 열림 → 1 닫힘
    FTransform T=D.Open;
    T.SetScale3D(T.GetScale3D()*FVector(FMath::Lerp(1.f,D.Widen,A),1,FMath::Lerp(D.OpenZ,D.ClosedZ,A)));
    Door->SetActorTransform(T);
    FVector C,E;Door->GetActorBounds(false,C,E);
    Door->AddActorWorldOffset(FVector(0,0,D.Top-(C.Z+E.Z)));
}

// AI 시작
void AAbyssGameMode::TickBayDoors(float Dt)
{
    if(GetEscapePhase()>0)return;   // 출항 연출이 정문 셔터를 직접 움직인다
    for(int32 I=0;I<BayDoors.Num();++I)
    {
        FAbyssBayDoor& D=BayDoors[I];const float Goal=D.bClosed?1.f:0.f;

        if(FMath::IsNearlyEqual(D.Alpha,Goal)) continue;

        D.Alpha=FMath::FInterpConstantTo(D.Alpha,Goal,Dt,DoorSpeed);
        PoseBayDoor(I);

        // 닫히는 셔터 아래에 잠수부가 있으면 다시 연다(끼임 방지).
        if(D.bClosed&&D.Actor.IsValid())
            if(const APawn* P=UGameplayStatics::GetPlayerPawn(this,0))
            {
                FVector C,E;D.Actor->GetActorBounds(false,C,E);

                if(FBox(C-E-FVector(45, 45, 0),C+E+FVector(45, 45, 0)).IsInside(P->GetActorLocation()))
                {
                    D.bClosed=false;
                    Notify(FString::Printf(TEXT("%s 아래에 있어 다시 엽니다"),*D.Name));
                }
            }
    }
}
// AI 끝

int32 AAbyssGameMode::NearestBayDoor() const
{
    const APawn* P=UGameplayStatics::GetPlayerPawn(this,0);
    if(!P||GetEscapePhase()>0) return INDEX_NONE;

    int32 Best=INDEX_NONE;
    float BestD=FMath::Square(DoorReach);

    for(int32 I=0; I<BayDoors.Num(); ++I)
    {
        // 정문은 폭이 18m라 가운데가 아니라 문 선분까지의 거리로 잰다.
        const FAbyssBayDoor& D=BayDoors[I];
        FVector C,E;
        if(!D.Actor.IsValid())continue;
        D.Actor->GetActorBounds(false,C,E);

        const FVector At=P->GetActorLocation();
        const FVector Near(FMath::Clamp(At.X,C.X-E.X,C.X+E.X),FMath::Clamp(At.Y,C.Y-E.Y,C.Y+E.Y),At.Z);
        const float Dist=FVector::DistSquared2D(At,Near);

        if(Dist<BestD)
        {
            BestD=Dist;Best=I;
        }
    }
    return Best;
}

void AAbyssGameMode::ToggleBayDoor(int32 Index)
{
    if(!BayDoors.IsValidIndex(Index)) return;

    FAbyssBayDoor& D=BayDoors[Index];
    D.bClosed=!D.bClosed;
    PlayCue(TEXT("cache_open"));
    Notify(FString::Printf(TEXT("정비소 %s을 %s"),*D.Name,D.bClosed?TEXT("닫았습니다 · 몬스터가 들어올 수 없습니다"):TEXT("열었습니다")));
    UE_LOG(LogTemp,Display,TEXT("BAY_DOOR %s closed=%d"),*D.Name,D.bClosed);
}
