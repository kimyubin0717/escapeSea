#include "UI/AbyssUIComponent.h"
#include "Save/AbyssSaveService.h"
#include "Game/AbyssExperienceComponent.h"
// [AI: ChatGPT] 시작 - 탐사 보조 드론 기능 구현
#include "Drone/AbyssDroneComponent.h"
#include "World/AbyssExplorationComponent.h"
// [AI] 끝
#include "Game/AbyssGameMode.h"
#include "GameFramework/PlayerController.h"
#include "Inventory/AbyssInventoryComponent.h"
#include "SWebBrowser.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HAL/FileManager.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "UnrealClient.h"
#include "Sound/AudioSettings.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundMix.h"

namespace
{
FString EncodeUIAction(const TSharedRef<FJsonObject>& O){FString S;FJsonSerializer::Serialize(O,TJsonWriterFactory<>::Create(&S));return S;}
TSharedPtr<FJsonObject> DecodeUIAction(const FString& S){TSharedPtr<FJsonObject> O;FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(S),O);return O;}
}
// [AI: ChatGPT] 시작 - 플레이 편의·튜토리얼·일시정지 UI 구현
void UAbyssUIComponent::HandleAction(const FString& Action,const FString& Payload)
{
    auto G=Game();if(!G)return;
    if(Action==TEXT("ready")){bReady=true;SendState();return;}
    if(Action==TEXT("admin_toggle")){G->ToggleAdmin();SendState();return;}
    if(Action==TEXT("admin")){if(G->bAdminOpen)G->AdminAction(Payload);SendState();return;}
    if(Action==TEXT("audio"))
    {
        const auto Settings=DecodeUIAction(Payload);double Effects;
        if(!Settings || !Settings->TryGetNumberField(TEXT("effects"),Effects) || !FMath::IsFinite(Effects))return;
        auto Master=Cast<USoundClass>(GetDefault<UAudioSettings>()->DefaultSoundClassName.TryLoad());
        if(!Master)return;
        if(!EffectsMix)
        {
            EffectsMix=NewObject<USoundMix>(this);
            EffectsMix->Duration=-1.f;EffectsMix->FadeInTime=0.f;EffectsMix->FadeOutTime=0.f;
            UGameplayStatics::PushSoundMixModifier(this,EffectsMix);
        }
        UGameplayStatics::SetSoundMixClassOverride(this,EffectsMix,Master,float(FMath::Clamp(Effects,0.0,100.0)/100.0),1.f,0.05f,true);
        return;
    }
// [AI: ChatGPT] 시작 - 탐사 보조 드론 기능 구현
    if(Action==TEXT("controls"))
    {
        const auto O=DecodeUIAction(Payload);double Sensitivity,Shake;bool Invert;
        if(!O||!O->TryGetNumberField(TEXT("sensitivity"),Sensitivity)||!O->TryGetNumberField(TEXT("shake"),Shake)||!O->TryGetBoolField(TEXT("invertY"),Invert)||!FMath::IsFinite(Sensitivity)||!FMath::IsFinite(Shake))return;
        G->Experience->MouseSensitivity=FMath::Clamp(float(Sensitivity)/100,.25f,2.f);G->Experience->Shake=FMath::Clamp(float(Shake)/100,0.f,1.f);G->Experience->bInvertY=Invert;
        bool Dark;if(O->TryGetBoolField(TEXT("darkLighting"),Dark))G->Experience->bDarkLighting=Dark;
        return;
    }
    if(Action==TEXT("menu")){G->OpenPauseMenu();}
    else if(Action==TEXT("resume")){G->ResumeFromPause();}
    else if(Action==TEXT("home") && G->bMenu){FAbyssSaveService::SaveRun(this,false,true);SaveInfoReadAt=-100;G->bPauseMenu=false;}
    else if(Action==TEXT("tutorial_skip") && !G->bEnded){G->Experience->SetTutorial(false);SaveRun();}
    else if((Action==TEXT("tutorial_enable")||Action==TEXT("tutorial_restart")) && G->bMenu){G->Experience->SetTutorial(true,Action==TEXT("tutorial_restart"));FAbyssSaveService::SaveRun(this,false,true);SaveInfoReadAt=-100;}
    else if(Action==TEXT("drone_close")){G->DroneSupport->CloseChoice();}
    else if(!G->bMenu && G->DroneSupport->bChoiceOpen)
    {
        if(Action==TEXT("drone_choose") && Payload.Len()==1 && Payload[0]>=TEXT('0') && Payload[0]<=TEXT('5'))G->DroneSupport->Choose(Payload[0]-TEXT('0'));
    }
    else if(!G->bMenu && G->DroneSupport->bAiming)
    {
        if(Action==TEXT("drone_deploy")){const auto O=DecodeUIAction(Payload);double U,V;if(O && O->TryGetNumberField(TEXT("u"),U) && O->TryGetNumberField(TEXT("v"),V) && !G->DroneSupport->Deploy(U,V))G->Notify(TEXT("지정 불가 · 14m 안의 평평하고 막히지 않은 지점을 선택하세요."));}
        if(Action==TEXT("x"))G->DroneSupport->CloseChoice();
    }
    else if(!G->bMenu && G->EscapePhase>0)
    {
        if(Action==TEXT("escape_start")||Action==TEXT("f"))G->StartSubmarineDeparture();
        if(Action==TEXT("escape_left"))G->SteerEscape(-1);
        if(Action==TEXT("escape_right"))G->SteerEscape(1);
        if(Action==TEXT("space"))G->SkipEscapeShot();
    }
    // ST-059 탐사 지도(HTML 쪽 키 입력)
    else if(!G->bMenu && !G->bEnded && !G->bInventory && Action==TEXT("m")){G->Exploration->ToggleMap();}
    else if(G->Exploration->bMapOpen && (Action==TEXT("map_close")||Action==TEXT("map_up")||Action==TEXT("map_down")||Action==TEXT("map_set")||Action==TEXT("e")))
    {
        if(Action==TEXT("map_close"))G->Exploration->ToggleMap();
        if(Action==TEXT("map_up"))G->Exploration->MoveSelection(-1);
        if(Action==TEXT("map_down"))G->Exploration->MoveSelection(1);
        if(Action==TEXT("map_set")||Action==TEXT("e"))G->Exploration->ToggleWaypointOnSelection();
    }
    else if(!G->bMenu && !G->bEnded && Action==TEXT("g")){G->DroneSupport->OpenChoice();}
    else if(!G->bMenu && !G->bEnded && Action==TEXT("x")){G->DroneSupport->BeginAim();}
// [AI] 끝
    else if(Action==TEXT("loadpoint") && (G->bMenu || G->bEnded))
    {
        const bool Loaded=Payload==TEXT("auto")?LoadRun():Payload==TEXT("checkpoint")?LoadCheckpoint():FAbyssSaveService::LoadRun(this,false,Payload);
        if(!Loaded)G->Notify(TEXT("선택한 저장을 불러오지 못했습니다. 다른 저장 시점을 선택하세요."),TEXT("warning"),110);
        SaveInfoReadAt=-100;
    }
    else if(Action==TEXT("new"))
    {
        // Starting a new run after playing reloads the world as well as all interaction sites.
        if(G->Elapsed>0 || G->bEnded){UGameplayStatics::OpenLevel(this,FName(*UGameplayStatics::GetCurrentLevelName(this)),true,TEXT("game=/Script/mama.AbyssGameMode?AbyssNew=1"));return;}
        G->bMenu=false;G->bPauseMenu=false;G->bHasStarted=true;SaveRun();
    }
    else if(Action==TEXT("continue")){if(!LoadRun())G->Notify(TEXT("최근 자동 저장을 불러오지 못했습니다. 잠수함 저장이 있다면 그 기록을 선택할 수 있습니다."),TEXT("warning"),110);}
// [AI: ChatGPT] 시작 - 시작 로딩·잠수함 중간 저장 구현
    else if(Action==TEXT("checkpoint") && G->bMenu)
    {
        if(!LoadCheckpoint())G->Notify(TEXT("잠수함 저장을 불러오지 못했습니다. 최근 자동 저장으로 이어갈 수 있습니다."),TEXT("warning"),110);
    }
// [AI] 끝
    else if(Action==TEXT("quit")){FAbyssSaveService::SaveRun(this,false,true);if(auto PC=Cast<APlayerController>(GetOwner()))PC->ConsoleCommand(TEXT("quit"));return;}
    else if(Action==TEXT("cargo") && G->bInventory && !G->bMenu)
    {
        const auto O=DecodeUIAction(Payload);FString Id;double X,Y;
// [AI: ChatGPT] 시작 - 인벤토리 경량화 후 입력 일관성 유지
        if(O && O->TryGetStringField(TEXT("id"),Id) && O->TryGetNumberField(TEXT("x"),X) && O->TryGetNumberField(TEXT("y"),Y) && X>=0 && X<=6 && Y>=0 && Y<=6 && X==FMath::FloorToDouble(X) && Y==FMath::FloorToDouble(Y)){G->Cargo->Sync(G->Inventory);G->Cargo->Move(Id,int32(X),int32(Y));}
// [AI] 끝
    }
    else if(!G->bMenu)
    {
        if(Action==TEXT("r")){UGameplayStatics::OpenLevel(this,FName(*UGameplayStatics::GetCurrentLevelName(this)),true,TEXT("game=/Script/mama.AbyssGameMode?AbyssNew=1"));return;}
        if(!G->bEnded)
        {
            if(Action==TEXT("tab"))G->bInventory=!G->bInventory;
            if(Action==TEXT("q"))G->UseOxygen();
            if(Action==TEXT("f"))G->ToggleFlashlight();
            if(Action==TEXT("e"))G->Interact();
            if(Action==TEXT("space"))G->SubmitSalvage();
        }
    }
    SendState();
}
// [AI] 끝
