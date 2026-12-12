#pragma once
// 역할 — 키보드·마우스 입력을 잠수부와 게임 UI에 전달한다.
#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "AbyssController.generated.h"

class UAbyssUIComponent;

UCLASS()
class ESCAPESEA_API AAbyssController : public APlayerController
{
    GENERATED_BODY()
public:
    AAbyssController();
    virtual void OnPossess(APawn* InPawn) override;
    virtual void BeginPlay() override;
    virtual void PlayerTick(float DeltaSeconds) override;
    UPROPERTY() TObjectPtr<UAbyssUIComponent> GameUI;
};
