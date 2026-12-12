// AI 시작
#pragma once
// 역할 — 언리얼 게임 모드를 가져오는 공용 조회 함수를 제공한다.
#include "Game/AbyssGameMode.h"
#include "Kismet/GameplayStatics.h"

namespace Abyss {
inline AAbyssGameMode* Game(const UObject* Context) { return Cast<AAbyssGameMode>(UGameplayStatics::GetGameMode(Context)); }
}
// AI 끝
