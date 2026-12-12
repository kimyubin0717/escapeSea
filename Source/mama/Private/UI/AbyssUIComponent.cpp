// 역할 — 언리얼의 브라우저 UI와 입력 연결을 관리한다.
#include "UI/AbyssUIComponent.h"
#include "World/AbyssExplorationComponent.h"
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
// AI 시작
#include "UI/AbyssLoadingScreen.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"
#include "Styling/CoreStyle.h"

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
        // 인벤토리·메뉴·HUD이 열린 동안 ESC·TAB은 포커스를 기다리지 않고 바로 처리.
        if(!Key.IsRepeat()&&UI.IsValid()&&UI->ForwardUIKey(Key.GetKey()))return true;
        if(Key.GetKey()!=EKeys::F||Key.IsRepeat()||!UI.IsValid())return false;
        auto* G=Cast<AAbyssGameMode>(UGameplayStatics::GetGameMode(UI.Get()));
        if(!G||G->GetEscapePhase()!=4||G->IsMenuOpen()||G->bAdminOpen||G->IsEnded())return false;
        UI->HandleAction(TEXT("escape_start"));return true;
    }
};
FString EncodeUIMessage(const TSharedRef<FJsonObject>& O){FString S;FJsonSerializer::Serialize(O,TJsonWriterFactory<>::Create(&S));return S;}
// SWebBrowser는 받은 포커스를 안쪽 화면에 넘기지 않는다. 실제 키를 받는 SWebBrowserView를 찾는다.
TSharedPtr<SWidget> FindBrowserView(const TSharedRef<SWidget>& Widget)
{
    if(Widget->GetType()==TEXT("SWebBrowserView"))return Widget;
    FChildren* Children=Widget->GetChildren();
    for(int32 I=0;Children&&I<Children->Num();++I)
        if(const TSharedPtr<SWidget> Found=FindBrowserView(Children->GetChildAt(I)))return Found;
    return nullptr;
}
void FocusBrowser(const TSharedRef<SWidget>& Browser)
{
    const TSharedPtr<SWidget> View=FindBrowserView(Browser);
    FSlateApplication::Get().SetKeyboardFocus(View.IsValid()?View:Browser.ToSharedPtr());
}
TSharedPtr<FJsonObject> DecodeUIMessage(const FString& S){TSharedPtr<FJsonObject> O;FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(S),O);return O;}
}
UAbyssUIComponent::UAbyssUIComponent(){PrimaryComponentTick.bCanEverTick=true;PrimaryComponentTick.bTickEvenWhenPaused=true;}
AAbyssGameMode* UAbyssUIComponent::Game() const {return Cast<AAbyssGameMode>(UGameplayStatics::GetGameMode(this));}
void UAbyssUIComponent::BeginPlay()
{
    Super::BeginPlay();
    if(IsRunningCommandlet() || FParse::Param(FCommandLine::Get(),TEXT("nullrhi")))return;
    if(!GEngine || !GEngine->GameViewport)return;

    UILoadBeganAt=FPlatformTime::Seconds();
    if(FSlateApplication::IsInitialized()){DepartureInput=MakeShared<FDepartureInput>(this);FSlateApplication::Get().RegisterInputPreProcessor(DepartureInput,0);}
    FString Path=FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir()/TEXT("UI/index.html"));
    Path.ReplaceInline(TEXT("\\"),TEXT("/"));Path.ReplaceInline(TEXT(" "),TEXT("%20"));
    Browser=SNew(SWebBrowser).InitialURL(TEXT("file:///")+Path+TEXT("?runtime=1")+(FParse::Param(FCommandLine::Get(),TEXT("AbyssPickupReview"))?TEXT("&qtecheck=1"):TEXT("")))
        .ShowControls(false).ShowAddressBar(false).ShowInitialThrobber(false)
        .SupportsTransparency(true).BackgroundColor(FColor::Transparent).BrowserFrameRate(30)
        .OnLoadError_Lambda([this](){bLoadFailed=true;})
// AI 끝
        .OnBeforePopup_Lambda([](FString,FString){return true;})
        .OnConsoleMessage_Lambda([this](const FString& Message,const FString&,int32,EWebBrowserConsoleLogSeverity)
        {
            if(Message==TEXT("ABYSS_UI_READY"))
            {
                bReady=true;UE_LOG(LogTemp,Display,TEXT("ABYSS_UI_CONNECTED: HTML menu, HUD, inventory and runtime bridge ready"));SendState();return;
            }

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
            const FString Prefix=TEXT("ABYSS_ACTION:");
            if(Message.StartsWith(Prefix))
            {
                const auto O=DecodeUIMessage(Message.Mid(Prefix.Len()));FString Action,Payload;
                if(O && O->TryGetStringField(TEXT("action"),Action)){O->TryGetStringField(TEXT("payload"),Payload);HandleAction(Action,Payload);}
            }
            else if(Message.StartsWith(TEXT("ABYSS_UI_CHECK:")))UE_LOG(LogTemp,Display,TEXT("%s"),*Message);
        });
    // AI 시작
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
    // AI 끝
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
    if(!G||(Tab&&G->IsMenuOpen()))return false; // 메뉴 안 TAB은 브라우저 기본 동작(버튼 이동) 유지
    // 웹 페이지의 기존 keydown 처리(game-ui.js·escape-map.js·admin.js·ending.js)를 그대로 태운다.
    Browser->ExecuteJavascript(FString::Printf(TEXT("document.dispatchEvent(new KeyboardEvent('keydown',{key:'%s',bubbles:true,cancelable:true}))"),Esc?TEXT("Escape"):TEXT("Tab")));
    return true;
}
void UAbyssUIComponent::TickComponent(float Dt,ELevelTick TickType,FActorComponentTickFunction* ThisTick)
{
    Super::TickComponent(Dt,TickType,ThisTick);
    auto G=Game();if(!G)return;
    // AI 시작
    if(!bPresented && FPlatformTime::Seconds()-UILoadBeganAt>30)bLoadFailed=true;
    // AI 끝
    if(Browser.IsValid())
    {
        // AI 시작
        const bool Interactive=G->bAdminOpen || G->Exploration->bMapOpen || !G->IsFreePlay();
        // AI 끝
        if(Interactive!=bInteractive || !bReady)
        {
            bInteractive=Interactive;Browser->SetVisibility(Interactive ? EVisibility::Visible : EVisibility::HitTestInvisible);
            if(FSlateApplication::IsInitialized())
            {
                // AI 시작
                if(Interactive)FocusBrowser(Browser.ToSharedRef());
                // AI 끝
                else FSlateApplication::Get().SetAllUserFocusToGameViewport();
            }
            SyncClock=1.f; // 열고 닫은 직후 화면을 다음 프레임에 바로 갱신
        }
        // 보이게 바뀐 같은 프레임에는 포커스가 안 잡힐 수 있어, 놓친 동안 계속 다시 맞춘다(클릭 없이 키 입력).
        // AI 시작
        else if(Interactive&&FSlateApplication::IsInitialized()&&!Browser->HasFocusedDescendants())
            FocusBrowser(Browser.ToSharedRef());
        // AI 끝
        // AI 시작
        const float SyncInterval=G->GetSalvageSite()!=INDEX_NONE ? 1.f/30.f : .1f;
        SyncClock+=Dt;if(SyncClock>=SyncInterval){SyncClock=0;SendState();}
        // AI 끝
    }
    SaveClock+=Dt;if(SaveClock>=5){SaveClock=0;SaveRun();}
}
#include "Save/AbyssSaveService.h"
bool UAbyssUIComponent::HasSave() const {RefreshSaveInfo();return AutoSaveInfo->GetBoolField(TEXT("available"));}
bool UAbyssUIComponent::SaveRun() {const bool Saved=FAbyssSaveService::SaveRun(this);if(Saved)SaveInfoReadAt=-100;return Saved;}
bool UAbyssUIComponent::LoadRun() { return FAbyssSaveService::LoadRun(this); }
// AI 시작
bool UAbyssUIComponent::HasCheckpoint() const {RefreshSaveInfo();return CheckpointSaveInfo->GetBoolField(TEXT("available"));}
bool UAbyssUIComponent::LoadCheckpoint() {return FAbyssSaveService::LoadRun(this,true);}
void UAbyssUIComponent::RetryLoadingUI()
{
    bReady=false;bPresented=false;bLoadFailed=false;bInteractive=false;UILoadBeganAt=FPlatformTime::Seconds();
    LastStatePayload.Reset();
    if(auto* G=Game())G->bStartupUIReady=false;
    if(LoadingCover)LoadingCover->SetVisibility(EVisibility::Visible);
    if(Browser)Browser->Reload();
}
void UAbyssUIComponent::RefreshSaveInfo() const
{
    const double Now=FPlatformTime::Seconds();if(AutoSaveInfo && CheckpointSaveInfo && Now-SaveInfoReadAt<1)return;
    if(AutoSaveInfo && CheckpointSaveInfo && Game() && !Game()->IsMenuOpen() && !Game()->IsEnded())return;
    SaveInfoReadAt=Now;AutoSaveInfo=FAbyssSaveService::ReadSummary(this);CheckpointSaveInfo=FAbyssSaveService::ReadSummary(this,true);
    SaveHistory=FAbyssSaveService::ReadHistory(this);
}
// AI 끝
