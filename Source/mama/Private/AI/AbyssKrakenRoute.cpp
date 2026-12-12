// 역할 — 크라켄의 월드 이동 경로를 계산한다.
#include "Game/AbyssGameMode.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"

// AI 시작
void AAbyssGameMode::BuildKrakenRoute()
{
    KrakenRoute.Reset();KrakenRouteLength=0.f;
    if (!RoamingKraken || Patrol.Num()<8) return;
    constexpr float Cell=1000.f,Height=550.f;
    const int32 Half=FMath::FloorToInt((MapHalfExtent-500.f)/Cell),Side=Half*2+1,Count=Side*Side;
    if (Half<1 || Count>4096) return;
    const FCollisionShape Body=FCollisionShape::MakeSphere(KrakenRadius()*.5f+30.f);
    FCollisionQueryParams Query;
    Query.AddIgnoredActor(RoamingKraken);
    if (APawn* P=UGameplayStatics::GetPlayerPawn(this,0)) Query.AddIgnoredActor(P);
    TArray<int8> Clear;Clear.Init(-1,Count);
    auto Position=[&](int32 Id){return FVector((Id%Side-Half)*Cell,(Id/Side-Half)*Cell,Height);};
    auto Free=[&](int32 Id)
    {
        if (Clear[Id]<0) Clear[Id]=!GetWorld()->OverlapBlockingTestByChannel(Position(Id),FQuat::Identity,ECC_WorldStatic,Body,Query);
        return Clear[Id]!=0;
    };
    auto Nearest=[&](const FVector& At)
    {
        int32 Best=INDEX_NONE;double Distance=TNumericLimits<double>::Max();
        // Test nearest cells first; avoid forcing every distant node into the collision cache.
        const int32 X=FMath::Clamp(FMath::RoundToInt(At.X/Cell)+Half,0,Side-1);
        const int32 Y=FMath::Clamp(FMath::RoundToInt(At.Y/Cell)+Half,0,Side-1);
        for (int32 Radius=0;Radius<=4 && Best==INDEX_NONE;++Radius)
            for (int32 DY=-Radius;DY<=Radius;++DY) for (int32 DX=-Radius;DX<=Radius;++DX)
            {
                const int32 NX=X+DX,NY=Y+DY;
                if (NX<0 || NY<0 || NX>=Side || NY>=Side) continue;
                const int32 Id=NY*Side+NX;
                const double D=FVector::DistSquared2D(At,Position(Id));
                if (D<Distance && Free(Id)) { Best=Id;Distance=D; }
            }
        return Best;
    };
    TArray<FVector> Anchors={FVector::ZeroVector};
    for (int32 I=0;I<Patrol.Num();++I) { Anchors.Add(Patrol[I]);if (I==3) Anchors.Add(FVector::ZeroVector); }
    Anchors.Add(FVector::ZeroVector);
    TSet<uint64> ClearEdges,BlockedEdges;
    int32 Start=Nearest(Anchors[0]);
    if (Start==INDEX_NONE) return;
    KrakenRoute.Add(Position(Start));
    for (int32 Leg=1;Leg<Anchors.Num();++Leg)
    {
        const int32 Goal=Nearest(Anchors[Leg]);
        if (Goal==INDEX_NONE) { KrakenRoute.Reset();return; }
        TArray<int32> Parent,Queue;Parent.Init(INDEX_NONE,Count);Queue.Add(Start);Parent[Start]=Start;
        for (int32 Head=0;Head<Queue.Num() && Parent[Goal]==INDEX_NONE;++Head)
        {
            const int32 At=Queue[Head],X=At%Side,Y=At/Side;
            for (int32 Next:{At-1,At+1,At-Side,At+Side})
            {
                if (Next<0 || Next>=Count || FMath::Abs(Next%Side-X)+FMath::Abs(Next/Side-Y)!=1 || Parent[Next]!=INDEX_NONE || !Free(Next)) continue;
                const uint64 Edge=(uint64(FMath::Min(At,Next))<<32)|uint32(FMath::Max(At,Next));
                if (BlockedEdges.Contains(Edge)) continue;
                if (!ClearEdges.Contains(Edge))
                {
                    if (GetWorld()->SweepTestByChannel(Position(At),Position(Next),FQuat::Identity,ECC_WorldStatic,Body,Query)) { BlockedEdges.Add(Edge);continue; }
                    ClearEdges.Add(Edge);
                }
                Parent[Next]=At;Queue.Add(Next);
            }
        }
        if (Parent[Goal]==INDEX_NONE) { KrakenRoute.Reset();return; }
        TArray<int32> Back;
        for (int32 At=Goal;At!=Start;At=Parent[At]) Back.Add(At);
        for (int32 I=Back.Num()-1;I>=0;--I) KrakenRoute.Add(Position(Back[I]));
        Start=Goal;
    }
    for (int32 I=1;I<KrakenRoute.Num();++I) KrakenRouteLength+=FVector::Dist(KrakenRoute[I-1],KrakenRoute[I]);
    UE_LOG(LogTemp,Display,TEXT("ABYSS_KRAKEN_ROUTE: %d low waypoints, %.0fm, %.0fs loop"),KrakenRoute.Num(),KrakenRouteLength/100.f,KrakenRouteLength/800.f);
}
// AI 끝
