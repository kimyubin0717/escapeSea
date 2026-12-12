// AI 시작
// 역할 — 도로의 산소·배터리 보급 위치와 보충을 관리한다.
#include "Game/AbyssGameMode.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "AbyssRoadSupplySpans.h"
#include "Common/GameConstants.h"
void AAbyssGameMode::InitializeRoadSupplies()
{
    if(!bImportedCity||!GetWorld()->GetMapName().EndsWith(TEXT("_Mk2")))return;
    FRandomStream Points(91357);
    FCollisionQueryParams Query;Query.AddIgnoredActor(UGameplayStatics::GetPlayerPawn(this,0));
    // Validate a fixed candidate pool once. Per-minute refreshes only reuse actors and positions.
    for(const auto& Road:RoadSupplySpans)for(int32 I=0;I<8;++I)
    {
        const FVector XY(Points.FRandRange(Road.X+130,Road.Y-130),Points.FRandRange(Road.Z+130,Road.W-130),0);
        if(FMath::Abs(XY.X)>MapHalfExtent-200||FMath::Abs(XY.Y)>MapHalfExtent-200)continue;
        if(CityInteriors.ContainsByPredicate([&](const FAbyssCityInterior& R){return FMath::Abs(XY.X-R.Center.X)<R.Extent.X+100&&FMath::Abs(XY.Y-R.Center.Y)<R.Extent.Y+100;}))continue;
        if(Sites.ContainsByPredicate([&](const FAbyssSite& S){return S.Kind!=FAbyssSite::LootCache&&FVector::DistSquared2D(S.Position,XY)<FMath::Square(250.f);}))continue;
        FHitResult Floor;
        if(!GetWorld()->LineTraceSingleByChannel(Floor,XY+FVector(0,0,500),XY-FVector(0,0,300),ECC_WorldStatic,Query)||Floor.ImpactNormal.Z<.9f||FMath::Abs(Floor.ImpactPoint.Z)>200)continue;
        const FVector At=Floor.ImpactPoint;
        if(GetWorld()->OverlapBlockingTestByChannel(At+FVector(0,0,75),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(55),Query))continue;
        if(RoadSupplyCandidates.ContainsByPredicate([&](const FVector& P){return FVector::DistSquared2D(P,At)<FMath::Square(400.f);}))continue;
        RoadSupplyCandidates.Add(At);
    }
    // 해초 은신처 추가: 검증된 도로 후보 중 기존 은신처·정비소에서 먼 곳을 골라 해초를 심는다.
    // 그 자리는 보급 후보에서 빼서 보급품이 해초 속에 묻히지 않게 한다. 저장 순서 호환을 위해 사이트는 맨 뒤에 붙인다.
    TArray<FVector> ExtraHides;
    {
        TArray<FVector> Taken;
        for(const auto& S:Sites)if(S.Kind==4||S.Kind==5)Taken.Add(S.Position);
        FRandomStream Pick(57013);TArray<FVector> Pool=RoadSupplyCandidates;
        for(int32 I=Pool.Num()-1;I>0;--I)Pool.Swap(I,Pick.RandRange(0,I));
        for(const FVector& At:Pool)
        {
            if(ExtraHides.Num()>=ExtraHideCount)break;
            if(Taken.ContainsByPredicate([&](const FVector& P){return FVector::DistSquared2D(P,At)<FMath::Square(3200.f);}))continue;
            ExtraHides.Add(At);Taken.Add(At);
            RoadSupplyCandidates.RemoveAll([&](const FVector& P){return FVector::DistSquared2D(P,At)<FMath::Square(500.f);});
        }
    }
    int32 Counts[2]={0,0};
    for(const auto& S:Sites)if(S.Kind==3)
    {
        if(S.ResourceDrop==EAbyssResourceDrop::Oxygen)++Counts[0];
        if(S.ResourceDrop==EAbyssResourceDrop::Battery)++Counts[1];
    }
    if(RoadSupplyCandidates.Num()<Counts[0]+Counts[1]){UE_LOG(LogTemp,Error,TEXT("ROAD_SUPPLY_CHECK FAIL insufficient accessible road positions"));return;}
    for(int32 Type=0;Type<2;++Type)for(int32 I=0;I<Counts[Type];++I)
    {
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,Type==0?TEXT("/Game/IntegratedCity/Salvage/Meshes/SM_ScubaTank"):TEXT("/Game/IntegratedCity/Salvage/Meshes/SM_Battery"));
        if(!ensure(Mesh))continue;
        auto* Actor=GetWorld()->SpawnActor<AActor>();Actor->Tags.Add(TEXT("AbyssRoadSupply"));
        auto* Part=NewObject<UStaticMeshComponent>(Actor);Actor->SetRootComponent(Part);
        Part->SetMobility(EComponentMobility::Movable);Part->SetStaticMesh(Mesh);Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);Part->RegisterComponent();
        auto& S=Sites.AddDefaulted_GetRef();S.Kind=3;S.bRoadSupply=true;S.Visual=Actor;
        S.ResourceDrop=Type==0?EAbyssResourceDrop::Oxygen:EAbyssResourceDrop::Battery;
        S.Name=Type==0?TEXT("ROAD OXYGEN REFILL"):TEXT("ROAD FLASHLIGHT BATTERY");
        S.LabelVisual=HiddenSiteLabel(Label(FVector::ZeroVector,S.Name,FColor(90,230,180),24));
    }
    for(const FVector& At:ExtraHides)AddSite(FVector(At.X/Abyss::MapScale,At.Y/Abyss::MapScale,At.Z),4,TEXT("KELP / HIDE"));
    UE_LOG(LogTemp,Display,TEXT("KELP_HIDES extra=%d"),ExtraHides.Num());
    RefreshRoadSupplies(FMath::Rand());
}

void AAbyssGameMode::RefreshRoadSupplies(int32 Seed)
{
    if(RoadSupplyCandidates.IsEmpty())return;
    RoadSupplySeed=Seed;RoadSupplyRemaining=60.f;
    FRandomStream Random(Seed);TArray<FVector> Available=RoadSupplyCandidates;
    for(int32 I=Available.Num()-1;I>0;--I)Available.Swap(I,Random.RandRange(0,I));
    int32 Ordinal=0;
    for(auto& S:Sites)if(S.bRoadSupply)
    {
        const int32 District=Ordinal++%4;
        int32 Pick=Available.IndexOfByPredicate([&](const FVector& At){return (At.X>=0?1:0)+(At.Y>=0?2:0)==District;});
        if(Pick==INDEX_NONE)Pick=0;
        if(!Available.IsValidIndex(Pick))break;
        const FVector At=Available[Pick];Available.RemoveAt(Pick);
        S.bUsed=false;S.Position=At+FVector(0,0,55);
        auto* Part=S.Visual->FindComponentByClass<UStaticMeshComponent>();
        S.HoverOrigin=At+FVector(0,0,16-Part->GetStaticMesh()->GetBoundingBox().Min.Z);
        S.Visual->SetActorLocation(S.HoverOrigin);S.Visual->SetActorHiddenInGame(false);
        if(S.LabelVisual){S.LabelVisual->SetActorLocation(At+FVector(0,0,125));S.LabelVisual->SetActorHiddenInGame(false);}
        if(S.GroundFX)S.GroundFX->SetActorLocation(At+FVector(0,0,3));
    }
}

void AAbyssGameMode::AdvanceRoadSupplies(float Dt)
{
    if(RoadSupplyCandidates.IsEmpty())return;
    RoadSupplyRemaining-=Dt;
    if(RoadSupplyRemaining<=0)RefreshRoadSupplies(FMath::Rand());
}
// AI 끝
