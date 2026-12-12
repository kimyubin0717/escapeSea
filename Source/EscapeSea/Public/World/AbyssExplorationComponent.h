

#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AbyssExplorationComponent.generated.h"

class AAbyssGameMode;
class UTexture2D;
class UStaticMesh;
class UStaticMeshComponent;
class FJsonObject;


enum class EAbyssMapIcon : uint8 { RepairBay, Refuge, Cave, Landmark, Flooded, House, Warehouse, Vacant, Shop };

struct FAbyssMapBuilding
{
    FString Name;
    FVector Location=FVector::ZeroVector;
    EAbyssMapIcon Icon=EAbyssMapIcon::Flooded;
    bool bDiscovered=false;
    bool bAlwaysKnown=false;
    bool bEnterable=false;
    int32 Lot=INDEX_NONE;
    bool bVacant=false;
};


struct FAbyssBuildingLot
{
    TWeakObjectPtr<AActor> Actor;
    TWeakObjectPtr<UStaticMeshComponent> Mesh;
    UStaticMesh* Original=nullptr;
    FTransform OriginalTransform;
    FVector Center=FVector::ZeroVector;
    FVector2D LocalExtent=FVector2D::ZeroVector;
    float Yaw=0,BottomZ=0;
    int32 District=0;
    bool bCanVacate=false;
    bool bChanged=false;
};

UCLASS()
class ESCAPESEA_API UAbyssExplorationComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UAbyssExplorationComponent();
    static constexpr float CellSize=250.f;
    static constexpr float BaseRadius=5000.f;
    static constexpr float VacancyRate=.18f;
    static constexpr float DistrictKeep=.7f;
    static constexpr float RoadMargin=150.f;

    void InitializeMap();
    void Advance(float Dt);
    void ApplyBuildingLayout(int32 Seed);
    float RevealRadius() const;
    bool IsRevealed(const FVector& At) const;
    float ExploredRatio() const;
    void ToggleMap(){bMapOpen=!bMapOpen;}
    void SelectMapPoint(const FVector2D& UV);
    void SelectBuilding(int32 Index);
    void ClearWaypoint();
    TOptional<FVector> WaypointLocation() const;
    FString WaypointName() const;
    TArray<int32> KnownBuildings() const;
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
    TOptional<FVector> CoordinateWaypoint;
    AAbyssGameMode* Game() const;
    void Reveal(const FVector& At,float Radius);
    void RefreshFogTexture();
    void CollectBuildings();
    TArray<FColor> FogPixels;
    bool bFogDirty=true;
    float RevealClock=0,TextureClock=0;
};
