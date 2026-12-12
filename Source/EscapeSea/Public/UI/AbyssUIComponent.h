// AI 시작
// 역할 — 언리얼의 브라우저 UI와 입력 연결을 관리한다.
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
class ESCAPESEA_API UAbyssUIComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UAbyssUIComponent();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void TickComponent(float Dt,ELevelTick TickType,FActorComponentTickFunction* ThisTick) override;
    void HandleAction(const FString& Action,const FString& Payload=TEXT(""));
    bool IsConnected() const { return bReady; }
    /** UI가 열린 동안 ESC·TAB을 브라우저 포커스와 무관하게 HTML UI 키 처리로 바로 전달한다. */
    bool ForwardUIKey(const struct FKey& Key);
    void SendState();
    bool SaveRun();
    bool LoadRun();
    bool HasSave() const;
    bool HasCheckpoint() const;
    bool LoadCheckpoint();
private:
    UPROPERTY(Transient)
    TObjectPtr<class USoundMix> EffectsMix;
    TSharedPtr<class IInputProcessor> DepartureInput;
    TSharedPtr<SWebBrowser> Browser;
    TSharedPtr<SWidget> ViewportWidget;
    TSharedPtr<SWidget> LoadingCover;
    bool bPresented=false,bLoadFailed=false;
    double UILoadBeganAt=0;
    void RetryLoadingUI();
    void RefreshSaveInfo() const;
    mutable TSharedPtr<FJsonObject> AutoSaveInfo,CheckpointSaveInfo;
    mutable TArray<TSharedPtr<class FJsonValue>> SaveHistory;
    mutable double SaveInfoReadAt=-100;
    bool bReady=false,bInteractive=false;
    float SyncClock=0,SaveClock=0;
    FString LastStatePayload;
    AAbyssGameMode* Game() const;
};
// AI 끝
