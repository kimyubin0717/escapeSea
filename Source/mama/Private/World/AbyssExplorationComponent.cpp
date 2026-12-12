// 역할 — 지도에서 방문 기록과 건물 표시 상태를 관리한다.
// 탐험 지도: 레이더 안개·건물 발견·웨이포인트·들어갈 수 없는 배경 건물의 시드 배치.
#include "World/AbyssExplorationComponent.h"
#include "Game/AbyssGameMode.h"
#include "Game/AbyssExperienceComponent.h"
#include "AbyssRoadSupplySpans.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Dom/JsonObject.h"
#include "Misc/Base64.h"

namespace
{
// 배치를 바꿔도 되는 작은·중간 블록(주택·상점·창고). 큰 고층 블록은 마을 윤곽이라 고정한다.
EAbyssMapIcon BlockIcon(const FString& Mesh)
{
    if(Mesh.EndsWith(TEXT("_08"))||Mesh.EndsWith(TEXT("_12"))){
        return EAbyssMapIcon::House;
    }
    if(Mesh.EndsWith(TEXT("_07"))||Mesh.EndsWith(TEXT("_11"))||Mesh.EndsWith(TEXT("_04"))){
        return EAbyssMapIcon::Shop;
    }
    if(Mesh.EndsWith(TEXT("_09"))||Mesh.EndsWith(TEXT("_10"))){
        return EAbyssMapIcon::Warehouse;
    }


    return EAbyssMapIcon::Vacant;
}

bool Randomizable(const FString& Mesh){
    return BlockIcon(Mesh)!=EAbyssMapIcon::Vacant;
}

// AI 시작
FName InteriorKey(const AActor* Roof)
{
    if(Roof)for(FName Tag:Roof->Tags)if(Tag.ToString().StartsWith(TEXT("AbyssInterior_")))return Tag;
    return NAME_None;
}
}
// AI 끝

UAbyssExplorationComponent::UAbyssExplorationComponent(){
    PrimaryComponentTick.bCanEverTick=false;
}

AAbyssGameMode* UAbyssExplorationComponent::Game() const{
    return Cast<AAbyssGameMode>(GetOwner());
}

FString UAbyssExplorationComponent::IconName(EAbyssMapIcon Icon)
{
    switch(Icon)
    {
    case EAbyssMapIcon::RepairBay: return TEXT("정비소");
    case EAbyssMapIcon::Refuge: return TEXT("피난처");
    case EAbyssMapIcon::Cave: return TEXT("해저 동굴");
    case EAbyssMapIcon::Landmark:return TEXT("주요 건물");
    case EAbyssMapIcon::Flooded:return TEXT("침수 건물");
    case EAbyssMapIcon::House:return TEXT("주택");
    case EAbyssMapIcon::Warehouse:return TEXT("창고");
    case EAbyssMapIcon::Shop:return TEXT("소규모 상점");
    default:return TEXT("빈 건물");

    }
}

bool UAbyssExplorationComponent::FootprintHitsRoad(const FVector& C, const FVector2D& E, float Yaw, float Margin)
{
    // 부지 사각형(회전) 대 도로 사각형(축 정렬) 분리축 검사.
    const float R=FMath::DegreesToRadians(Yaw);
    const FVector2D Ax(FMath::Cos(R),FMath::Sin(R)),Ay(-FMath::Sin(R),FMath::Cos(R));
    const float BX=FMath::Abs(Ax.X)*E.X+FMath::Abs(Ay.X)*E.Y,BY=FMath::Abs(Ax.Y)*E.X+FMath::Abs(Ay.Y)*E.Y;

    for(const FVector4d& Road:RoadSupplySpans)
    {
        const FVector2D RC((Road.X+Road.Y)*.5,(Road.Z+Road.W)*.5),RH((Road.Y-Road.X)*.5+Margin,(Road.W-Road.Z)*.5+Margin);

        if(FMath::Abs(C.X-RC.X)>BX+RH.X||FMath::Abs(C.Y-RC.Y)>BY+RH.Y) continue;
        const FVector2D D(RC.X-C.X,RC.Y-C.Y);bool Separated=false;

        for(int32 K=0;K<2&&!Separated;++K)
        {
            const FVector2D A=K?Ay:Ax;const float Own=K?E.Y:E.X;
            Separated=FMath::Abs(FVector2D::DotProduct(D,A))>Own+FMath::Abs(A.X)*RH.X+FMath::Abs(A.Y)*RH.Y;
        }

        if(!Separated){return true;}
    }

    return false;
}

void UAbyssExplorationComponent::InitializeMap()
{
    auto* G=Game();
    if(!G) return;
    HalfExtent=FMath::Max(1000.f,G->MapHalfExtent);
    GridSize=FMath::CeilToInt(2*HalfExtent/CellSize);
    Revealed.Init(false,GridSize*GridSize);RevealedCount=0;
    FogPixels.Init(FColor(2,9,14,236),GridSize*GridSize);
    FogTexture=UTexture2D::CreateTransient(GridSize,GridSize,PF_B8G8R8A8);

    if(FogTexture)
    {
        FogTexture->Filter=TF_Bilinear;
        FogTexture->SRGB=false;
        FogTexture->AddressX=FogTexture->AddressY=TA_Clamp;
        FogTexture->UpdateResource();
    }

    bFogDirty=true;
    CollectBuildings();
}

void UAbyssExplorationComponent::CollectBuildings()
{
    auto* G=Game();
    Buildings.Reset();
    Lots.Reset();MeshPool.Reset();

    // 고정 건물: 들어갈 수 있는 실내 전체(정비소·피난처·동굴·주요 건물·침수 건물).

    for(const auto& Room:G->CityInteriors)
    {
        const FName Key=InteriorKey(Room.Roof);
        if(Key.IsNone()) continue;
        const FString K=Key.ToString();

        FAbyssMapBuilding B;
        B.Name=UAbyssExperienceComponent::RoomName(Key);
        B.Location=Room.Center;B.bEnterable=true;
        B.Icon=K.Contains(TEXT("RepairBay"))?EAbyssMapIcon::RepairBay:K.Contains(TEXT("SeaCave"))
            ?EAbyssMapIcon::Cave:Room.bRefuge?
            EAbyssMapIcon::Refuge:K.Contains(TEXT("Lobby_"))?EAbyssMapIcon::Flooded:EAbyssMapIcon::Landmark;

        B.bAlwaysKnown=B.Icon==EAbyssMapIcon::RepairBay;

        Buildings.Add(B);
    }
    // 배경 건물 부지: 태그 없는 SM_Block_* 액터 중 실내 껍데기와 겹치지 않는 것.


    TArray<AActor*> Blocks;
    // AI 시작
    for(TActorIterator<AActor> It(GetWorld()); It; ++It)
    {
        const auto* Mesh=It->FindComponentByClass<UStaticMeshComponent>();
        if(!Mesh||!Mesh->GetStaticMesh()||!It->Tags.IsEmpty()||!Mesh->GetStaticMesh()->GetName().StartsWith(TEXT("SM_Block_"))) continue;
        const FBox Box=Mesh->Bounds.GetBox();
        const bool Shell=G->CityInteriors.ContainsByPredicate([&](const FAbyssCityInterior& R)
            {return Box.Min.X<R.Center.X+R.Extent.X+200&&Box.Max.X>R.Center.X-R.Extent.X-200&&Box.Min.Y<R.Center.Y+R.Extent.Y+200&&Box.Max.Y>R.Center.Y-R.Extent.Y-200;});
        if(!Shell)Blocks.Add(*It);
    }
    Blocks.Sort([](const AActor& A,const AActor& B){return A.GetName()<B.GetName();});
    for(AActor* Actor:Blocks)
    {
        auto* Mesh=Actor->FindComponentByClass<UStaticMeshComponent>();UStaticMesh* Asset=Mesh->GetStaticMesh();
        FAbyssBuildingLot L;L.Actor=Actor;L.Mesh=Mesh;L.Original=Asset;L.OriginalTransform=Mesh->GetComponentTransform();
        const FBox Local=Asset->GetBoundingBox();const FVector Scale=L.OriginalTransform.GetScale3D().GetAbs();
        L.Yaw=L.OriginalTransform.Rotator().Yaw;
        L.LocalExtent=FVector2D(Local.GetExtent().X*Scale.X,Local.GetExtent().Y*Scale.Y);
        const FVector WorldCenter=L.OriginalTransform.TransformPosition(Local.GetCenter());
        L.BottomZ=Mesh->Bounds.GetBox().Min.Z;L.Center=FVector(WorldCenter.X,WorldCenter.Y,L.BottomZ);
        const int32 DX=FMath::Clamp(int32((L.Center.X+HalfExtent)/(2*HalfExtent)*4),0,3),DY=FMath::Clamp(int32((L.Center.Y+HalfExtent)/(2*HalfExtent)*4),0,3);
        L.District=DX+DY*4;
        if(Randomizable(Asset->GetName()))
        {
            // 비운 자리에 바닥이 있어야(구멍이 보이지 않게) 빈 부지로 쓸 수 있다.
            FCollisionQueryParams Q;Q.AddIgnoredActor(Actor);FHitResult Floor;
            L.bCanVacate=GetWorld()->LineTraceSingleByChannel(Floor,L.Center+FVector(0,0,200),L.Center-FVector(0,0,400),ECC_WorldStatic,Q)&&FMath::Abs(Floor.ImpactPoint.Z-L.BottomZ)<250.f;
            MeshPool.AddUnique(Asset);
        }
        FAbyssMapBuilding B;B.Location=L.Center;B.Icon=BlockIcon(Asset->GetName());B.Lot=Lots.Num();
        Buildings.Add(B);Lots.Add(L);
    }
}

void UAbyssExplorationComponent::ApplyBuildingLayout(int32 Seed)
{
    LayoutSeed=Seed;RandomizedLots=VacantLots=RoadRejected=0;
    FRandomStream R(Seed);
    // 이전 배치를 되돌린다(불러오기·같은 시드 재적용에도 결과가 같게).
    for(auto& L:Lots)if(L.bChanged&&L.Actor.IsValid()&&L.Mesh.IsValid())
    {
        // 빈 부지로만 쓴 블록은 정적(Static) 그대로라 숨김만 되돌린다.
        if(L.Mesh->Mobility==EComponentMobility::Movable){L.Mesh->SetStaticMesh(L.Original);L.Mesh->SetWorldTransform(L.OriginalTransform);}
        L.Actor->SetActorHiddenInGame(false);L.Actor->SetActorEnableCollision(true);L.bChanged=false;
    }
    TArray<int32> Order;for(int32 I=0;I<Lots.Num();++I)if(Lots[I].Mesh.IsValid()&&Randomizable(Lots[I].Original->GetName()))Order.Add(I);
    for(int32 I=Order.Num()-1;I>0;--I)Order.Swap(I,R.RandRange(0,I));
    int32 DistrictTotal[16]={},DistrictVacant[16]={};
    for(int32 I:Order)++DistrictTotal[Lots[I].District];
    const int32 MaxVacant=FMath::FloorToInt(Order.Num()*VacancyRate);
    TArray<bool> Vacant;Vacant.Init(false,Lots.Num());
    for(int32 I:Order)
    {
        const auto& L=Lots[I];
        // 구역마다 최소 70%의 건물은 남겨 한쪽이 텅 비거나 몰리지 않게 한다.
        if(!L.bCanVacate||VacantLots>=MaxVacant||DistrictVacant[L.District]+1>FMath::FloorToInt(DistrictTotal[L.District]*(1-DistrictKeep))||R.FRand()>.5f)continue;
        Vacant[I]=true;++VacantLots;++DistrictVacant[L.District];
    }
    for(int32 I:Order)
    {
        auto& L=Lots[I];UStaticMesh* Pick=L.Original;int32 Turn=0;
        if(Vacant[I])
        {
            L.Actor->SetActorHiddenInGame(true);L.Actor->SetActorEnableCollision(false);L.bChanged=true;continue;
        }
        // 부지 안에 들어가고(도로 침범 없음) 면적이 절반 이상인 블록만 후보. 원래 건물도 후보에 남겨 익숙함을 유지한다.
        struct FPick{UStaticMesh* Mesh;int32 Turn;};TArray<FPick> Picks;
        const FVector Scale=L.OriginalTransform.GetScale3D().GetAbs();
        for(UStaticMesh* M:MeshPool)
        {
            const FVector E=M->GetBoundingBox().GetExtent();
            for(int32 T=0;T<4;++T)
            {
                const FVector2D Fit=T%2?FVector2D(E.Y*Scale.X,E.X*Scale.Y):FVector2D(E.X*Scale.X,E.Y*Scale.Y);
                if(Fit.X>L.LocalExtent.X+5||Fit.Y>L.LocalExtent.Y+5||Fit.X*Fit.Y<.5f*L.LocalExtent.X*L.LocalExtent.Y)continue;
                if(FootprintHitsRoad(L.Center,Fit,L.Yaw,RoadMargin)){++RoadRejected;continue;}
                Picks.Add({M,T});
            }
        }
        if(!Picks.IsEmpty()){const FPick P=Picks[R.RandRange(0,Picks.Num()-1)];Pick=P.Mesh;Turn=P.Turn;}
        if(Pick==L.Original&&Turn==0)continue;
        const FQuat Rot=L.OriginalTransform.GetRotation()*FQuat(FVector::UpVector,FMath::DegreesToRadians(90.f*Turn));
        const FBox Local=Pick->GetBoundingBox();const FVector Scale3=L.OriginalTransform.GetScale3D();
        FVector At=L.Center-Rot.RotateVector(Local.GetCenter()*Scale3);
        At.Z=L.BottomZ-Local.Min.Z*Scale3.Z;
        L.Mesh->SetMobility(EComponentMobility::Movable);
        L.Mesh->SetStaticMesh(Pick);L.Mesh->SetWorldTransform(FTransform(Rot,At,Scale3));
        L.bChanged=true;++RandomizedLots;
    }
    // 지도 정보 갱신: 종류·이름·빈 부지.
    int32 Ordinal[9]={};
    for(auto& B:Buildings)if(B.Lot!=INDEX_NONE)
    {
        const auto& L=Lots[B.Lot];B.bVacant=Vacant[B.Lot];
        B.Icon=BlockIcon(L.Mesh.IsValid()&&L.Mesh->GetStaticMesh()?L.Mesh->GetStaticMesh()->GetName():L.Original->GetName());
        B.Name=FString::Printf(TEXT("%s %d"),*IconName(B.Icon),++Ordinal[int32(B.Icon)]);
    }
    if(Waypoint!=INDEX_NONE&&(!Buildings.IsValidIndex(Waypoint)||Buildings[Waypoint].bVacant))Waypoint=INDEX_NONE;
    UE_LOG(LogTemp,Display,TEXT("BUILDING_LAYOUT seed=%d lots=%d randomizable=%d changed=%d vacant=%d roadRejected=%d"),Seed,Lots.Num(),Order.Num(),RandomizedLots,VacantLots,RoadRejected);
}
    // AI 끝


float UAbyssExplorationComponent::RevealRadius() const
{
    return BaseRadius;
}

bool UAbyssExplorationComponent::IsRevealed(const FVector& At) const
{
    if(GridSize<=0)return true;
    const int32 X=FMath::FloorToInt((At.X+HalfExtent)/CellSize),Y=FMath::FloorToInt((At.Y+HalfExtent)/CellSize);
    return X>=0&&Y>=0&&X<GridSize&&Y<GridSize&&Revealed[X+Y*GridSize];
}

float UAbyssExplorationComponent::ExploredRatio() const{
    return GridSize>0?float(RevealedCount)/(GridSize*GridSize):0.f;
}

void UAbyssExplorationComponent::Reveal(const FVector& At,float Radius)
{
    const int32 CX=FMath::FloorToInt((At.X+HalfExtent)/CellSize),CY=FMath::FloorToInt((At.Y+HalfExtent)/CellSize),N=FMath::CeilToInt(Radius/CellSize);
   
    for(int32 Y=FMath::Max(0,CY-N); Y<=FMath::Min(GridSize-1,CY+N); ++Y)
        for(int32 X=FMath::Max(0,CX-N); X<=FMath::Min(GridSize-1,CX+N); ++X)
        {
            if(FMath::Square(X-CX)+FMath::Square(Y-CY)>N*N) continue;

            const int32 I=X+Y*GridSize;if(Revealed[I]) continue;
            Revealed[I] = true; ++RevealedCount; bFogDirty=true;
            // 텍스처는 위가 북(+Y), 오른쪽이 동(+X).
            FogPixels[X+(GridSize-1-Y)*GridSize].A=0;
        }
}

void UAbyssExplorationComponent::RefreshFogTexture()
{
    if(!FogTexture||!bFogDirty||FogPixels.IsEmpty()) return;
    bFogDirty=false;
    const int32 Bytes=FogPixels.Num()*sizeof(FColor);
    uint8* Copy=new uint8[Bytes];FMemory::Memcpy(Copy,FogPixels.GetData(),Bytes);
    auto* Region=new FUpdateTextureRegion2D(0,0,0,0,GridSize,GridSize);
    FogTexture->UpdateTextureRegions(0,1,Region,GridSize*sizeof(FColor),sizeof(FColor),Copy,[](uint8* Data,const FUpdateTextureRegion2D* Regions){delete[] Data;delete Regions;});
}

void UAbyssExplorationComponent::Advance(float Dt)
{
    auto* G=Game();const APawn* P=UGameplayStatics::GetPlayerPawn(this,0);
    if(!G||!P||GridSize<=0) return;
    if(bMapOpen&&!G->IsFreePlay())bMapOpen=false;
    RevealClock-=Dt;
    TextureClock-=Dt;

    if(RevealClock<=0)
    {
        RevealClock=.2f;
        const float Radius=RevealRadius();
        const FVector At=P->GetActorLocation();
        Reveal(At,Radius);
        
        for(int32 I=0; I<Buildings.Num(); ++I)
        {
            auto& B=Buildings[I];if(B.bDiscovered||B.bVacant||!IsRevealed(B.Location)) continue;
            B.bDiscovered=true;
            if(B.bEnterable&&!B.bAlwaysKnown)G->Notify(TEXT("건물 발견 · [M] 지도에서 확인하세요."),TEXT("info"),15);
        }

        const auto Target=WaypointLocation();

        if(!bMapOpen&&Target&&FVector::DistSquared2D(At,*Target)<FMath::Square(CoordinateWaypoint?200.f:900.f))
        {
            G->Notify(TEXT("웨이포인트 도착"));
            ClearWaypoint();
        }
    }
    if(TextureClock<=0)
    {
        TextureClock=.25f;RefreshFogTexture();
    }
}

TArray<int32> UAbyssExplorationComponent::KnownBuildings() const
{
    TArray<int32> Result;
    const APawn* P=UGameplayStatics::GetPlayerPawn(this,0);
    for(int32 I=0; I<Buildings.Num(); ++I)
       if((Buildings[I].bDiscovered||Buildings[I].bAlwaysKnown)&&!Buildings[I].bVacant)Result.Add(I);

    if(P){const FVector At=P->GetActorLocation(); Result.Sort([&](int32 A,int32 B)
        {
            return FVector::DistSquared2D(Buildings[A].Location,At)<FVector::DistSquared2D(Buildings[B].Location,At);
         });
        }
        
    return Result;
}

TOptional<FVector> UAbyssExplorationComponent::WaypointLocation() const
{
    if(Buildings.IsValidIndex(Waypoint)) return Buildings[Waypoint].Location;

    return CoordinateWaypoint;
}

FString UAbyssExplorationComponent::WaypointName() const
{
    if(Buildings.IsValidIndex(Waypoint)) return Buildings[Waypoint].Name;
    return CoordinateWaypoint?TEXT("지정 좌표"):TEXT("");
}

void UAbyssExplorationComponent::ClearWaypoint()
{
    Waypoint=Selected=INDEX_NONE;
    CoordinateWaypoint.Reset();
}

void UAbyssExplorationComponent::SelectBuilding(int32 Index)
{
    if(!bMapOpen||!Buildings.IsValidIndex(Index)) return;

    const auto& B=Buildings[Index];

    if(B.bVacant||!(B.bDiscovered||B.bAlwaysKnown)) return;
    CoordinateWaypoint.Reset();
    Waypoint=Selected=Index;

}

void UAbyssExplorationComponent::SelectMapPoint(const FVector2D& UV)
{
    if(!bMapOpen||!(UV.X>=0&&UV.X<=1&&UV.Y>=0&&UV.Y<=1)) return; 

    const FVector At((2*UV.X-1)*HalfExtent,(1-2*UV.Y)*HalfExtent,0);

    double Best=FMath::Square(HalfExtent*.034); // 약 10px: 작은 건물 표식도 클릭하기 쉽게 한다.
    int32 Hit=INDEX_NONE;

    for(int32 I=0; I<Buildings.Num(); ++I)
    {
        const auto& B=Buildings[I];
        if(B.bVacant||!(B.bDiscovered||B.bAlwaysKnown)) continue;

        const double Distance=FVector::DistSquared2D(At,B.Location);

        if(Distance<Best){
            Best=Distance;Hit=I;
        }
    }

    if(Hit!=INDEX_NONE){
        SelectBuilding(Hit);return;
    }


    Waypoint=Selected=INDEX_NONE;
    CoordinateWaypoint=At;
}
 

// AI 시작
TSharedRef<FJsonObject> UAbyssExplorationComponent::ToJson() const
{
    auto O=MakeShared<FJsonObject>();
    O->SetNumberField(TEXT("seed"),LayoutSeed);O->SetNumberField(TEXT("grid"),GridSize);O->SetNumberField(TEXT("waypoint"),Waypoint);
    if(CoordinateWaypoint)
    {
        O->SetNumberField(TEXT("waypointX"),CoordinateWaypoint->X);
        O->SetNumberField(TEXT("waypointY"),CoordinateWaypoint->Y);
    }
    TArray<uint8> Bits;Bits.Init(0,(Revealed.Num()+7)/8);
    for(int32 I=0;I<Revealed.Num();++I)if(Revealed[I])Bits[I>>3]|=1<<(I&7);
    O->SetStringField(TEXT("explored"),FBase64::Encode(Bits));
    TArray<TSharedPtr<FJsonValue>> Found;
    for(int32 I=0;I<Buildings.Num();++I)if(Buildings[I].bDiscovered)Found.Add(MakeShared<FJsonValueNumber>(I));
    O->SetArrayField(TEXT("found"),Found);
    return O;
}

bool UAbyssExplorationComponent::Restore(const TSharedPtr<FJsonObject>& O)
{
    if(!O||GridSize<=0)return false;
    double Seed=0,Grid=0,Way=-1;FString Explored;const TArray<TSharedPtr<FJsonValue>>* Found=nullptr;
    if(!O->TryGetNumberField(TEXT("seed"),Seed)||!O->TryGetNumberField(TEXT("grid"),Grid)||!O->TryGetStringField(TEXT("explored"),Explored)||!O->TryGetArrayField(TEXT("found"),Found)||!FMath::IsFinite(Seed)||Seed<MIN_int32||Seed>MAX_int32)return false;
    O->TryGetNumberField(TEXT("waypoint"),Way);
    ApplyBuildingLayout(int32(Seed));
    if(int32(Grid)==GridSize)
    {
        TArray<uint8> Bits;
        if(FBase64::Decode(Explored,Bits)&&Bits.Num()==(Revealed.Num()+7)/8)
        {
            Revealed.Init(false,GridSize*GridSize);RevealedCount=0;FogPixels.Init(FColor(2,9,14,236),GridSize*GridSize);
            for(int32 I=0;I<Revealed.Num();++I)if(Bits[I>>3]&(1<<(I&7)))
            {
                Revealed[I]=true;++RevealedCount;FogPixels[(I%GridSize)+(GridSize-1-I/GridSize)*GridSize].A=0;
            }
            bFogDirty=true;
        }
    }
    for(auto& B:Buildings)B.bDiscovered=false;
    for(const auto& V:*Found){double I;if(V->TryGetNumber(I)&&Buildings.IsValidIndex(int32(I)))Buildings[int32(I)].bDiscovered=true;}
    ClearWaypoint();
    if(Way>=0&&Way<Buildings.Num()&&Way==FMath::FloorToDouble(Way)&&!Buildings[int32(Way)].bVacant)
        Waypoint=Selected=int32(Way);
    double X,Y;
    if(Waypoint==INDEX_NONE&&O->TryGetNumberField(TEXT("waypointX"),X)&&O->TryGetNumberField(TEXT("waypointY"),Y)
        &&FMath::Abs(X)<=HalfExtent&&FMath::Abs(Y)<=HalfExtent)
        CoordinateWaypoint=FVector(X,Y,0);
    bMapOpen=false;return true;
}
// AI 끝

