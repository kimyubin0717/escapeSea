// ST-059 탐험 지도: 레이더 안개(Fog of War)·건물 발견·웨이포인트·배경 건물 시드 배치.
#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AbyssExplorationComponent.generated.h"

class AAbyssGameMode;
class UTexture2D;
class UStaticMesh;
class UStaticMeshComponent;
class FJsonObject;

// 지도 아이콘 종류. 저장에는 쓰지 않는다(표시 전용).
enum class EAbyssMapIcon : uint8 { RepairBay, Refuge, Cave, Landmark, Flooded, House, Warehouse, Vacant, Shop };

struct FAbyssMapBuilding
{
    FString Name;
    FVector Location=FVector::ZeroVector;
    EAbyssMapIcon Icon=EAbyssMapIcon::Flooded;
    bool bDiscovered=false;
    bool bAlwaysKnown=false;   // 정비소·탑승구처럼 처음부터 지도에 있는 곳
    bool bEnterable=false;
    int32 Lot=INDEX_NONE;      // 배경 건물 부지 번호
    bool bVacant=false;        // 이번 배치에서 빈 부지(지도에서 숨김)
};

// 들어갈 수 없는 배경 건물 부지. 맵에 저작된 블록 하나가 부지 하나다.
struct FAbyssBuildingLot
{
    TWeakObjectPtr<AActor> Actor;
    TWeakObjectPtr<UStaticMeshComponent> Mesh;
    UStaticMesh* Original=nullptr;      // MeshPool이 참조를 붙잡는다
    FTransform OriginalTransform;
    FVector Center=FVector::ZeroVector; // 부지 바닥 중심(월드)
    FVector2D LocalExtent=FVector2D::ZeroVector; // 부지 자체 축 기준 반폭(원래 건물 기준)
    float Yaw=0,BottomZ=0;
    int32 District=0;
    bool bCanVacate=false;
    bool bChanged=false;
};

UCLASS()
class MAMA_API UAbyssExplorationComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UAbyssExplorationComponent();
    static constexpr float CellSize=250.f;          // 안개 칸 2.5m
    static constexpr float BaseRadius=5000.f;       // 기본 레이더 50m
    static constexpr float DroneRadius=10000.f;     // 드론 '레이더 확장' 100m
    static constexpr float VacancyRate=.18f;        // 빈 부지 비율 상한
    static constexpr float DistrictKeep=.7f;        // 구역마다 최소 70%는 건물 유지
    static constexpr float RoadMargin=150.f;        // 도로와 1.5m 이상 띄움

    void InitializeMap();
    void Advance(float Dt);
    void ApplyBuildingLayout(int32 Seed);
    float RevealRadius() const;
    bool IsRevealed(const FVector& At) const;
    float ExploredRatio() const;
    void ToggleMap();
    void MoveSelection(int32 Delta);
    void ToggleWaypointOnSelection();
    void ClearWaypoint(){Waypoint=INDEX_NONE;}
    TArray<int32> KnownBuildings() const;   // 지도에 보이는 건물(거리순)
    static bool FootprintHitsRoad(const FVector& Center,const FVector2D& Extent,float Yaw,float Margin);
    static FString IconName(EAbyssMapIcon Icon);
    TSharedRef<FJsonObject> ToJson() const;
    bool Restore(const TSharedPtr<FJsonObject>& Json);

    TArray<FAbyssMapBuilding> Buildings;
    TArray<FAbyssBuildingLot> Lots;
    UPROPERTY() TArray<TObjectPtr<UStaticMesh>> MeshPool;
    UPROPERTY() TObjectPtr<UTexture2D> FogTexture;
    int32 GridSize=0;
    float HalfExtent=24000.f;
    TBitArray<> Revealed;
    int32 RevealedCount=0;
    int32 LayoutSeed=0;
    int32 Waypoint=INDEX_NONE,Selected=INDEX_NONE;
    bool bMapOpen=false;
    int32 RandomizedLots=0,VacantLots=0,RoadRejected=0;
private:
    AAbyssGameMode* Game() const;
    void Reveal(const FVector& At,float Radius);
    void RefreshFogTexture();
    void CollectBuildings();
    TArray<FColor> FogPixels;
    bool bFogDirty=true;
    float RevealClock=0,TextureClock=0;
};
