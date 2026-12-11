// [AI: ChatGPT] 시작 - 실제 게임 메서드의 상태 일관성·순서·경계값 검수
#include "Game/AbyssGameMode.h"
#include "Game/AbyssExperienceComponent.h"
#include "Drone/AbyssDroneComponent.h"
#include "Inventory/AbyssInventoryComponent.h"
#include "Save/AbyssSaveService.h"
#include "Characters/AbyssDiver.h"
#include "Characters/AbyssBlendAnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMemory.h"
#include "TimerManager.h"

void AAbyssGameMode::RunConsistencyCheck()
{
    bRunningConsistencyCheck=true;SmokeStage=-99;bStartupUIReady=true;bSmokeTest=false;
    auto* P=Cast<AAbyssDiver>(UGameplayStatics::GetPlayerPawn(this,0));
    const FString Folder=FPaths::ProjectSavedDir()/TEXT("Automation/Review/Consistency20261203");
    IFileManager::Get().MakeDirectory(*Folder,true);
    auto Report=MakeShared<FJsonObject>();TArray<TSharedPtr<FJsonValue>> Results,Bounds,Resources;
    int32 Failures=0,Checks=0;
    auto Check=[&](bool OK,const FString& Name){++Checks;Failures+=!OK;auto R=MakeShared<FJsonObject>();R->SetStringField(TEXT("id"),Name);R->SetBoolField(TEXT("pass"),OK);R->SetBoolField(TEXT("ended"),bEnded);R->SetBoolField(TEXT("won"),bWon);R->SetNumberField(TEXT("repair_site"),RepairSite);R->SetNumberField(TEXT("repair_progress"),RepairProgress);R->SetNumberField(TEXT("salvage_site"),SalvageSite);R->SetNumberField(TEXT("elapsed"),Elapsed);R->SetNumberField(TEXT("health"),Health);R->SetNumberField(TEXT("memory"),Memory);R->SetNumberField(TEXT("escape_phase"),EscapePhase);R->SetNumberField(TEXT("escape_clock"),EscapeClock);R->SetNumberField(TEXT("escape_progress"),EscapeProgress);Results.Add(MakeShared<FJsonValueObject>(R));UE_LOG(LogTemp,Display,TEXT("CONSISTENCY_CHECK %s: %s"),OK?TEXT("PASS"):TEXT("FAIL"),*Name);};
    auto Finish=[&](){Report->SetNumberField(TEXT("checks"),Checks);Report->SetNumberField(TEXT("failures"),Failures);Report->SetArrayField(TEXT("results"),Results);Report->SetArrayField(TEXT("boundary_samples"),Bounds);Report->SetArrayField(TEXT("resource_samples"),Resources);Report->SetStringField(TEXT("engine"),FEngineVersion::Current().ToString());Report->SetStringField(TEXT("map"),GetWorld()->GetMapName());Report->SetStringField(TEXT("execution"),TEXT("ordered real methods on game thread; isolated Review save; no rendering; not player end-to-end play"));FString Json;FJsonSerializer::Serialize(Report,TJsonWriterFactory<>::Create(&Json));FFileHelper::SaveStringToFile(Json,*(Folder/TEXT("runtime.json")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);FPlatformMisc::RequestExitWithStatus(false,Failures?1:0);};
    Check(P&&Hunter&&HunterLight&&CheckpointMarker,TEXT("fixture_authored_player_hunter_checkpoint"));if(!P||!Hunter||!HunterLight||!CheckpointMarker){Finish();return;}
    Check(FAbyssSaveService::SavePath(this).Contains(TEXT("Automation/Review/")),TEXT("fixture_save_isolated"));
    bMenu=bEnded=bInventory=bAdminOpen=bPauseMenu=false;bHasStarted=true;Health=100;Elapsed=100;Oxygen=150;BatteryRemaining=100;
    P->SetActorLocation(CheckpointPosition+FVector(0,0,70));P->DemoMove=FVector::ZeroVector;
    for(int32 K=0;K<4;++K)Inventory[K]=K==3?2:0;for(bool& R:Repaired)R=false;Cargo->Sync(Inventory);
    Check(FAbyssSaveService::SaveRun(this),TEXT("fixture_baseline_saved"));
    const auto HunterOrigin=Hunter->GetActorTransform();
    auto Reset=[&](){Hunter->SetActorTransform(HunterOrigin);const bool OK=FAbyssSaveService::LoadRun(this);bSmokeTest=false;bAdminOpen=false;Experience->SetPaused(false);DamageCooldown=10000;Experience->LoadGrace=10000;return OK;};
    auto Outside=[&](){P->SetActorLocation(CheckpointPosition+FVector(0,-4000,70));UpdateBuilding();};
    const int32 Part=Sites.IndexOfByPredicate([](const FAbyssSite& S){return S.Kind<3;});
    const int32 Repair=Sites.IndexOfByPredicate([](const FAbyssSite& S){return S.Kind==5;});
    Check(Part!=INDEX_NONE&&Repair!=INDEX_NONE,TEXT("fixture_real_part_and_repair_sites"));if(Part==INDEX_NONE||Repair==INDEX_NONE){Finish();return;}
    Reset();RepairSite=Repair;RepairProgress=3.9f;SalvageSite=Part;bHidden=bInventory=bChasing=true;Memory=3;
    KrakenInvestigateRemaining=8;bKrakenInvestigatingNoise=true;UpdateCreatureAnimation(Hunter,false,false,true);
    EndRun(false,TEXT("CONSISTENCY death"));
    Check(RepairSite==INDEX_NONE&&RepairProgress==0,TEXT("death_cancels_active_repair"));
    Check(SalvageSite==INDEX_NONE,TEXT("death_cancels_salvage"));
    Check(!bChasing&&!bHidden&&!bInventory&&Memory==0,TEXT("death_clears_pursuit_hide_inventory"));
    Check(KrakenInvestigateRemaining==0&&!bKrakenInvestigatingNoise,TEXT("death_cancels_kraken_target"));
    Check(CreatureAnimations.FindChecked(Hunter).AttackEnds<=Elapsed,TEXT("death_clears_attack_lock"));
    const auto DeadAt=Hunter->GetActorLocation();TickHunter(Hunter,HunterLight,Memory,LastKnown,PatrolIndex,1,false);Check(Hunter->GetActorLocation()==DeadAt,TEXT("death_hunter_does_not_move"));
    UpdateCreatureAnimation(Hunter,false,false,true);Check(CreatureAnimations.FindChecked(Hunter).AttackEnds<=Elapsed,TEXT("death_rejects_late_attack_animation"));
    const FString Death=Ending;bSmokeTest=true;EndRun(true,TEXT("late victory"));bSmokeTest=false;
    Check(bEnded&&!bWon&&Ending==Death,TEXT("terminal_outcome_first_event_wins"));
    Reset();Outside();DamageCooldown=0;Experience->LoadGrace=0;Health=35;DamageDiver(35);const float DeadHealth=Health;DamageDiver(35);
    Check(bEnded&&DeadHealth==0&&Health==0,TEXT("lethal_damage_then_duplicate_damage"));
    Check(!FAbyssSaveService::SaveRun(this),TEXT("death_cannot_overwrite_live_save"));
    Reset();BeginEscapeEncounter();StartSubmarineDeparture();EndRun(false,TEXT("cinematic death"));const float EndClock=EscapeClock;TickEscapeEncounter(.1f);
    Check(EscapeClock==EndClock,TEXT("death_cancels_cinematic_updates"));
    Reset();BeginEscapeEncounter();EndRun(false,TEXT("seated death"));const int32 DeadPhase=EscapePhase;StartSubmarineDeparture();Check(EscapePhase==DeadPhase,TEXT("death_rejects_late_departure_input"));
    Reset();BeginEscapeEncounter();StartSubmarineDeparture();EscapePhase=2;EscapeProgress=.95f;EscapeInputClock=1;EndRun(false,TEXT("steering death"));SteerEscape(-1);
    Check(EscapePhase==2&&EscapeProgress==.95f,TEXT("death_rejects_late_steering_input"));
    Reset();BeginEscapeEncounter();StartSubmarineDeparture();EscapePhase=1;EscapeClock=0;EndRun(false,TEXT("skip death"));SkipEscapeShot();
    Check(EscapeClock==0,TEXT("death_rejects_late_skip_input"));
    Check(!BeginEscapeEncounter(),TEXT("death_rejects_new_escape_encounter"));
    // At every boundary the authored source is reused; no duplicate sites are spawned.
    constexpr float SalvageLimit=195.f;
    for(float D:{SalvageLimit-.01f,SalvageLimit,SalvageLimit+.01f})
    {
        Reset();Sites[Part].bUsed=false;const int32 Kind=Sites[Part].Kind;const int32 Before=Inventory[Kind];
        P->SetActorLocation(Sites[Part].Position+FVector(D,0,70));SalvageSite=Part;SalvageTarget=.5f;SalvageTime=.5f*SalvageDuration;
        const double Actual=FVector::Dist2D(P->GetActorLocation(),Sites[Part].Position);SubmitSalvage();
        const bool Expected=Actual<=SalvageLimit;Check(Sites[Part].bUsed==Expected&&Inventory[Kind]==Before+(Expected?1:0),FString::Printf(TEXT("salvage_range_%.2fcm"),D));
        const int32 Once=Inventory[Kind];SubmitSalvage();FinishSalvage(true);Check(Inventory[Kind]==Once,TEXT("salvage_repeated_completion_no_duplicate_" )+FString::SanitizeFloat(D));
        auto R=MakeShared<FJsonObject>();R->SetStringField(TEXT("kind"),TEXT("salvage range"));R->SetNumberField(TEXT("actual_distance_cm"),Actual);R->SetNumberField(TEXT("limit_cm"),SalvageLimit);R->SetBoolField(TEXT("inclusive"),true);R->SetBoolField(TEXT("reward"),Sites[Part].bUsed);Bounds.Add(MakeShared<FJsonValueObject>(R));
    }
    for(float Phase:{.4999f,.5f,.6f,.6001f,1.f})
    {
        Reset();Sites[Part].bUsed=false;P->SetActorLocation(Sites[Part].Position+FVector(0,0,70));SalvageSite=Part;SalvageTarget=.5f;SalvageWindow=.1f;SalvageTime=Phase*SalvageDuration;
        const float ActualPhase=SalvageTime/SalvageDuration;SubmitSalvage();Check(Sites[Part].bUsed==(ActualPhase>=.5f&&ActualPhase<=.6f&&ActualPhase<1.f),TEXT("qte_phase_")+FString::SanitizeFloat(Phase));
    }
    Reset();Outside();DamageCooldown=0;Experience->LoadGrace=0;Health=35;SalvageSite=Part;Sites[Part].bUsed=false;const int32 BeforeDeathReward=Inventory[Sites[Part].Kind];DamageDiver(35);SubmitSalvage();FinishSalvage(true);
    Check(!Sites[Part].bUsed&&Inventory[Sites[Part].Kind]==BeforeDeathReward,TEXT("death_before_qte_has_no_reward"));
    Reset();Inventory[0]=2;Cargo->Sync(Inventory);RepairSite=Repair;RepairProgress=3.99f;EndRun(false,TEXT("death first"));Tick(.02f);
    Check(!Repaired[0]&&Inventory[0]==2,TEXT("death_before_repair_completion_no_commit"));
    Reset();Inventory[0]=2;Cargo->Sync(Inventory);bHasWelder=true;P->SetActorLocation(Sites[Repair].Position+FVector(0,0,70));RepairSite=Repair;RepairProgress=3.99f;Tick(.02f);EndRun(false,TEXT("repair first"));
    Check(Repaired[0]&&Inventory[0]==0,TEXT("repair_before_death_commits_once"));
    Reset();const float PauseAt=Elapsed;OpenPauseMenu();Tick(1);Check(Elapsed==PauseAt,TEXT("pause_freezes_world_time"));ResumeFromPause();
    bInventory=true;const float BagAt=Elapsed;Tick(.1f);Check(Elapsed>BagAt,TEXT("inventory_keeps_world_time_running"));
    Reset();Inventory[0]=2;Cargo->Sync(Inventory);bHasWelder=true;P->SetActorLocation(Sites[Repair].Position+FVector(0,0,70));RepairSite=Repair;RepairProgress=3.99f;Tick(.02f);const bool NaturalStage=Repaired[0]&&!Repaired[1]&&!Repaired[2];
    Reset();bAdminOpen=true;AdminAction(TEXT("stage1"));Check(NaturalStage&&Repaired[0]&&!Repaired[1]&&!Repaired[2]&&RepairSite==INDEX_NONE,TEXT("admin_and_normal_repair_stage_projection"));bAdminOpen=false;
    // Original map hunter position is kept; select an unoccluded radial probe for deterministic range tests.
    Reset();bLight=false;P->bSprinting=false;FAbyssDroneState NoDrone;DroneSupport->Restore(NoDrone);FVector Direction=FVector::ZeroVector;
    const FVector HP=Hunter->GetActorLocation(),Eye=HP+FVector(0,0,Hunter->ActorHasTag(TEXT("AbyssBenthicHunter"))?55:0);
    for(int32 I=0;I<32;++I){const FVector V=FRotator(0,I*11.25f,0).Vector();const FVector At=HP+V*1801;FCollisionQueryParams Q;Q.AddIgnoredActor(P);Q.AddIgnoredActor(Hunter);if(!IsRepairBayPoint(At)&&!GetWorld()->LineTraceTestByChannel(Eye,At,ECC_Visibility,Q)){Direction=V;break;}}
    Report->SetBoolField(TEXT("vision_boundary_available"),!Direction.IsNearlyZero());
    if(!Direction.IsNearlyZero())for(float D:{1799.f,1800.f,1801.f})
    {
        Hunter->SetActorTransform(HunterOrigin);P->SetActorLocation(HP+Direction*D);Memory=0;bHidden=false;LastKnown=FVector::ZeroVector;
        FCollisionQueryParams Q;Q.AddIgnoredActor(P);Q.AddIgnoredActor(Hunter);const bool LOS=!GetWorld()->LineTraceTestByChannel(Eye,P->GetActorLocation(),ECC_Visibility,Q);
        const double Actual=FVector::Dist2D(HP,P->GetActorLocation());const double Time=Elapsed;TickHunter(Hunter,HunterLight,Memory,LastKnown,PatrolIndex,0,false);
        Check(Memory==0,TEXT("authored_hunter_dark_unseen_")+FString::SanitizeFloat(D)); // ST-062 손전등을 끄면 거리와 무관하게 보지 못함
        auto R=MakeShared<FJsonObject>();R->SetStringField(TEXT("actor"),Hunter->GetPathName());R->SetStringField(TEXT("reference"),TEXT("2D actor origins, cm; strict <1800; +/-1cm probe spacing, not gameplay tolerance"));R->SetNumberField(TEXT("requested_cm"),D);R->SetNumberField(TEXT("actual_cm"),Actual);R->SetNumberField(TEXT("elapsed"),Time);R->SetNumberField(TEXT("dt"),0);R->SetNumberField(TEXT("memory_after"),Memory);R->SetBoolField(TEXT("los"),LOS);R->SetStringField(TEXT("path_state"),TEXT("manual collision sweep; no NavMesh request; dt=0 isolates sensing"));Bounds.Add(MakeShared<FJsonValueObject>(R));
    }
    for(float Dt:{2.999f,3.f,3.001f}){Hunter->SetActorTransform(HunterOrigin);bHidden=false;bLight=true;P->SetActorLocation(HP+FVector(0,0,-100000));P->bSprinting=false;Memory=3;LastKnown=HP; /* ST-062 숨기·소등은 즉시 해제, 시야 밖일 때만 3초 기억 */TickHunter(Hunter,HunterLight,Memory,LastKnown,PatrolIndex,Dt,false);Check(FMath::IsNearlyEqual(Memory,FMath::Max(0.f,3-Dt),.0001f),TEXT("memory_expiry_")+FString::SanitizeFloat(Dt));}
    {Hunter->SetActorTransform(HunterOrigin);bHidden=true;bLight=true;Memory=3;LastKnown=HP;TickHunter(Hunter,HunterLight,Memory,LastKnown,PatrolIndex,0.f,false);Check(Memory==0,TEXT("hide_releases_pursuit_immediately"));bHidden=false;
     bLight=false;Memory=3;TickHunter(Hunter,HunterLight,Memory,LastKnown,PatrolIndex,0.f,false);Check(Memory==0,TEXT("light_off_releases_pursuit_immediately"));}
    // These are sensing-isolation probes at the authored enemy, not a simulated NavMesh path.
    Reset();NoDrone=FAbyssDroneState();DroneSupport->Restore(NoDrone);bLight=false;
    auto Protected=[&](const FVector& At){return CityInteriors.ContainsByPredicate([&](const FAbyssCityInterior& Room){const FVector D=At-Room.Center;return Room.bRefuge&&FMath::Abs(D.X)<Room.Extent.X-20&&FMath::Abs(D.Y)<Room.Extent.Y-20&&D.Z<0&&D.Z>-1200;});};
    for(bool RepairNoise:{false,true})for(float Delta:{-1.f,0.f,1.f})
    {
        const float Limit=RepairNoise?4500.f:3500.f;FVector At;
        for(int32 I=0;I<32;++I){At=HP+FRotator(0,I*11.25f,0).Vector()*(Limit+Delta);if(!Protected(At))break;}
        Hunter->SetActorTransform(HunterOrigin);P->SetActorLocation(At);bHidden=true;P->bSprinting=!RepairNoise;Memory=0;
        const double Actual=FVector::Dist2D(HP,At);TickHunter(Hunter,HunterLight,Memory,LastKnown,PatrolIndex,0,RepairNoise);
        Check((Memory>0)==(!Protected(At)&&Actual<Limit),FString::Printf(TEXT("hearing_%s_%+.0fcm"),RepairNoise?TEXT("repair45m"):TEXT("sprint35m"),Delta));
        auto R=MakeShared<FJsonObject>();R->SetStringField(TEXT("kind"),RepairNoise?TEXT("repair hearing"):TEXT("sprint hearing"));R->SetNumberField(TEXT("actual_cm"),Actual);R->SetNumberField(TEXT("limit_cm"),Limit);R->SetNumberField(TEXT("elapsed"),Elapsed);R->SetBoolField(TEXT("refuge"),Protected(At));R->SetNumberField(TEXT("memory_after"),Memory);R->SetStringField(TEXT("path_state"),TEXT("dt0, manual sweep sensing only, enemy origin unchanged"));Bounds.Add(MakeShared<FJsonValueObject>(R));
    }
    P->bSprinting=false;bHidden=false;bLight=true;BatteryRemaining=120;P->Flashlight->SetVisibility(true);P->Flashlight->UpdateComponentToWorld();
    const FVector LampOffset=P->Flashlight->GetComponentLocation()-P->GetActorLocation();FVector LampDirection=FVector::ZeroVector;
    for(int32 I=0;I<64;++I){const FVector V=FRotator(0,I*5.625f,0).Vector();P->SetActorLocation(Eye+V*4799-LampOffset);P->Flashlight->UpdateComponentToWorld();if(PlayerLightVisible(Hunter,Eye)){LampDirection=V;break;}}
    Report->SetBoolField(TEXT("flashlight_boundary_available"),!LampDirection.IsNearlyZero());
    if(!LampDirection.IsNearlyZero())for(float D:{4799.f,4800.f,4801.f})
    {
        P->SetActorLocation(Eye+LampDirection*D-LampOffset);P->Flashlight->UpdateComponentToWorld();const double Actual=FVector::Dist(Eye,P->Flashlight->GetComponentLocation());
        FCollisionQueryParams Q;Q.AddIgnoredActor(P);Q.AddIgnoredActor(Hunter);const bool LOS=!GetWorld()->LineTraceTestByChannel(Eye,P->Flashlight->GetComponentLocation(),ECC_Visibility,Q);
        const bool Visible=PlayerLightVisible(Hunter,Eye);Check(Visible==(LOS&&Actual<=4800),TEXT("flashlight_source_range_")+FString::SanitizeFloat(D));
        auto R=MakeShared<FJsonObject>();R->SetStringField(TEXT("kind"),TEXT("flashlight source range"));R->SetNumberField(TEXT("actual_3d_cm"),Actual);R->SetNumberField(TEXT("actor_origin_2d_cm"),FVector::Dist2D(HP,P->GetActorLocation()));R->SetBoolField(TEXT("source_visible"),Visible);R->SetBoolField(TEXT("los"),LOS);R->SetNumberField(TEXT("elapsed"),Elapsed);R->SetStringField(TEXT("reference"),TEXT("observer eye to actual lamp component source; <=4800cm; separate origin-distance vision gate"));Bounds.Add(MakeShared<FJsonValueObject>(R));
    }
    if(ExplorationHomes.Contains(Hunter))for(float D:{5999.f,6000.f,6001.f})
    {
        Hunter->SetActorTransform(HunterOrigin);FVector At;
        for(int32 I=0;I<32;++I){At=HP+FRotator(0,I*11.25f,0).Vector()*D;if(!Protected(At))break;}
        P->SetActorLocation(At);bHidden=false;bLight=true;P->bSprinting=false;Memory=3; /* ST-062 시야(48m) 밖, 숨지 않은 상태에서 거리 차단만 확인 */
        const double Actual=FVector::Dist2D(HP,At);TickHunter(Hunter,HunterLight,Memory,LastKnown,PatrolIndex,0,false);
        Check(Memory==((Actual>6000||Protected(At))?0:3),TEXT("home_simulation_cutoff_")+FString::SanitizeFloat(D));
        auto R=MakeShared<FJsonObject>();R->SetStringField(TEXT("kind"),TEXT("authored-home early out"));R->SetNumberField(TEXT("actual_cm"),Actual);R->SetNumberField(TEXT("memory_after"),Memory);R->SetNumberField(TEXT("elapsed"),Elapsed);R->SetStringField(TEXT("reference"),TEXT("player-to-enemy2D >6000cm, not enemy-to-home leash"));Bounds.Add(MakeShared<FJsonValueObject>(R));
    }
    for(float Time:{3.999f,4.f,4.001f})
    {
        Reset();Inventory[0]=2;Cargo->Sync(Inventory);bHasWelder=true;P->SetActorLocation(Sites[Repair].Position+FVector(0,0,70));RepairSite=Repair;RepairProgress=0;Tick(Time);
        Check(Repaired[0]==(Time>=4)&&Inventory[0]==(Time>=4?0:2),TEXT("repair_completion_time_")+FString::SanitizeFloat(Time));
    }
    Reset();Sites[Part].bUsed=false;P->SetActorLocation(Sites[Part].Position+FVector(0,0,70));SalvageSite=Part;SalvageTarget=.5f;SalvageTime=.5f*SalvageDuration;const int32 BeforeItem=Inventory[Sites[Part].Kind];SubmitSalvage();EndRun(false,TEXT("item first"));
    Check(Sites[Part].bUsed&&Inventory[Sites[Part].Kind]==BeforeItem+1,TEXT("item_before_death_reward_once"));
    Reset();const float OldHealth=Health;const FString Save=FAbyssSaveService::SavePath(this);FString Valid;FFileHelper::LoadFileToString(Valid,*Save);FFileHelper::SaveStringToFile(TEXT("{broken"),*Save);const bool Rejected=!FAbyssSaveService::LoadRun(this);FFileHelper::SaveStringToFile(Valid,*Save);
    Check(Rejected&&Health==OldHealth&&!bEnded,TEXT("malformed_load_does_not_commit_state"));
    Reset();auto Snapshot=[&](int32 Cycle){int32 Actors=0,Components=0;for(TActorIterator<AActor> It(GetWorld());It;++It)if(IsValid(*It)&&!It->IsActorBeingDestroyed()){++Actors;TArray<UActorComponent*> C;It->GetComponents(C);Components+=C.Num();}auto R=MakeShared<FJsonObject>();R->SetNumberField(TEXT("cycle"),Cycle);R->SetNumberField(TEXT("live_actors"),Actors);R->SetNumberField(TEXT("actor_components"),Components);R->SetNumberField(TEXT("process_rss_mb"),FPlatformMemory::GetStats().UsedPhysical/(1024.*1024));Resources.Add(MakeShared<FJsonValueObject>(R));return Actors;};
    FAbyssDroneState Chosen;Chosen.bRecovered=true;Chosen.Candidates={0,2,3};Chosen.Reasons={TEXT("fixture"),TEXT("fixture"),TEXT("fixture")};Chosen.Selected=3;DroneSupport->Restore(Chosen);Check(FAbyssSaveService::SaveRun(this),TEXT("repeat_fixture_drone_save"));const int32 InitialActors=Snapshot(0);
    bool Repeated=true;for(int32 Cycle=1;Cycle<=12;++Cycle){Repeated&=FAbyssSaveService::LoadRun(this);Snapshot(Cycle);}
    Check(Repeated&&Snapshot(13)==InitialActors,TEXT("twelve_restores_no_live_actor_accumulation"));
    GetWorldTimerManager().ListTimers();Report->SetStringField(TEXT("unverified"),TEXT("long-run/VRAM; exact Slate widgets/input subscription counts; sound listening; real map travel; full admin equivalence; collision/attack visual tolerance; 35/45/48/60m boundaries pending rendered run"));
    Finish();
}
// [AI] 끝
