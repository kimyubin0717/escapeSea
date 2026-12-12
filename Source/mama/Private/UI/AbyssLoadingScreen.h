// 역할 — 언리얼 시작 시 로딩 화면을 만든다.

#pragma once
#include "CoreMinimal.h"
class SWidget;
namespace AbyssLoading
{
    TSharedRef<SWidget> MakeScreen(const FText& Status);
}

