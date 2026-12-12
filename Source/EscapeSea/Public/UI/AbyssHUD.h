#pragma once
// 역할 — 언리얼에서 지도와 게임 HUD를 그린다.
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "AbyssHUD.generated.h"

UCLASS()
class ESCAPESEA_API AAbyssHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
    void ClickWorldMap() const;
};
