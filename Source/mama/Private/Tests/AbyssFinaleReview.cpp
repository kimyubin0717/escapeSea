#include "Components/InstancedStaticMeshComponent.h"
#include "Game/AbyssGameMode.h"
#include "Game/AbyssExperienceComponent.h"
#include "Status/AbyssConditionsComponent.h"
#include "Characters/AbyssDiver.h"
#include "Characters/AbyssBlendAnimInstance.h"
#include "Player/AbyssController.h"
#include "UI/AbyssUIComponent.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SplineMeshComponent.h"
#include "Framework/Application/SlateApplication.h"
#include "Input/Events.h"
#include "Components/SphereComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "UnrealClient.h"
#include "ShaderCompiler.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

// Uses normal movement/collision and the live UI bridge, with isolated review saves.
void AAbyssGameMode::RunFinaleReview(float Dt)
{
    static int32 Stage=-1,Leg=0,Failures=0,Side=-1;
    static float Clock=0,Warmup=0,LegClock=0,ShotClock=0;
    static bool Shot=false;
    static bool SawAttack=false;
    static TArray<FVector> Route;
    static auto Checks=MakeShared<FJsonObject>();
    static TArray<TSharedPtr<FJsonValue>> Samples;
    static TArray<TSharedPtr<FJsonValue>> FilmFrames;
    static float FilmClock=0,LastFilm=-1,BeaconFilm=0,LastBeaconShot=-1;
    const bool Film=FParse::Param(FCommandLine::Get(),TEXT("AbyssFinaleFilm"));
    const FString Folder=FPaths::ProjectSavedDir()/TEXT("Automation/Review/FinaleReview");
    auto* P=Cast<AAbyssDiver>(UGameplayStatics::GetPlayerPawn(this,0));
    auto* PC=Cast<AAbyssController>(UGameplayStatics::GetPlayerController(this,0));
    if(!P||!PC||!PC->GameUI||!PC->GameUI->IsConnected()||!SubmarineHull)return;
    auto Check=[&](bool OK,const FString& Name){Checks->SetBoolField(Name,OK);if(!OK)++Failures;UE_LOG(LogTemp,Display,TEXT("FINALE_CHECK %s %s"),OK?TEXT("PASS"):TEXT("FAIL"),*Name);};
    auto Capture=[&](const TCHAR* Name){if(!Film)FScreenshotRequest::RequestScreenshot(Folder/Name,true,false);};
    auto Next=[&](){++Stage;Clock=0;Shot=false;};
    auto Finish=[&](){
        auto R=MakeShared<FJsonObject>();R->SetNumberField(TEXT("failures"),Failures);R->SetObjectField(TEXT("checks"),Checks);R->SetArrayField(TEXT("samples"),Samples);R->SetArrayField(TEXT("film_frames"),FilmFrames);
        FString Text;FJsonSerializer::Serialize(R,TJsonWriterFactory<>::Create(&Text));FFileHelper::SaveStringToFile(Text,*(Folder/TEXT("runtime.json")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        FPlatformMisc::RequestExitWithStatus(false,Failures?1:0);
    };
    if(Stage<0){
        Warmup+=Dt;if(Warmup<2||(Warmup<90&&GShaderCompilingManager&&GShaderCompilingManager->GetNumRemainingJobs()>0))return;
        IFileManager::Get().MakeDirectory(*Folder,true);Stage=0;return;
    }
    Clock+=Dt;DamageCooldown=10000;P->DemoMove=FVector::ZeroVector;Conditions->Reset();
    if(Film&&EscapeCamera&&Stage>=3&&Stage<=8){
        FilmClock+=Dt;
        if(FilmClock-LastFilm>=.125f){
            LastFilm=FilmClock;const FString Name=FString::Printf(TEXT("film-%05d.png"),FilmFrames.Num());
            auto Row=MakeShared<FJsonObject>();Row->SetStringField(TEXT("file"),Name);Row->SetNumberField(TEXT("time"),FilmClock);Row->SetNumberField(TEXT("phase"),EscapePhase);Row->SetNumberField(TEXT("phase_time"),EscapeClock);Row->SetStringField(TEXT("camera"),EscapeCamera->GetActorLocation().ToString());
            if(PC->PlayerCameraManager)Row->SetNumberField(TEXT("fade"),PC->PlayerCameraManager->FadeAmount);
            if(EscapeKraken)if(auto* Blend=Cast<UAbyssBlendAnimInstance>(EscapeKraken->GetAnimInstance())){Row->SetStringField(TEXT("clip"),GetNameSafe(Blend->Current()));Row->SetBoolField(TEXT("loop"),Blend->bToLoop);Row->SetNumberField(TEXT("blend"),Blend->Alpha);}
            FilmFrames.Add(MakeShared<FJsonValueObject>(Row));FScreenshotRequest::RequestScreenshot(Folder/Name,true,false);
        }
    }
    if(Stage==0&&Film&&BeaconFilm<3.2f&&InteriorDressing){
        // ST-054: 정비소 입구 표지의 번쩍임을 실제 시간으로 촬영(phase -1, FFmpeg film_check --phase -1).
        static TWeakObjectPtr<ACameraActor> BeaconCam;
        const auto* Bay=CityInteriors.FindByPredicate([](const FAbyssCityInterior& R){return R.Roof&&R.Roof->ActorHasTag(TEXT("AbyssInterior_RepairBay"));});
        if(Bay&&!BeaconCam.IsValid())
        {
            BeaconCam=GetWorld()->SpawnActor<ACameraActor>();const FVector Eye=Bay->Entrance+FVector(1300,-1700,520);
            BeaconCam->SetActorLocation(Eye);BeaconCam->SetActorRotation((Bay->Entrance+FVector(0,0,220)-Eye).Rotation());PC->SetViewTarget(BeaconCam.Get());
        }
        bMenu=false;BeaconFilm+=Dt;
        if(BeaconFilm>.4f&&BeaconFilm-LastBeaconShot>=.1f)
        {
            LastBeaconShot=BeaconFilm;const FString Name=FString::Printf(TEXT("film-%05d.png"),FilmFrames.Num());
            auto Row=MakeShared<FJsonObject>();Row->SetStringField(TEXT("file"),Name);Row->SetNumberField(TEXT("time"),BeaconFilm);Row->SetNumberField(TEXT("phase"),-1);Row->SetNumberField(TEXT("pulse"),BeaconPulse);
            FilmFrames.Add(MakeShared<FJsonValueObject>(Row));FScreenshotRequest::RequestScreenshot(Folder/Name,true,false);
        }
        if(BeaconFilm>=3.2f){PC->SetViewTarget(P);Clock=0;}
        return;
    }
    if(Stage==0){
        if(!Shot&&Clock>.7f){Capture(TEXT("ui-title.png"));Shot=true;}
        if(Clock<1.3f)return;
        bMenu=false;bEnded=false;bInventory=false;bHasStarted=true;bLight=true;Oxygen=OxygenCapacity;Health=100;
        const auto* Bay=CityInteriors.FindByPredicate([](const FAbyssCityInterior& R){return R.Roof&&R.Roof->ActorHasTag(TEXT("AbyssInterior_RepairBay"));});
        if(!Bay){Check(false,TEXT("bay_found"));Finish();return;}
        const float X=Bay->Center.X,Y=Bay->Center.Y;
        Route={FVector(X+820,Y-780,74),FVector(X+820,Y+950,74),FVector(X-750,Y+950,74),FVector(X-750,Y-850,74),FVector(X+820,Y-850,74),FVector(X,Y-850,74),FVector(X,Y-1600,74),FVector(X,Y-850,74),FVector(X+820,Y-780,74),FVector(X+Bay->Extent.X+220,Y-780,74)};
        for(int32 D=0;D<BayDoors.Num();++D){BayDoors[D].bClosed=false;BayDoors[D].Alpha=0;PoseBayDoor(D);}   // ST-063 문을 열고 걷는다
        P->SetActorLocation(FVector(X+Bay->Extent.X+220,Y-780,74));P->ViewYaw=180;P->EyePitch=-10;P->Orbit(0);PC->SetViewTarget(P);
        Next();if(FParse::Param(FCommandLine::Get(),TEXT("AbyssFinaleShots")))Stage=2;return;
    }
    if(Stage==1){
        LegClock+=Dt;P->DemoMove=Route[Leg]-P->GetActorLocation();
        if(!Shot&&Clock>.8f){Capture(TEXT("bay-entry.png"));Shot=true;}
        if(P->DemoMove.Size2D()<32||LegClock>14){
            const bool Arrived=P->DemoMove.Size2D()<32;Check(Arrived,FString::Printf(TEXT("walk_bay_route_%d"),Leg));
            if(!Arrived){FHitResult Hit;FCollisionQueryParams Q;Q.AddIgnoredActor(P);GetWorld()->SweepSingleByChannel(Hit,P->GetActorLocation(),Route[Leg],FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(36),Q);UE_LOG(LogTemp,Display,TEXT("FINALE_ROUTE_BLOCK %s at %s"),*GetNameSafe(Hit.GetActor()),*P->GetActorLocation().ToString());P->SetActorLocation(Route[Leg]);}
            P->DemoMove=FVector::ZeroVector;LegClock=0;++Leg;
            if(Leg==2)Capture(TEXT("bay-service-aisle.png"));if(Leg==4)Capture(TEXT("bay-rear-aisle.png"));
            if(Leg==Route.Num()){Next();return;}
        }return;
    }
    if(Stage==2){
        bInventory=true;
        if(!Shot&&Clock>.7f){Capture(TEXT("ui-inventory.png"));Shot=true;}
        if(Clock<1.3f)return;bInventory=false;
        for(int32 I=0;I<3;++I)Repaired[I]=true;UpdateSubmarineModel();
        P->SetActorLocation(FVector(SubmarineHull->Bounds.Origin.X+SubmarineHull->Bounds.BoxExtent.X+90,SubmarineHull->Bounds.Origin.Y,88));UpdateBuilding();
        TArray<AActor*> Cabins;UGameplayStatics::GetAllActorsWithTag(this,TEXT("AbyssMk2Cabin"),Cabins);
        Check(Cabins.Num()==1&&Cabins[0]->GetActorLocation().Equals(SubmarineHull->GetOwner()->GetActorLocation(),.1),TEXT("one_cabin_aligned_inside_hull"));
        Check(InteractionTarget()==HarborHatchIndex,TEXT("boarding_available_beside_hull_without_exit_marker"));Interact();
        Check(EscapePhase==4&&!bEnded,TEXT("E_boards_first_person_without_instant_win"));
        const FVector Docked=EscapeVessels[0]->GetActorLocation();TickEscapeEncounter(2);
        Check(EscapeVessels[0]->GetActorLocation()==Docked&&EscapePhase==4,TEXT("cockpit_waits_for_departure_input"));
        Check(BeginEscapeEncounter(),TEXT("boarding_starts_encounter"));Check(EscapeGrips.Num()==2&&EscapeKraken,TEXT("kraken_and_grips_present"));
        Next();return;
    }
    if(Stage==3){
        if(EscapePhase==1&&EscapeClock>=EscapeGrabStart+.55f&&EscapeKraken)if(auto* Blend=Cast<UAbyssBlendAnimInstance>(EscapeKraken->GetAnimInstance()))if(const auto* Anim=CreatureAnimations.Find(RoamingKraken))SawAttack|=Blend->Current()==Anim->Attack&&!Blend->bToLoop;
        if(EscapePhase==4){if(!Shot&&Clock>.7f){Capture(TEXT("pilot-ready.png"));Shot=true;}if(Clock<1.3f)return;FSlateApplication::Get().ProcessKeyDownEvent(FKeyEvent(EKeys::F,FModifierKeysState(),0,false,0,0));Check(EscapePhase==1,TEXT("first_F_key_starts_departure_through_Slate"));Shot=false;Clock=0;return;}
        ShotClock+=Dt;
        if(ShotClock>.8f){ShotClock=0;auto R=MakeShared<FJsonObject>();R->SetNumberField(TEXT("phase"),EscapePhase);R->SetNumberField(TEXT("time"),EscapeClock);R->SetStringField(TEXT("camera"),EscapeCamera->GetActorLocation().ToString());R->SetNumberField(TEXT("fov"),EscapeCamera->GetCameraComponent()->FieldOfView);if(EscapeKraken){R->SetStringField(TEXT("kraken_center"),EscapeKraken->Bounds.Origin.ToString());R->SetStringField(TEXT("kraken_extent"),EscapeKraken->Bounds.BoxExtent.ToString());R->SetStringField(TEXT("kraken_scale"),EscapeKraken->GetComponentScale().ToString());}Samples.Add(MakeShared<FJsonValueObject>(R));
            if(EscapePhase==1)Capture(*FString::Printf(TEXT("departure-%02d.png"),Samples.Num()));}
        if(EscapePhase!=2)return;
        Check(SawAttack,TEXT("capture_uses_one_shot_attack_after_approach"));
        const auto* HoldBlend=EscapeKraken?Cast<UAbyssBlendAnimInstance>(EscapeKraken->GetAnimInstance()):nullptr;
        Check(EscapeGrabClip&&HoldBlend&&HoldBlend->Current()==EscapeGrabClip&&HoldBlend->bToLoop,TEXT("held_submarine_uses_original_grab_loop"));
        Check(EscapeGrips[0]->IsVisible()&&EscapeGrips[1]->IsVisible(),TEXT("capture_closes_both_tentacles"));
        Check(EscapeGripRoots.Num()==2&&EscapeGripRoots[0]->IsVisible()&&EscapeGripRoots[1]->IsVisible(),TEXT("both_tentacles_have_body_connections"));
        bool Sealed=true;for(AActor* A:EscapeVessels)if(A->ActorHasTag(TEXT("AbyssMk2Attachment"))){auto* Parent=A->GetAttachParentActor();auto* Mount=Parent?Cast<UStaticMeshComponent>(Parent->GetRootComponent()):nullptr;FTransform Expected=Mount?Mount->GetSocketTransform(A->GetAttachParentSocketName()):FTransform::Identity;if(Mount){Expected.SetScale3D(Mount->GetComponentScale());Expected.SetRotation(Mount->GetComponentQuat());}Sealed&=Mount&&A->GetActorTransform().Equals(Expected,.2f);}
        Check(Sealed,TEXT("no_open_panels_float_beside_departing_hull"));
        Next();return;
    }
    if(Stage==4){
        if(!Shot&&Clock>.7f){Capture(TEXT("steering-cabin.png"));Shot=true;}
        if(Clock<1.3f)return;
        OpenPauseMenu();const float Before=EscapeClock;TickEscapeEncounter(0);Check(EscapeClock==Before&&bMenu,TEXT("escape_pause_preserves_time"));ResumeFromPause();
        EscapeTimeLeft=.01f;Next();return;
    }
    if(Stage==5){
        // Failed steering: the arms crush the hull, blood spills, and the run ends in death (no retry).
        if(EscapePhase==5){if(!Shot&&EscapeClock>1.9f){Check(EscapeBlood&&EscapeBlood->IsVisible(),TEXT("timeout_crushes_hull_with_blood"));Capture(TEXT("steering-crush.png"));Shot=true;}return;}
        if(!bEnded)return;
        static float DeadClock=-1;if(DeadClock<0){Check(!bWon&&Ending.Contains(TEXT("짓눌")),TEXT("crush_ends_run_as_death"));DeadClock=Clock;}
        // The death caption fades in over 2.6 s.
        if(Clock<DeadClock+3.f)return;DeadClock=-1;Capture(TEXT("ui-crush-death.png"));
        bEnded=false;EscapePhase=2;EscapeClock=0;EscapeProgress=0;EscapeTimeLeft=18;EscapeLastSide=0;Next();return;
    }
    if(Stage==6){
        if(EscapePhase==2&&Clock>.12f){PC->GameUI->HandleAction(Side<0?TEXT("escape_left"):TEXT("escape_right"),TEXT(""));Side=-Side;Clock=0;}
        if(EscapePhase!=3)return;Check(true,TEXT("ui_steering_bridge_releases_grip"));Next();return;
    }
    if(Stage==7){
        if(EscapePhase==3&&!Shot&&EscapeClock>.8f){const auto* Blend=EscapeKraken?Cast<UAbyssBlendAnimInstance>(EscapeKraken->GetAnimInstance()):nullptr;const auto* Anim=CreatureAnimations.Find(RoamingKraken);Check(Blend&&Anim&&Blend->Current()==Anim->Movement&&Blend->bToLoop,TEXT("release_blends_back_to_swimming"));}
        if(EscapePhase==3&&!Shot&&EscapeClock>.8f){Capture(TEXT("release.png"));Shot=true;}
        if(!bEnded)return;Check(bWon&&bEscapeEncounterComplete,TEXT("release_reaches_victory"));Check(PC->PlayerCameraManager&&PC->PlayerCameraManager->FadeAmount>.99f,TEXT("victory_video_starts_from_black_cut"));Next();return;
    }
    if(Stage==8){
        if(!Shot&&Clock>.8f){Capture(TEXT("ui-victory.png"));Shot=true;}
        if(Clock<(Film?8.4f:1.4f))return;ResetEscapeEncounter();Check(!P->IsHidden()&&P->GetActorEnableCollision(),TEXT("reset_restores_player"));Check(PC->PlayerCameraManager&&PC->PlayerCameraManager->FadeAmount<.01f,TEXT("reset_clears_cinematic_fade"));
        bEnded=false;bWon=false;Check(BeginEscapeEncounter(),TEXT("second_boarding_works"));Check(EscapePhase==4,TEXT("second_boarding_waits_for_F"));FSlateApplication::Get().ProcessKeyDownEvent(FKeyEvent(EKeys::F,FModifierKeysState(),0,false,0,0));Check(EscapePhase==1&&EscapeClock==0,TEXT("immediate_F_before_CEF_state_update_is_not_lost"));SkipEscapeShot();TickEscapeEncounter(.01f);Check(EscapePhase==2,TEXT("skip_still_requires_steering"));ResetEscapeEncounter();Finish();
    }
}
