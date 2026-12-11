#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AbyssUIComponent.generated.h"
class SWebBrowser;
class SWidget;
class AAbyssGameMode;
class FJsonObject;

/** Hosts the same HTML used by the preview and synchronizes it with the real game. */
UCLASS()
class MAMA_API UAbyssUIComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UAbyssUIComponent();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void TickComponent(float Dt,ELevelTick TickType,FActorComponentTickFunction* ThisTick) override;
    void HandleAction(const FString& Action,const FString& Payload=TEXT(""));
    bool IsConnected() const { return bReady; }
    /** ST-060 UI가 열린 동안 ESC·TAB을 브라우저 포커스와 무관하게 HTML UI 키 처리로 바로 전달한다. */
    bool ForwardUIKey(const struct FKey& Key);
    void SendState();
    bool SaveRun();
    bool LoadRun();
    bool HasSave() const;
// [AI: ChatGPT] 시작 - 시작 로딩·잠수함 중간 저장 구현
    bool HasCheckpoint() const;
    bool LoadCheckpoint();
// [AI] 끝
private:
    UPROPERTY(Transient)
    TObjectPtr<class USoundMix> EffectsMix;
    TSharedPtr<class IInputProcessor> DepartureInput;
    TSharedPtr<SWebBrowser> Browser;
    TSharedPtr<SWidget> ViewportWidget;
// [AI: ChatGPT] 시작 - 시작 로딩·잠수함 중간 저장 구현
    TSharedPtr<SWidget> LoadingCover;
    bool bPresented=false,bLoadFailed=false;
    double UILoadBeganAt=0;
    void RetryLoadingUI();
// [AI: ChatGPT] 시작 - 플레이 편의·튜토리얼·일시정지 UI 구현
    void RefreshSaveInfo() const;
    mutable TSharedPtr<FJsonObject> AutoSaveInfo,CheckpointSaveInfo;
    mutable TArray<TSharedPtr<class FJsonValue>> SaveHistory;
    mutable double SaveInfoReadAt=-100;
// [AI] 끝
// [AI] 끝
    bool bReady=false,bInteractive=false;
    float SyncClock=0,SaveClock=0;
// [AI: ChatGPT] 시작 - UI 상태 전송 경량화
    FString LastStatePayload;
// [AI] 끝
    AAbyssGameMode* Game() const;
};
