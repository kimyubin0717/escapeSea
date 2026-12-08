#include "Game/AbyssGameMode.h"
#include "Characters/AbyssDiver.h"
#include "Player/AbyssController.h"
#include "UI/AbyssUIComponent.h"
#include "Status/AbyssConditionsComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "UnrealClient.h"

void AAbyssGameMode::RunThreatReview(float Dt)
{
    static int32 Stage=-1,Failures=0;
    static float Clock=0,InitialDistance=0,MaxStep=0;
    static FVector Previous;
    static auto Checks=MakeShared<FJsonObject>();
    const FString Folder=FPaths::ProjectSavedDir()/TEXT("Automation/Review/ThreatReview");
    auto* P=Cast<AAbyssDiver>(UGameplayStatics::GetPlayerPawn(this,0));
    auto* PC=Cast<AAbyssController>(UGameplayStatics::GetPlayerController(this,0));
    if(!P||!PC||!PC->GameUI||!PC->GameUI->IsConnected()||!RoamingKraken||!Hunter)return;
    auto Check=[&](bool OK,const TCHAR* Name){Checks->SetBoolField(Name,OK);if(!OK)++Failures;UE_LOG(LogTemp,Display,TEXT("THREAT_CHECK %s %s"),OK?TEXT("PASS"):TEXT("FAIL"),Name);};
    auto Finish=[&](){auto R=MakeShared<FJsonObject>();R->SetNumberField(TEXT("failures"),Failures);R->SetObjectField(TEXT("checks"),Checks);R->SetNumberField(TEXT("initial_distance_cm"),InitialDistance);R->SetNumberField(TEXT("maximum_frame_step_cm"),MaxStep);FString Text;FJsonSerializer::Serialize(R,TJsonWriterFactory<>::Create(&Text));FFileHelper::SaveStringToFile(Text,*(Folder/TEXT("runtime.json")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);FPlatformMisc::RequestExitWithStatus(false,Failures?1:0);};
    Clock+=Dt;DamageCooldown=10000;Conditions->Reset();P->DemoMove=FVector::ZeroVector;
    if(Stage<0)
    {
        if(Clock<2)return;IFileManager::Get().MakeDirectory(*Folder,true);
        bMenu=false;bEnded=false;bInventory=false;bHidden=false;bLight=true;BatteryRemaining=120;Oxygen=OxygenCapacity;
        P->Flashlight->SetVisibility(true);
        const FVector EnemyAt=Hunter->GetActorLocation();bool Found=false;
        for(int32 I=0;I<16;++I)
        {
            P->SetActorLocation(EnemyAt+FRotator(0,I*22.5f,0).Vector()*4000.f);P->Flashlight->UpdateComponentToWorld();
            if(PlayerLightVisible(Hunter,EnemyAt)){Found=true;break;}
        }
        Check(Found,TEXT("visible_flashlight_at_40m"));
        if(Found)
        {
            float Recall=0;FVector Known;int32 Route=0;TickHunter(Hunter,HunterLight,Recall,Known,Route,.016f,false);
            Check(Recall>0,TEXT("hunter_notices_player_light_beyond_dark_vision"));
            bLight=false;Check(!PlayerLightVisible(Hunter,EnemyAt),TEXT("light_off_removes_attention"));
            bLight=true;BatteryRemaining=0;Check(!PlayerLightVisible(Hunter,EnemyAt),TEXT("empty_battery_emits_no_lure"));BatteryRemaining=120;
            bHidden=true;Check(!PlayerLightVisible(Hunter,EnemyAt),TEXT("hidden_player_not_exposed"));bHidden=false;
            Check(!PlayerLightVisible(Hunter,P->GetActorLocation()-FVector(0,0,1000)),TEXT("solid_ground_blocks_flashlight_sight"));
        }
        int32 Site=INDEX_NONE;
        for(int32 I=0;I<Sites.Num();++I)if(Sites[I].Kind<3&&!Sites[I].bUsed){P->SetActorLocation(Sites[I].Position+FVector(0,0,70));if(InteractionTarget()==I){Site=I;break;}}
        Check(Site!=INDEX_NONE,TEXT("real_salvage_target_found"));if(Site==INDEX_NONE){Finish();return;}
        // [AI: ChatGPT] 시작 - 연속 시도에서 위치와 속도 모두 눈에 띄게 변경
        float Low=2,High=0,TargetLow=1,TargetHigh=0;bool InBounds=true,Distinct=true;
        for(int32 I=0;I<32;++I)
        {
            const float PreviousSpeed=SalvageSpeed,PreviousTarget=SalvageTarget;
            SalvageSite=INDEX_NONE;Interact();Low=FMath::Min(Low,SalvageSpeed);High=FMath::Max(High,SalvageSpeed);
            TargetLow=FMath::Min(TargetLow,SalvageTarget);TargetHigh=FMath::Max(TargetHigh,SalvageTarget);
            InBounds&=SalvageSite==Site&&SalvageSpeed>=.75f&&SalvageSpeed<=1.55f&&SalvageTarget>=.2f&&SalvageTarget<=.7201f&&SalvageTarget+SalvageWindow<1;
            Distinct&=FMath::Abs(SalvageSpeed-PreviousSpeed)>=.2999f&&FMath::Abs(SalvageTarget-PreviousTarget)>=.1799f;
        }
        Check(InBounds&&High-Low>.3f,TEXT("qte_attempts_randomize_fast_and_slow_within_bounds"));
        Check(Distinct&&TargetHigh-TargetLow>.3f,TEXT("qte_each_attempt_changes_target_and_speed_noticeably"));
        // [AI] 끝
        const float Speed=SalvageSpeed;AdvanceSalvage(.1f);
        Check(FMath::IsNearlyEqual(SalvageTime,.1f*Speed)&&SalvageSpeed==Speed,TEXT("qte_speed_stays_constant_during_attempt"));
        const FVector Before=RoamingKraken->GetActorLocation();HearKrakenNoise(Before+FVector(30000,-30000,0));
        Check(bKrakenInvestigatingNoise&&KrakenInvestigateRemaining>30&&RoamingKraken->GetActorLocation()==Before,TEXT("global_noise_sets_far_target_without_teleport"));
        FVector Start=Before;double Best=TNumericLimits<double>::Max();
        for(const FVector& At:KrakenRoute)
        {
            const double D=FVector::Dist2D(At,Sites[Site].Position);
            if(D>=6500&&D<Best){Best=D;Start=At;}
        }
        RoamingKraken->SetActorLocation(Start);SalvageTime=0;SubmitSalvage();
        Check(bKrakenInvestigatingNoise&&KrakenInvestigateTarget==Sites[Site].Position,TEXT("actual_failed_qte_retargets_global_kraken"));
        Check(!Sites[Site].bUsed,TEXT("failed_qte_leaves_item_available"));
        InitialDistance=FVector::Dist2D(Start,KrakenInvestigateTarget);Check(InitialDistance>6000,TEXT("noise_test_starts_outside_normal_hearing_range"));
        Previous=Start;Stage=0;Clock=0;return;
    }
    const FVector At=RoamingKraken->GetActorLocation();MaxStep=FMath::Max(MaxStep,float(FVector::Dist(Previous,At)));Previous=At;
    if(Stage==0)
    {
        if(Clock<3)return;FScreenshotRequest::RequestScreenshot(Folder/TEXT("qte-noise-investigation.png"),true,false);
        Check(FVector::Dist2D(At,KrakenInvestigateTarget)<InitialDistance-300,TEXT("kraken_moves_toward_failed_qte_sound"));Stage=1;Clock=0;return;
    }
    if(FVector::Dist2D(At,KrakenInvestigateTarget)<450||Clock>25)
    {
        Check(FVector::Dist2D(At,KrakenInvestigateTarget)<450,TEXT("kraken_reaches_sound_area_over_obstacles"));
        Check(MaxStep<500,TEXT("investigation_moves_continuously_without_warp"));
        KrakenInvestigateRemaining=.001f;const FVector Before=RoamingKraken->GetActorLocation();AdvanceKraken(.016f);RoamingKraken->SetActorLocation(AdvanceKraken(.016f));
        Check(!bKrakenInvestigatingNoise&&FVector::Dist(Before,RoamingKraken->GetActorLocation())<100,TEXT("finished_investigation_resumes_patrol_continuously"));Finish();
    }
}
