// 역할 — 브라우저에서 받은 입력을 게임 동작으로 연결한다.
#include "UI/AbyssUIComponent.h"
#include "Save/AbyssSaveService.h"
#include "Game/AbyssExperienceComponent.h"
#include "World/AbyssExplorationComponent.h"

#include "Game/AbyssGameMode.h"
#include "GameFramework/PlayerController.h"
#include "Inventory/AbyssInventoryComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Sound/AudioSettings.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundMix.h"

namespace
{

TSharedPtr<FJsonObject> DecodeUIAction(const FString& S){TSharedPtr<FJsonObject> O;FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(S),O);
    return O;}

}
void UAbyssUIComponent::HandleAction(const FString& Action,const FString& Payload)
{
    auto G=Game();
    if(!G)return;

    if(Action==TEXT("ready")){
        bReady=true;
        SendState();
        return;
    }
     
    if(Action==TEXT("admin_toggle"))
    {
        G->ToggleAdmin();
        SendState();
        return;
    }
    if(Action==TEXT("admin"))
    {
        if(G->bAdminOpen)G->AdminAction(Payload);SendState();
        return;
    }
    // AI 시작
    if(Action==TEXT("audio"))
    {
        const auto Settings=DecodeUIAction(Payload);
        double Effects;

        if(!Settings || !Settings->TryGetNumberField(TEXT("effects"),Effects) || !FMath::IsFinite(Effects))return;
         auto Master = Cast<USoundClass>(GetDefault<UAudioSettings>()->DefaultSoundClassName.TryLoad());

        if(!Master)return;

        if(!EffectsMix)
        {
            EffectsMix=NewObject<USoundMix>(this);
            EffectsMix->Duration=-1.f;EffectsMix->FadeInTime=0.f;EffectsMix->FadeOutTime=0.f;

            UGameplayStatics::PushSoundMixModifier(this,EffectsMix);
        }

        UGameplayStatics::SetSoundMixClassOverride(this,EffectsMix,Master,
            float( FMath::Clamp(Effects,0.0,100.0)/100.0), 1.f, 0.05f, true);
        return;
    }
    if(Action==TEXT("controls"))
    {
        const auto O=DecodeUIAction(Payload);double Sensitivity,Shake;bool Invert;
        if(!O||!O->TryGetNumberField(TEXT("sensitivity"),Sensitivity)||!O->TryGetNumberField(TEXT("shake"),Shake)||!O->TryGetBoolField(TEXT("invertY"),Invert)||!FMath::IsFinite(Sensitivity)||!FMath::IsFinite(Shake))return;
        G->Experience->MouseSensitivity=FMath::Clamp(float(Sensitivity)/100,.25f,2.f);G->Experience->Shake=FMath::Clamp(float(Shake)/100,0.f,1.f);G->Experience->bInvertY=Invert;
        bool Dark;if(O->TryGetBoolField(TEXT("darkLighting"),Dark))G->Experience->bDarkLighting=Dark;
        return;
    }
    // AI 끝
    if(Action==TEXT("menu")){G->OpenPauseMenu();}
    else if(Action==TEXT("resume")){G->ResumeFromPause();}
    else if(Action==TEXT("home") && G->IsMenuOpen()){FAbyssSaveService::SaveRun(this,false,true);SaveInfoReadAt=-100;G->SetPauseMenu(false);}
    else if(Action==TEXT("tutorial_skip") && !G->IsEnded()){G->Experience->SetTutorial(false);SaveRun();}
    else if((Action==TEXT("tutorial_enable")||Action==TEXT("tutorial_restart")) && G->IsMenuOpen()){G->Experience->SetTutorial(true,Action==TEXT("tutorial_restart"));FAbyssSaveService::SaveRun(this,false,true);SaveInfoReadAt=-100;}
    else if(!G->IsMenuOpen() && G->GetEscapePhase()>0)
    {
        if(Action==TEXT("escape_start")||Action==TEXT("f"))G->StartSubmarineDeparture();
        if(Action==TEXT("escape_left"))G->SteerEscape(-1);
        if(Action==TEXT("escape_right"))G->SteerEscape(1);
        if(Action==TEXT("space"))G->SkipEscapeShot();
    }
    else if(!G->bAdminOpen && G->IsFreePlay() && Action==TEXT("m"))G->Exploration->ToggleMap();
    else if(G->Exploration->bMapOpen && G->IsFreePlay() && !G->bAdminOpen)
    {
        if(Action==TEXT("map_close"))G->Exploration->ToggleMap();
        else if(Action==TEXT("map_clear"))G->Exploration->ClearWaypoint();
        else if(Action==TEXT("map_building"))
        {
            int32 Index;
            if(LexTryParseString(Index,*Payload))G->Exploration->SelectBuilding(Index);
        }
        // AI 시작
        else if(Action==TEXT("map_point"))
        {
            double X,Y;
            const auto Point=DecodeUIAction(Payload);
            if(Point&&Point->TryGetNumberField(TEXT("x"),X)&&Point->TryGetNumberField(TEXT("y"),Y))
                G->Exploration->SelectMapPoint(FVector2D(X,Y));
        }
        // AI 끝
    }



    else if(Action==TEXT("loadpoint") && (G->IsMenuOpen() || G->IsEnded()))
    {
        const bool Loaded=Payload==TEXT("auto")?LoadRun():Payload==TEXT("checkpoint")?LoadCheckpoint():FAbyssSaveService::LoadRun(this,false,Payload);
        if(!Loaded)G->Notify(TEXT("선택한 저장을 불러오지 못했습니다. 다른 저장 시점을 선택하세요."),TEXT("warning"),110);
        SaveInfoReadAt=-100;
    }
    else if(Action==TEXT("new"))
    {
        // Starting a new run after playing reloads the world as well as all interaction sites.
        if(G->Elapsed>0 || G->IsEnded()){G->RestartDive();return;}
        G->SetMenuOpen(false);G->SetPauseMenu(false);G->SetHasStarted(true);SaveRun();
    }
    else if(Action==TEXT("continue")){if(!LoadRun())G->Notify(TEXT("최근 자동 저장을 불러오지 못했습니다. 잠수함 저장이 있다면 그 기록을 선택할 수 있습니다."),TEXT("warning"),110);}
    else if(Action==TEXT("checkpoint") && G->IsMenuOpen())
    {
        if(!LoadCheckpoint())G->Notify(TEXT("잠수함 저장을 불러오지 못했습니다. 최근 자동 저장으로 이어갈 수 있습니다."),TEXT("warning"),110);
    }
    else if(Action==TEXT("quit")){FAbyssSaveService::SaveRun(this,false,true);if(auto PC=Cast<APlayerController>(GetOwner()))PC->ConsoleCommand(TEXT("quit"));return;}
    // AI 시작
    else if(Action==TEXT("cargo") && G->IsInventoryOpen() && !G->IsMenuOpen())
    {
        const auto O=DecodeUIAction(Payload);FString Id;double X,Y;
        if(O && O->TryGetStringField(TEXT("id"),Id) && O->TryGetNumberField(TEXT("x"),X) && O->TryGetNumberField(TEXT("y"),Y) && X>=0 && X<=6 && Y>=0 && Y<=6 && X==FMath::FloorToDouble(X) && Y==FMath::FloorToDouble(Y)){G->Cargo->Sync(G->Inventory);G->Cargo->Move(Id,int32(X),int32(Y));}
    }
    // AI 끝
    else if(!G->IsMenuOpen())
    {
        // AI 시작
        // 가방을 연 채 R을 눌러 진행 중인 잠수가 초기화되지 않게 종료 화면에서만 받는다.
        if(Action==TEXT("r")){if(G->IsEnded())G->RestartDive();return;}
        // AI 끝
        if(!G->IsEnded())
        {
            if(Action==TEXT("tab"))G->SetInventoryOpen(!G->IsInventoryOpen());
            if(Action==TEXT("q"))G->UseOxygen();
            if(Action==TEXT("f"))G->ToggleFlashlight();
            if(Action==TEXT("e"))G->Interact();
            if(Action==TEXT("space"))G->SubmitSalvage();
        }
    }
    SendState();
}
