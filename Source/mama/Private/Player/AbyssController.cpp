// 역할 — 키보드·마우스 입력을 잠수부와 게임 UI에 전달한다.
#include "Player/AbyssController.h"
#include "World/AbyssExplorationComponent.h"
#include "Game/AbyssExperienceComponent.h"
#include "UI/AbyssUIComponent.h"
#include "UI/AbyssHUD.h"
#include "Characters/AbyssDiver.h"
#include "Game/GameModeLookup.h"
#include "Camera/CameraComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "InputCoreTypes.h"
#include "TimerManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/App.h"
#include "GameFramework/PlayerInput.h"
#include "Framework/Application/SlateApplication.h"
#include "UnrealClient.h"
#include "InputKeyEventArgs.h"
#include "Engine/Texture.h"

AAbyssController::AAbyssController()
{
    bShowMouseCursor = true;
    DefaultMouseCursor = EMouseCursor::Crosshairs;
    GameUI = CreateDefaultSubobject<UAbyssUIComponent>(TEXT("GameUI"));
}
void AAbyssController::OnPossess(APawn* InPawn)
{
    Super::OnPossess(InPawn);
    if (InPawn) SetViewTarget(InPawn);
}
void AAbyssController::BeginPlay()
{
    Super::BeginPlay();
    
    if (APawn* P=GetPawn()) SetViewTarget(P);
    FInputModeGameAndUI Mode;
    Mode.SetHideCursorDuringCapture(false);

    Mode.SetLockMouseToViewportBehavior(EMouseLockMode::LockAlways);

    SetInputMode(Mode);
}
// AI 시작
void AAbyssController::PlayerTick(float Dt)
{
    Super::PlayerTick(Dt);
    AAbyssGameMode* G = Abyss::Game(this);
    if (!G) return;
    if(!G->bStartupUIReady && !G->bSmokeTest)return;
    if(GEngine && GEngine->GameViewport)
        GEngine->GameViewport->bDisableWorldRendering=G->IsMenuOpen() && GameUI && GameUI->IsConnected();
    if(WasInputKeyJustPressed(EKeys::F8)){G->ToggleAdmin();return;}
    const bool bShowUI = G->bAdminOpen || G->Exploration->bMapOpen || !G->IsFreePlay();
    static const bool ReviewHeldInput=FParse::Param(FCommandLine::Get(),TEXT("AbyssReviewCheck"))&&FParse::Param(FCommandLine::Get(),TEXT("AbyssManualHeldInput"));
    if(ReviewHeldInput)if(auto* Diver=Cast<AAbyssDiver>(GetPawn()))
    {
        if(bShowUI||!(FApp::IsUnattended()||FApp::HasFocus())){Diver->DemoMove=FVector::ZeroVector;Diver->bDemoSprint=false;}
        else
        {
            if(WasInputKeyJustPressed(EKeys::NumPadFive))Diver->DemoMove=FVector::ZeroVector;
            const FKey Keys[]={EKeys::NumPadEight,EKeys::NumPadSix,EKeys::NumPadTwo,EKeys::NumPadFour};
            for(int32 I=0;I<4;++I)if(WasInputKeyJustPressed(Keys[I]))
                Diver->DemoMove=FRotator(0,Diver->ViewYaw+I*90,0).Vector()*100000;
            if(WasInputKeyJustPressed(EKeys::NumPadSeven))Diver->bDemoSprint=!Diver->bDemoSprint;
        }
    }
    if (bShowUI != bShowMouseCursor)
    {
        bShowMouseCursor = bShowUI;
        if (bShowUI)
        {
            FInputModeGameAndUI Mode;
            Mode.SetHideCursorDuringCapture(false);
            SetInputMode(Mode);
        }
        else
        {
            FInputModeGameOnly Mode;
            Mode.SetConsumeCaptureMouseDown(false);
            SetInputMode(Mode);
            if (FSlateApplication::IsInitialized()){
             FSlateApplication::Get().SetAllUserFocusToGameViewport();
            }
        }
    }
    if(!G->IsMenuOpen()&&!G->bAdminOpen&&!G->IsEnded()&&G->GetEscapePhase()==4&&WasInputKeyJustPressed(EKeys::F))
    {G->StartSubmarineDeparture();return;}
    if (bShowUI && GameUI && GameUI->IsConnected()) return;
    if(WasInputKeyJustPressed(EKeys::Escape) && G->IsMenuOpen() && G->IsPauseMenu()){G->ResumeFromPause();return;}
    if(WasInputKeyJustPressed(EKeys::Escape) && G->IsInventoryOpen()){G->SetInventoryOpen(false);return;}
    if(WasInputKeyJustPressed(EKeys::Escape) && G->Exploration->bMapOpen){G->Exploration->ToggleMap();return;}
    if (WasInputKeyJustPressed(EKeys::Escape) && !G->IsMenuOpen())
    {
        if (GameUI) GameUI->HandleAction(TEXT("menu"),TEXT(""));
        else G->OpenPauseMenu();
        return;
    }
    if (!G->IsMenuOpen() && !G->IsEnded() && G->GetEscapePhase()>0)
    {
        if(WasInputKeyJustPressed(EKeys::F))G->StartSubmarineDeparture();
        if(WasInputKeyJustPressed(EKeys::A)||WasInputKeyJustPressed(EKeys::Left))G->SteerEscape(-1);
        if(WasInputKeyJustPressed(EKeys::D)||WasInputKeyJustPressed(EKeys::Right))G->SteerEscape(1);
        if(WasInputKeyJustPressed(EKeys::SpaceBar))G->SkipEscapeShot();
        return;
    }
    if (WasInputKeyJustPressed(EKeys::R) && G->IsEnded())
    {
        G->RestartDive();
        return;
    }
    if (G->IsEnded() || G->IsMenuOpen()) return;
    // 탐사 지도에서 마우스는 카메라 대신 웨이포인트를 제어한다.
    if(!G->IsInventoryOpen() && WasInputKeyJustPressed(EKeys::M)){G->Exploration->ToggleMap();return;}
    if(G->Exploration->bMapOpen)
    {
        if(WasInputKeyJustPressed(EKeys::LeftMouseButton))
            if(const auto* HUD=Cast<AAbyssHUD>(GetHUD()))HUD->ClickWorldMap();
        if(WasInputKeyJustPressed(EKeys::RightMouseButton))G->Exploration->ClearWaypoint();
        return;
    }
    if(WasInputKeyJustPressed(EKeys::H)){G->Experience->SetTutorial(false);if(GameUI)GameUI->SaveRun();}
    if (WasInputKeyJustPressed(EKeys::E)) G->Interact();
    if (WasInputKeyJustPressed(EKeys::SpaceBar)) G->SubmitSalvage();
    if (WasInputKeyJustPressed(EKeys::Q)) G->UseOxygen();
    if (WasInputKeyJustPressed(EKeys::F)) G->ToggleFlashlight();
    if (WasInputKeyJustPressed(EKeys::Tab)) G->SetInventoryOpen(!G->IsInventoryOpen());
}
// AI 끝

