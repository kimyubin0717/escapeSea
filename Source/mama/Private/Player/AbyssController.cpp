#include "Player/AbyssController.h"
#include "World/AbyssExplorationComponent.h"
// [AI: ChatGPT] 시작 - 탐사 보조 드론 기능 구현
#include "Drone/AbyssDroneComponent.h"
// [AI] 끝
#include "Game/AbyssExperienceComponent.h"
#include "UI/AbyssUIComponent.h"
#include "Characters/AbyssDiver.h"
#include "Game/AbyssGameLookup.h"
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
#include "Kismet/GameplayStatics.h"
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
// [AI: ChatGPT] 시작 - 플레이 편의·튜토리얼·일시정지 UI 구현
void AAbyssController::PlayerTick(float Dt)
{
    Super::PlayerTick(Dt);
    AAbyssGameMode* G = Abyss::Game(this);
    if (!G) return;
// [AI: ChatGPT] 시작 - 시작 로딩·잠수함 중간 저장 구현
    if(!G->bStartupUIReady && !G->bSmokeTest)return;
// [AI] 끝
    if(GEngine && GEngine->GameViewport)
        GEngine->GameViewport->bDisableWorldRendering=G->bMenu && GameUI && GameUI->IsConnected();
// [AI: ChatGPT] 시작 - 탐사 보조 드론 기능 구현
    if(WasInputKeyJustPressed(EKeys::F8)){G->ToggleAdmin();return;}
    const bool bShowUI = G->bAdminOpen || G->bEnded || G->bMenu || G->bInventory || G->EscapePhase>0 || G->DroneSupport->bChoiceOpen || G->DroneSupport->bAiming;
    // Computer Use emits short key presses. A review-only latch exercises normal movement without OS key injection.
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
// [AI] 끝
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
            if (FSlateApplication::IsInitialized()) FSlateApplication::Get().SetAllUserFocusToGameViewport();
        }
    }
// [AI: ChatGPT] 시작 - 탐사 보조 드론 기능 구현
    if(!G->bMenu&&!G->bAdminOpen&&!G->bEnded&&G->EscapePhase==4&&WasInputKeyJustPressed(EKeys::F))
    {G->StartSubmarineDeparture();return;}
    if (bShowUI && GameUI && GameUI->IsConnected()) return;
    if(WasInputKeyJustPressed(EKeys::Escape) && G->bMenu && G->bPauseMenu){G->ResumeFromPause();return;}
    if (WasInputKeyJustPressed(EKeys::Escape) && (G->DroneSupport->bChoiceOpen || G->DroneSupport->bAiming)){G->DroneSupport->CloseChoice();return;}
    if(WasInputKeyJustPressed(EKeys::Escape) && G->bInventory){G->bInventory=false;return;}
    if(WasInputKeyJustPressed(EKeys::Escape) && G->Exploration->bMapOpen){G->Exploration->ToggleMap();return;}
    if (WasInputKeyJustPressed(EKeys::Escape) && !G->bMenu)
// [AI] 끝
    {
        if (GameUI) GameUI->HandleAction(TEXT("menu"),TEXT(""));
        else G->OpenPauseMenu();
        return;
    }
// [AI: ChatGPT] 시작 - 탐사 보조 드론 기능 구현
    if (!G->bMenu && !G->bEnded && G->EscapePhase>0)
    {
        if(WasInputKeyJustPressed(EKeys::F))G->StartSubmarineDeparture();
        if(WasInputKeyJustPressed(EKeys::A)||WasInputKeyJustPressed(EKeys::Left))G->SteerEscape(-1);
        if(WasInputKeyJustPressed(EKeys::D)||WasInputKeyJustPressed(EKeys::Right))G->SteerEscape(1);
        if(WasInputKeyJustPressed(EKeys::SpaceBar))G->SkipEscapeShot();
        return;
    }
    if(G->DroneSupport->bChoiceOpen)
    {
        const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three};
        for(int32 I=0;I<3;++I)
            if(WasInputKeyJustPressed(Keys[I]) && G->DroneSupport->State.Candidates.IsValidIndex(I))
                G->DroneSupport->Choose(G->DroneSupport->State.Candidates[I]);
        return;
    }
    if(G->DroneSupport->bAiming)
    {
        if(WasInputKeyJustPressed(EKeys::X))G->DroneSupport->CloseChoice();
        if(WasInputKeyJustPressed(EKeys::LeftMouseButton))
        {
            float X,Y;int32 W,H;GetViewportSize(W,H);
            if(W>0 && H>0 && GetMousePosition(X,Y))G->DroneSupport->Deploy(X/W,Y/H);
        }
        return;
    }
    if(!G->bMenu && !G->bEnded && WasInputKeyJustPressed(EKeys::G)){G->DroneSupport->OpenChoice();return;}
    if(!G->bMenu && !G->bEnded && WasInputKeyJustPressed(EKeys::X)){G->DroneSupport->BeginAim();return;}
    if (WasInputKeyJustPressed(EKeys::R) && G->bEnded)
    {
        UGameplayStatics::OpenLevel(this,FName(*UGameplayStatics::GetCurrentLevelName(this)),true,TEXT("game=/Script/mama.AbyssGameMode?AbyssNew=1"));
        return;
    }
// [AI] 끝
    if (G->bEnded || G->bMenu) return;
    // ST-059 탐사 지도: [M] 열기/닫기, 열린 동안 [↑][↓](W/S) 건물 선택, [Enter]/[E] 웨이포인트 지정·해제. 다이버는 멈춘다.
    if(!G->bInventory && WasInputKeyJustPressed(EKeys::M)){G->Exploration->ToggleMap();return;}
    if(G->Exploration->bMapOpen)
    {
        if(WasInputKeyJustPressed(EKeys::Up)||WasInputKeyJustPressed(EKeys::W))G->Exploration->MoveSelection(-1);
        if(WasInputKeyJustPressed(EKeys::Down)||WasInputKeyJustPressed(EKeys::S))G->Exploration->MoveSelection(1);
        if(WasInputKeyJustPressed(EKeys::Enter)||WasInputKeyJustPressed(EKeys::E))G->Exploration->ToggleWaypointOnSelection();
        return;
    }
    if(WasInputKeyJustPressed(EKeys::H)){G->Experience->SetTutorial(false);if(GameUI)GameUI->SaveRun();}
    if (WasInputKeyJustPressed(EKeys::E)) G->Interact();
    if (WasInputKeyJustPressed(EKeys::SpaceBar)) G->SubmitSalvage();
    if (WasInputKeyJustPressed(EKeys::Q)) G->UseOxygen();
    if (WasInputKeyJustPressed(EKeys::F)) G->ToggleFlashlight();
    if (WasInputKeyJustPressed(EKeys::Tab)) G->bInventory = !G->bInventory;
}
// [AI] 끝

