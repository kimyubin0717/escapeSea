#pragma once
// 역할 — 몬스터 순찰·감지와 애니메이션 상태 자료형을 선언한다.
#include "CoreMinimal.h"
#include "AbyssHunterTypes.generated.h"

class AActor;
class UPointLightComponent;
class UAnimSequence;
class ULightComponent;

struct FAbyssCavePatrol
{
    FVector Goal=FVector::ZeroVector;
    float Refresh=0;
};

struct FAbyssStreetLightInterest
{
    TWeakObjectPtr<ULightComponent> Light;
    float Until=0,NextCheck=0;
};

USTRUCT()
struct FAbyssCreatureAnimation
{
    GENERATED_BODY()

    UPROPERTY() TObjectPtr<UAnimSequence> Movement;
    UPROPERTY() TObjectPtr<UAnimSequence> Idle;
    UPROPERTY() TObjectPtr<UAnimSequence> Search;
    UPROPERTY() TObjectPtr<UAnimSequence> Attack;
    float AttackEnds = 0.f;
};

USTRUCT()
struct FAbyssHunter
{
    GENERATED_BODY()
    UPROPERTY() TObjectPtr<AActor> Actor;
    UPROPERTY() TObjectPtr<UPointLightComponent> Light;
    float Memory=0;
    FVector LastKnown=FVector::ZeroVector;
    int32 PatrolIndex=0;
};

