#include "Game/AbyssGameMode.h"
#include "Characters/AbyssDiver.h"
#include "Player/AbyssController.h"
#include "UI/AbyssUIComponent.h"
#include "Drone/AbyssDroneComponent.h"
#include "Status/AbyssConditionsComponent.h"
#include "Game/AbyssExperienceComponent.h"
#include "Save/AbyssSaveService.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "GameFramework/PlayerInput.h"
#include "InputKeyEventArgs.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "UnrealClient.h"
#include "ShaderCompiler.h"

void AAbyssGameMode::RunServiceHubReview(float Dt)
{
    static int32 Stage=0,Failures=0;
    static float Clock=0,PausedElapsed=0;
    static double Began=FPlatformTime::Seconds();
    static auto Checks=MakeShared<FJsonObject>();
    static FVector Bay,Ext;
    static ACameraActor* Camera=nullptr;
    const FString Folder=FPaths::ProjectSavedDir()/TEXT("Automation/Review/ServiceHubReview");
    auto* P=Cast<AAbyssDiver>(UGameplayStatics::GetPlayerPawn(this,0));
    auto* PC=Cast<AAbyssController>(UGameplayStatics::GetPlayerController(this,0));
    if(!P||!PC||!PC->PlayerInput||!PC->GameUI||!PC->GameUI->IsConnected()||!RoamingKraken)return;
    Clock+=Dt;
    auto Check=[&](bool OK,const TCHAR* Name){Checks->SetBoolField(Name,OK);if(!OK)++Failures;UE_LOG(LogTemp,Display,TEXT("SERVICE_HUB_CHECK %s %s"),OK?TEXT("PASS"):TEXT("FAIL"),Name);};
    auto Key=[&](bool Down){PC->PlayerInput->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::F8,Down?IE_Pressed:IE_Released,Down?1.f:0.f));};
    auto Act=[&](const TCHAR* A){PC->GameUI->HandleAction(TEXT("admin"),A);};
    if(Stage==0)
    {
        if(Clock<3||(GShaderCompilingManager&&GShaderCompilingManager->GetNumRemainingJobs()>0&&Clock<90))return;
        IFileManager::Get().MakeDirectory(*Folder,true);PC->ConsoleCommand(TEXT("DisableAllScreenMessages"));bMenu=bEnded=bInventory=bHidden=false;bHasStarted=true;Elapsed=1;
        for(const auto& R:CityInteriors)if(R.Roof&&R.Roof->ActorHasTag(TEXT("AbyssInterior_RepairBay"))){Bay=R.Center;Ext=R.Extent;Check(R.bRefuge,TEXT("repair_bay_is_registered_refuge"));}
        FVector C,E;CheckpointMarker->GetActorBounds(false,C,E);
        auto* BeaconMesh=CheckpointMarker->FindComponentByClass<UStaticMeshComponent>();
        Check(BeaconMesh&&BeaconMesh->GetMaterial(3)&&BeaconMesh->GetMaterial(3)->GetPathName().Contains(TEXT("M_ServiceHub_Signal")),TEXT("save_beacon_has_local_emissive_teal_signal"));
        Check(E.Z*2>350&&C.Z-E.Z>=17,TEXT("authored_save_beacon_is_over_3_5m_tall"));
        Check(IsRepairBayPoint(CheckpointPosition+FVector(0,0,70)),TEXT("save_anchor_inside_safe_bay"));
        Check(Ext.X>1400&&Ext.Y>1400,TEXT("bay_widened_to_about_30m"));
        P->SetActorLocation(CheckpointPosition+FVector(0,0,70));UpdateBuilding();
        Check(AtCheckpoint()&&SaveAtCheckpoint(),TEXT("large_save_terminal_works_through_save_service"));
        Health=100;DamageCooldown=0;DamageDiver(30);Check(Health==100,TEXT("safe_bay_blocks_monster_damage"));
        bKrakenTrackingLight=true;KrakenInvestigateRemaining=20;UpdateKrakenAwareness();
        Check(!bKrakenTrackingLight&&KrakenInvestigateRemaining==0,TEXT("entering_safe_bay_clears_kraken_attention"));
        HearKrakenNoise(CheckpointPosition);Check(!bKrakenInvestigatingNoise,TEXT("noise_inside_safe_bay_cannot_lure_kraken_in"));
        FCollisionQueryParams Q;Q.AddIgnoredActor(P);
        auto Route=[&](FVector From,FVector To){FHitResult Hit;const bool Block=GetWorld()->SweepSingleByChannel(Hit,From,To,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(34,65),Q);if(Block)UE_LOG(LogTemp,Display,TEXT("HUB_ROUTE_BLOCK %s %s at %s"),*From.ToString(),*GetNameSafe(Hit.GetActor()),*Hit.ImpactPoint.ToString());return !Block;};
        const float Z=CheckpointPosition.Z+70;
        // ST-063 정문·옆문은 닫힌 채 시작한다: 닫힘이면 막히고, [E]로 연 뒤에는 기존 통로가 그대로 열린다.
        Check(BayDoors.Num()==2&&!Route(FVector(-3320,17800,Z),FVector(-3320,18200,Z))&&!Route(FVector(-1600,18636,Z),FVector(-2100,18636,Z)),TEXT("closed_bay_doors_block_entry"));
        P->SetActorLocation(FVector(-3320,17850,Z));Check(InteractionTarget()==-4,TEXT("main_gate_offers_e_toggle"));Interact();
        P->SetActorLocation(FVector(-1700,18636,Z));Check(InteractionTarget()==-5,TEXT("side_door_offers_e_toggle"));Interact();
        for(int32 D=0;D<BayDoors.Num();++D){BayDoors[D].Alpha=0;PoseBayDoor(D);}
        Check(BayDoors.Num()==2&&!BayDoors[0].bClosed&&!BayDoors[1].bClosed&&Route(FVector(-1600,18636,Z),FVector(-2100,18636,Z)),TEXT("e_opens_both_bay_doors"));
        P->SetActorLocation(CheckpointPosition+FVector(0,0,70));
        Check(Route(FVector(-3320,17800,Z),FVector(-3320,18200,Z))&&Route(FVector(-3320,18200,Z),FVector(-4450,18200,Z))&&Route(FVector(-4450,18200,Z),FVector(-4450,19020,Z)),TEXT("player_capsule_can_enter_and_reach_save_lane"));
        Check(Route(FVector(-3320,17800,Z),FVector(-3320,18200,Z))&&Route(FVector(-3320,18200,Z),FVector(-2300,18200,Z))&&Route(FVector(-2300,18200,Z),FVector(-2300,19030,Z)),TEXT("player_capsule_can_enter_and_reach_drone_lane"));
        Check(Route(FVector(-4450,20450,Z),FVector(-2300,20450,Z)),TEXT("rear_cross_aisle_is_clear"));
        bool AllOutside=true;for(const auto& H:ExtraHunters)if(H.Actor)AllOutside&=!IsRepairBayPoint(H.Actor->GetActorLocation());
        Check(AllOutside&&!IsRepairBayPoint(Hunter->GetActorLocation()),TEXT("authored_monsters_start_outside_bay"));
        FAbyssSite SafeCache;SafeCache.Kind=FAbyssSite::LootCache;SafeCache.bUsed=true;SafeCache.bAmbushPlanned=true;SafeCache.Position=FVector(Bay.X,Bay.Y,CheckpointPosition.Z);SafeCache.CacheAnchor=SafeCache.Position;const int32 SafeCacheIndex=Sites.Add(SafeCache);
        Check(!SpawnCacheAmbush(SafeCacheIndex)&&!CacheMonsters.Contains(SafeCacheIndex),TEXT("cache_ambush_cannot_spawn_inside_service_hub"));Sites.RemoveAt(SafeCacheIndex);
        FVector From(Bay.X, Bay.Y-Ext.Y-300, Z),To(Bay.X,Bay.Y,Z);
        const FVector Avoid=AvoidRepairBay(From,To,100);
        Check(Avoid!=From&&!CrossesRepairBay(From,Avoid,100),TEXT("monster_detours_without_crossing_safe_volume"));
        float EnemyRecall=5;FVector Known=P->GetActorLocation();int32 RouteId=0;TickHunter(Hunter,HunterLight,EnemyRecall,Known,RouteId,.1f,false);
        Check(EnemyRecall==0,TEXT("actual_hunter_forgets_player_in_safe_bay"));
        Check(DroneSupport->Wreck&&DroneSupport->Workbench&&IsRepairBayPoint(DroneSupport->WreckPosition),TEXT("drone_is_placed_on_bench_inside_bay"));
        P->SetActorLocation(FVector(DroneSupport->WreckPosition.X,DroneSupport->WreckPosition.Y-160,CheckpointPosition.Z+70));UpdateBuilding();
        UE_LOG(LogTemp,Display,TEXT("HUB_DRONE P=%s Wreck=%s Bench=%s"),*P->GetActorLocation().ToString(),*DroneSupport->WreckPosition.ToString(),*GetNameSafe(DroneSupport->Workbench));FHitResult DroneHit;FCollisionQueryParams DQ;DQ.AddIgnoredActor(P);DQ.AddIgnoredActor(DroneSupport->Wreck);DQ.AddIgnoredActor(DroneSupport->Workbench);GetWorld()->LineTraceSingleByChannel(DroneHit,P->GetActorLocation(),DroneSupport->WreckPosition+FVector(0,0,25),ECC_Visibility,DQ);UE_LOG(LogTemp,Display,TEXT("HUB_DRONE_BLOCK %s"),*GetNameSafe(DroneHit.GetActor()));
        Check(DroneSupport->NearWreck(),TEXT("drone_can_be_reached_from_bench_aisle"));
        Repaired[0]=false;Check(!DroneSupport->TryRecover()&&!DroneSupport->State.bRecovered,TEXT("drone_repair_locked_before_submarine_power"));
        Repaired[0]=true;Check(DroneSupport->TryRecover()&&DroneSupport->bChoiceOpen&&DroneSupport->State.Candidates.Num()==3,TEXT("power_repair_unlocks_three_drone_choices"));
        DroneSupport->CloseChoice();DroneSupport->Restore(FAbyssDroneState());
        FinsRemaining=0;Conditions->Reset();Check(FMath::IsNearlyEqual(SwimSpeed(false),453.6f,.1f)&&FMath::IsNearlyEqual(SwimSpeed(true),734.4f,.1f),TEXT("normal_and_sprint_speed_increased_20_percent"));
        // Put the observer above the same outdoor lane: visibility must use the actual world trace.
        bool Found=false;
        for(const FVector& Road:RoadSupplyCandidates)
        {
            P->SetActorLocation(Road+FVector(0,0,70));UpdateBuilding();P->Flashlight->UpdateComponentToWorld();
            RoamingKraken->SetActorLocation(P->GetActorLocation()+FVector(0,0,1500));bLight=true;BatteryRemaining=120;P->Flashlight->SetVisibility(true);
            if(!bInsideBuilding&&PlayerLightVisible(RoamingKraken,RoamingKraken->GetActorLocation(),MapHalfExtent*2)){Found=true;break;}
        }
        UpdateKrakenAwareness();Check(Found&&bKrakenTrackingLight,TEXT("kraken_tracks_visible_outdoor_flashlight"));
        const float PatrolBefore=KrakenPatrolAlong;bLight=false;UpdateKrakenAwareness();
        Check(!bKrakenTrackingLight&&KrakenInvestigateRemaining==0&&KrakenPatrolAlong>PatrolBefore,TEXT("flashlight_off_immediately_redirects_patrol"));
        bLight=true;UpdateKrakenAwareness();bInsideBuilding=true;UpdateKrakenAwareness();
        Check(!bKrakenTrackingLight&&KrakenInvestigateRemaining==0,TEXT("entering_building_clears_visual_tracking"));bInsideBuilding=false;
        const FVector Sound=P->GetActorLocation()+FVector(18000,18000,0);HearKrakenNoise(Sound);P->SetActorLocation(P->GetActorLocation()+FVector(500,0,0));bLight=false;UpdateKrakenAwareness();
        Check(bKrakenInvestigatingNoise&&KrakenInvestigateTarget==Sound,TEXT("global_qte_noise_remembers_sound_not_hidden_player"));
        P->SetActorLocation(CheckpointPosition+FVector(0,0,70));UpdateBuilding();UpdateKrakenAwareness();
        Key(true);Stage=1;Clock=0;return;
    }
    if(Stage==1)
    {
        if(Clock<.2f)return;Key(false);Check(bAdminOpen,TEXT("real_F8_input_opens_admin_menu"));
        Act(TEXT("time4"));Check(AdminTimeScale==4&&UGameplayStatics::GetGlobalTimeDilation(this)==4,TEXT("admin_time_button_sets_engine_dilation"));Act(TEXT("time1"));
        const float T=Elapsed;Act(TEXT("minute"));Check(Elapsed==T+60,TEXT("admin_time_skip_advances_clock"));
        Act(TEXT("stage2"));Check(Repaired[0]&&Repaired[1]&&!Repaired[2],TEXT("admin_mission_button_changes_repair_stage"));
        const int32 Items=Inventory[0];Act(TEXT("item0"));Check(Inventory[0]==Items+1,TEXT("admin_item_button_grants_real_inventory"));
        Act(TEXT("gear"));Check(bHasWelder&&FinsRemaining==60,TEXT("admin_gear_uses_save_compatible_duration"));FinsRemaining=0;
        Act(TEXT("qte"));Check(SalvageSite!=INDEX_NONE,TEXT("admin_QTE_button_starts_real_salvage"));Act(TEXT("qtefail"));Check(SalvageSite==INDEX_NONE,TEXT("admin_QTE_failure_runs_submission"));
        Act(TEXT("drone4"));Check(DroneSupport->State.Selected==4&&DroneSupport->Drone,TEXT("admin_drone_preview_spawns_selected_function"));
        Act(TEXT("effect4"));Check(Conditions->GetState().Active==EAbyssCondition::Cold,TEXT("admin_status_preview_applies_real_condition"));Act(TEXT("effect0"));Check(Conditions->GetState().Active==EAbyssCondition::None&&Conditions->GetState().NextEvent>=Conditions->MinimumInterval,TEXT("admin_clear_status_prevents_immediate_retrigger"));
        Act(TEXT("escape"));Check(EscapePhase>0,TEXT("admin_escape_button_starts_native_finale"));Act(TEXT("shot"));ResetEscapeEncounter();
        Act(TEXT("win"));Check(bEnded&&bWon,TEXT("admin_result_button_opens_victory"));Act(TEXT("stage0"));Act(TEXT("bay"));
        // A separate CEF probe clicks the visible refill button, proving the HTML -> C++ bridge.
        Conditions->Reset();Elapsed=1;NoticeTime=0;RepairSite=SalvageSite=INDEX_NONE;Health=31;Oxygen=25;BatteryRemaining=3;PausedElapsed=Elapsed;
        FFileHelper::SaveStringToFile(TEXT("ready"),*(Folder/TEXT("cef-wait.txt")));
        Camera=GetWorld()->SpawnActor<ACameraActor>();Camera->SetActorLocation(FVector(-3320,17000,650));Camera->SetActorRotation((FVector(-3320,19410,200)-Camera->GetActorLocation()).Rotation());Camera->GetCameraComponent()->FieldOfView=80;PC->SetViewTarget(Camera);
        Stage=2;Clock=0;Began=FPlatformTime::Seconds();return;
    }
    if(Stage==2)
    {
        if(Health<99&&FPlatformTime::Seconds()-Began<25)return;
        Check(Elapsed==PausedElapsed,TEXT("admin_open_pauses_actual_game_tick_clock"));
        Check(Health==100&&Oxygen==OxygenCapacity&&BatteryRemaining==FlashlightDuration,TEXT("actual_CEF_refill_button_reaches_native_game"));
        FScreenshotRequest::RequestScreenshot(Folder/TEXT("F8-admin.png"),true,false);Stage=3;Clock=0;return;
    }
    if(Stage==3)
    {
        if(Clock<.4f)return;AdminToggleTime=-1;Key(true);Stage=4;Clock=0;return;
    }
    if(Stage==4)
    {
        if(Clock<.2f)return;Key(false);Check(!bAdminOpen,TEXT("real_F8_input_closes_admin_menu"));
        FScreenshotRequest::RequestScreenshot(Folder/TEXT("safe-hub.png"),true,false);Stage=5;Clock=0;return;
    }
    if(Stage==5){if(Clock<1.f)return;P->SetActorHiddenInGame(true);Camera->SetActorLocation(CheckpointMarker->GetActorLocation()+FVector(0,-800,230));Camera->SetActorRotation((CheckpointMarker->GetActorLocation()+FVector(0,0,180)-Camera->GetActorLocation()).Rotation());Stage=6;Clock=0;return;}
    if(Stage==6){if(Clock<1.f)return;FScreenshotRequest::RequestScreenshot(Folder/TEXT("save-beacon.png"),true,false);Stage=7;Clock=0;return;}
    if(Clock<.4f)return;
    auto R=MakeShared<FJsonObject>();R->SetNumberField(TEXT("failures"),Failures);R->SetObjectField(TEXT("checks"),Checks);FString Text;
    FJsonSerializer::Serialize(R,TJsonWriterFactory<>::Create(&Text));FFileHelper::SaveStringToFile(Text,*(Folder/TEXT("runtime.json")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    FPlatformMisc::RequestExitWithStatus(false,Failures?1:0);
}

