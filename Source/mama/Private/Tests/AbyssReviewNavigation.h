// [AI: ChatGPT] 시작 - 검수 이동의 공용 출입구 경유점
#pragma once
#include "CoreMinimal.h"
class AActor;
void BuildReviewWaypoints(AActor* Player,const FVector& Target,TArray<FVector>& Out);
bool FindRoutePath(AActor* Player,const FVector& From,const FVector& Target,TArray<FVector>& Out);
bool ReviewSegmentClear(AActor* Player,const FVector& From,const FVector& To);
// [AI] 끝
