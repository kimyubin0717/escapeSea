#pragma once

#include "CoreMinimal.h"
#include "AbyssSite.generated.h"

class AActor;
class UStaticMeshComponent;

enum class EAbyssResourceDrop : uint8 { ReserveTank, Oxygen, Battery };

USTRUCT()
struct FAbyssSite
{
    GENERATED_BODY()
    static constexpr int32 LootCache = 9;
    static constexpr int32 Fins=10, Welder=11;
    EAbyssResourceDrop ResourceDrop = EAbyssResourceDrop::ReserveTank;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> BatteryVisual;
    int32 CacheReward=0;
    FVector CacheAnchor=FVector::ZeroVector;
    FVector Position = FVector::ZeroVector;
    FString Name;
    int32 Kind = 0; // 0-2 salvage, 3 oxygen, 4 kelp, 5-7 repair, 8 exit
    bool bUsed = false;
    bool bRoadSupply = false;
    bool bAmbushPlanned = false;
    UPROPERTY() TObjectPtr<AActor> Visual;
    UPROPERTY() TObjectPtr<AActor> LabelVisual;
    UPROPERTY() TObjectPtr<AActor> InteriorRoof;
    UPROPERTY() TObjectPtr<AActor> OpenedVisual;
    UPROPERTY() TObjectPtr<AActor> GroundFX;
    UPROPERTY() TObjectPtr<AActor> BeaconFX; // 드랍 아이템 빛기둥(멀리서도 보이게)
    UPROPERTY() TObjectPtr<class UPointLightComponent> BeaconLight;
    UPROPERTY() TObjectPtr<class UStaticMeshComponent> BeaconBeam; // 드론 아이템 탐색 중에만 보이는 빛기둥
    UPROPERTY() TObjectPtr<class UStaticMeshComponent> FloorGlow;  // 평소 바닥 밝힘(가산 발광 원판)
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Glints;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> GroundMaterial;
    bool bGoalHighlighted=false;
// [AI: ChatGPT] 시작 - 플레이 편의·튜토리얼·일시정지 UI 구현
    int8 InteractionTint=0;
// [AI] 끝
    FVector HoverOrigin=FVector::ZeroVector;
    bool bFloating=false;
};
