#include "UI/AbyssUIComponent.h"
// [AI: ChatGPT] 시작 - 탐사 보조 드론 기능 구현
#include "Drone/AbyssDroneComponent.h"
// [AI] 끝
#include "Game/AbyssGameMode.h"
#include "Inventory/AbyssInventoryComponent.h"
#include "SWebBrowser.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Application/IInputProcessor.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HAL/FileManager.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "UnrealClient.h"
#include "Sound/SoundMix.h"
// [AI: ChatGPT] 시작 - 시작 로딩·잠수함 중간 저장 구현
#include "UI/AbyssLoadingScreen.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"
#include "Styling/CoreStyle.h"
// [AI] 끝

namespace
{
// Receive departure before CEF focus/state handoff, including the first frame after boarding.
class FDepartureInput final : public IInputProcessor
{
    TWeakObjectPtr<UAbyssUIComponent> UI;
public:
    explicit FDepartureInput(UAbyssUIComponent* InUI):UI(InUI){}
    void Tick(float,FSlateApplication&,TSharedRef<ICursor>) override {}
    bool HandleKeyDownEvent(FSlateApplication&,const FKeyEvent& Key) override
    {
        // ST-060 인벤토리·메뉴·드론 선택이 열린 동안 ESC·TAB은 포커스를 기다리지 않고 바로 처리.
        if(!Key.IsRepeat()&&UI.IsValid()&&UI->ForwardUIKey(Key.GetKey()))return true;
        if(Key.GetKey()!=EKeys::F||Key.IsRepeat()||!UI.IsValid())return false;
        auto* G=Cast<AAbyssGameMode>(UGameplayStatics::GetGameMode(UI.Get()));
        if(!G||G->EscapePhase!=4||G->bMenu||G->bAdminOpen||G->bEnded)return false;
        UI->HandleAction(TEXT("escape_start"));return true;
    }
};
FString EncodeUIMessage(const TSharedRef<FJsonObject>& O){FString S;FJsonSerializer::Serialize(O,TJsonWriterFactory<>::Create(&S));return S;}
TSharedPtr<FJsonObject> DecodeUIMessage(const FString& S){TSharedPtr<FJsonObject> O;FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(S),O);return O;}
}
UAbyssUIComponent::UAbyssUIComponent(){PrimaryComponentTick.bCanEverTick=true;PrimaryComponentTick.bTickEvenWhenPaused=true;}
AAbyssGameMode* UAbyssUIComponent::Game() const {return Cast<AAbyssGameMode>(UGameplayStatics::GetGameMode(this));}
void UAbyssUIComponent::BeginPlay()
{
    Super::BeginPlay();
    if(IsRunningCommandlet() || FParse::Param(FCommandLine::Get(),TEXT("nullrhi")))return;
    if(!GEngine || !GEngine->GameViewport)return;
// [AI: ChatGPT] 시작 - 시작 로딩·잠수함 중간 저장 구현
    UILoadBeganAt=FPlatformTime::Seconds();
    if(FSlateApplication::IsInitialized()){DepartureInput=MakeShared<FDepartureInput>(this);FSlateApplication::Get().RegisterInputPreProcessor(DepartureInput,0);}
// [AI] 끝
    FString Path=FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir()/TEXT("UI/index.html"));
    Path.ReplaceInline(TEXT("\\"),TEXT("/"));Path.ReplaceInline(TEXT(" "),TEXT("%20"));
    // [AI: ChatGPT] 시작 - QTE 실제 브라우저 배치 검수 플래그
    Browser=SNew(SWebBrowser).InitialURL(TEXT("file:///")+Path+TEXT("?runtime=1")+(FParse::Param(FCommandLine::Get(),TEXT("AbyssPickupReview"))?TEXT("&qtecheck=1"):TEXT("")))
    // [AI] 끝
        .ShowControls(false).ShowAddressBar(false).ShowInitialThrobber(false)
// [AI: ChatGPT] 시작 - UI 상태 전송 경량화
        .SupportsTransparency(true).BackgroundColor(FColor::Transparent).BrowserFrameRate(30)
// [AI] 끝
// [AI: ChatGPT] 시작 - 시작 로딩·잠수함 중간 저장 구현
        .OnLoadError_Lambda([this](){bLoadFailed=true;})
// [AI] 끝
        .OnBeforePopup_Lambda([](FString,FString){return true;})
        .OnConsoleMessage_Lambda([this](const FString& Message,const FString&,int32,EWebBrowserConsoleLogSeverity)
        {
            if(Message==TEXT("ABYSS_UI_READY"))
            {
                bReady=true;UE_LOG(LogTemp,Display,TEXT("ABYSS_UI_CONNECTED: HTML menu, HUD, inventory and runtime bridge ready"));SendState();return;
            }
// [AI: ChatGPT] 시작 - 시작 로딩·잠수함 중간 저장 구현
            if(Message==TEXT("ABYSS_UI_PRESENTED"))
            {
                if(auto* G=Game();G && G->bWorldReady && bReady)
                {
                    bPresented=true;G->bStartupUIReady=true;
                    if(LoadingCover)LoadingCover->SetVisibility(EVisibility::Collapsed);
                    UE_LOG(LogTemp,Display,TEXT("ABYSS_LOADING_COMPLETE: world and first UI state presented"));
                }
                return;
            }
// [AI] 끝
            const FString Prefix=TEXT("ABYSS_ACTION:");
            if(Message.StartsWith(Prefix))
            {
                const auto O=DecodeUIMessage(Message.Mid(Prefix.Len()));FString Action,Payload;
                if(O && O->TryGetStringField(TEXT("action"),Action)){O->TryGetStringField(TEXT("payload"),Payload);HandleAction(Action,Payload);}
            }
            else if(Message.StartsWith(TEXT("ABYSS_UI_CHECK:")))UE_LOG(LogTemp,Display,TEXT("%s"),*Message);
        });
// [AI: ChatGPT] 시작 - 시작 로딩·잠수함 중간 저장 구현
    LoadingCover=SNew(SOverlay)
        +SOverlay::Slot()[AbyssLoading::MakeScreen(FText::FromString(TEXT("시작 화면과 잠수 장비를 준비하는 중입니다")))]
        +SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(30)
        [SNew(SVerticalBox)
            .Visibility_Lambda([this](){return bLoadFailed ? EVisibility::Visible : EVisibility::Collapsed;})
            +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,12)
            [SNew(STextBlock).Text(FText::FromString(TEXT("화면을 준비하지 못했습니다. 다시 불러오거나 게임을 종료할 수 있습니다."))).ColorAndOpacity(FLinearColor(.9f,.7f,.6f))]
            +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
            [SNew(SHorizontalBox)
                +SHorizontalBox::Slot().AutoWidth().Padding(10)
                [SNew(SButton).Text(FText::FromString(TEXT("다시 불러오기"))).OnClicked_Lambda([this](){RetryLoadingUI();return FReply::Handled();})]
                +SHorizontalBox::Slot().AutoWidth().Padding(10)
                [SNew(SButton).Text(FText::FromString(TEXT("게임 종료"))).OnClicked_Lambda([](){FPlatformMisc::RequestExit(false);return FReply::Handled();})]
            ]
        ];
    ViewportWidget=SNew(SOverlay)+SOverlay::Slot()[Browser.ToSharedRef()]+SOverlay::Slot()[LoadingCover.ToSharedRef()];
// [AI] 끝
    GEngine->GameViewport->AddViewportWidgetContent(ViewportWidget.ToSharedRef(),100);
    UE_LOG(LogTemp,Display,TEXT("ABYSS_UI_LOADING: %s"),*Path);
}
void UAbyssUIComponent::EndPlay(const EEndPlayReason::Type Reason)
{
    if(DepartureInput.IsValid()&&FSlateApplication::IsInitialized())FSlateApplication::Get().UnregisterInputPreProcessor(DepartureInput);
    DepartureInput.Reset();
    if(Reason!=EEndPlayReason::Quit)SaveRun();
    if(EffectsMix)UGameplayStatics::PopSoundMixModifier(this,EffectsMix);
    if(GEngine && GEngine->GameViewport && ViewportWidget.IsValid())GEngine->GameViewport->RemoveViewportWidgetContent(ViewportWidget.ToSharedRef());
    Browser.Reset();ViewportWidget.Reset();LoadingCover.Reset();Super::EndPlay(Reason);
}
bool UAbyssUIComponent::ForwardUIKey(const FKey& Key)
{
    const bool Esc=Key==EKeys::Escape,Tab=Key==EKeys::Tab;
    if((!Esc&&!Tab)||!Browser.IsValid()||!bReady||!bInteractive)return false;
    const AAbyssGameMode* G=Game();
    if(!G||(Tab&&G->bMenu))return false; // 메뉴 안 TAB은 브라우저 기본 동작(버튼 이동) 유지
    // 웹 페이지의 기존 keydown 처리(app.js·drone.js·admin.js·ending.js)를 그대로 태운다.
    Browser->ExecuteJavascript(FString::Printf(TEXT("document.dispatchEvent(new KeyboardEvent('keydown',{key:'%s',bubbles:true,cancelable:true}))"),Esc?TEXT("Escape"):TEXT("Tab")));
    return true;
}
void UAbyssUIComponent::TickComponent(float Dt,ELevelTick TickType,FActorComponentTickFunction* ThisTick)
{
    Super::TickComponent(Dt,TickType,ThisTick);
    auto G=Game();if(!G)return;
// [AI: ChatGPT] 시작 - 시작 로딩·잠수함 중간 저장 구현
    if(!bPresented && FPlatformTime::Seconds()-UILoadBeganAt>30)bLoadFailed=true;
// [AI] 끝
    if(Browser.IsValid())
    {
// [AI: ChatGPT] 시작 - 탐사 보조 드론 기능 구현
        const bool Interactive=G->bAdminOpen || G->bMenu || G->bInventory || G->bEnded || G->EscapePhase>0 || G->DroneSupport->bChoiceOpen || G->DroneSupport->bAiming;
// [AI] 끝
        if(Interactive!=bInteractive || !bReady)
        {
            bInteractive=Interactive;Browser->SetVisibility(Interactive ? EVisibility::Visible : EVisibility::HitTestInvisible);
            if(FSlateApplication::IsInitialized())
            {
                if(Interactive)FSlateApplication::Get().SetKeyboardFocus(Browser);
                else FSlateApplication::Get().SetAllUserFocusToGameViewport();
            }
            SyncClock=1.f; // 열고 닫은 직후 화면을 다음 프레임에 바로 갱신
        }
        // 보이게 바뀐 같은 프레임에는 포커스가 안 잡힐 수 있어, 놓친 동안 계속 다시 맞춘다(클릭 없이 키 입력).
        else if(Interactive&&FSlateApplication::IsInitialized()&&!Browser->HasKeyboardFocus()&&!Browser->HasFocusedDescendants())
            FSlateApplication::Get().SetKeyboardFocus(Browser);
        // [AI: ChatGPT] 시작 - QTE 중에는 브라우저 프레임 속도로 실제 판정 위치 전송
        const float SyncInterval=G->SalvageSite!=INDEX_NONE ? 1.f/30.f : .1f;
        SyncClock+=Dt;if(SyncClock>=SyncInterval){SyncClock=0;SendState();}
        // [AI] 끝
    }
    SaveClock+=Dt;if(SaveClock>=5){SaveClock=0;SaveRun();}
}
#include "Save/AbyssSaveService.h"
bool UAbyssUIComponent::HasSave() const {RefreshSaveInfo();return AutoSaveInfo->GetBoolField(TEXT("available"));}
bool UAbyssUIComponent::SaveRun() {const bool Saved=FAbyssSaveService::SaveRun(this);if(Saved)SaveInfoReadAt=-100;return Saved;}
bool UAbyssUIComponent::LoadRun() { return FAbyssSaveService::LoadRun(this); }
// [AI: ChatGPT] 시작 - 시작 로딩·잠수함 중간 저장 구현
bool UAbyssUIComponent::HasCheckpoint() const {RefreshSaveInfo();return CheckpointSaveInfo->GetBoolField(TEXT("available"));}
bool UAbyssUIComponent::LoadCheckpoint() {return FAbyssSaveService::LoadRun(this,true);}
void UAbyssUIComponent::RetryLoadingUI()
{
    bReady=false;bPresented=false;bLoadFailed=false;bInteractive=false;UILoadBeganAt=FPlatformTime::Seconds();
// [AI: ChatGPT] 시작 - UI 상태 전송 경량화
    LastStatePayload.Reset();
// [AI] 끝
    if(auto* G=Game())G->bStartupUIReady=false;
    if(LoadingCover)LoadingCover->SetVisibility(EVisibility::Visible);
    if(Browser)Browser->Reload();
}
// [AI: ChatGPT] 시작 - 플레이 편의·튜토리얼·일시정지 UI 구현
void UAbyssUIComponent::RefreshSaveInfo() const
{
    const double Now=FPlatformTime::Seconds();if(AutoSaveInfo && CheckpointSaveInfo && Now-SaveInfoReadAt<1)return;
// [AI: ChatGPT] 시작 - UI 상태 전송 경량화
    if(AutoSaveInfo && CheckpointSaveInfo && Game() && !Game()->bMenu && !Game()->bEnded)return;
// [AI] 끝
    SaveInfoReadAt=Now;AutoSaveInfo=FAbyssSaveService::ReadSummary(this);CheckpointSaveInfo=FAbyssSaveService::ReadSummary(this,true);
    SaveHistory=FAbyssSaveService::ReadHistory(this);
}
// [AI] 끝
// [AI] 끝
