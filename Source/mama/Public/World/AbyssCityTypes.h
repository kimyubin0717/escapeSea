#pragma once

#include "CoreMinimal.h"
#include "AbyssCityTypes.generated.h"

class AActor;
class UStaticMeshComponent;
class UMaterialInterface;

USTRUCT()
struct FAbyssCityInterior
{
    GENERATED_BODY()
    UPROPERTY() TObjectPtr<AActor> Roof;
    UPROPERTY() TObjectPtr<AActor> UpperStorey;
    FVector Center=FVector::ZeroVector;
    FVector Extent=FVector::ZeroVector;
    bool bInside=false;
    bool bRefuge=false;
    FVector Entrance=FVector::ZeroVector;
};
