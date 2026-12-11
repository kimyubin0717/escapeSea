#include "Game/AbyssGameMode.h"
#include "Characters/AbyssDiver.h"
#include "Characters/AbyssBlendAnimInstance.h"
#include "Drone/AbyssDroneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerInput.h"
#include "InputKeyEventArgs.h"
#include "InputCoreTypes.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "UnrealClient.h"
#include "ShaderCompiler.h"
#include "Game/AbyssExperienceComponent.h"
#include "Player/AbyssController.h"
#include "UI/AbyssUIComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Components/SpotLightComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

void AAbyssGameMode::RunRepairSenseReview(float Dt)
{
    if(FParse::Param(FCommandLine::Get(),TEXT("AbyssDiverComfortReview"))){RunDiverComfortReview(Dt);return;}
    if(FParse::Param(FCommandLine::Get(),TEXT("AbyssThreatReview"))){RunThreatReview(Dt);return;}
    if(FParse::Param(FCommandLine::Get(),TEXT("AbyssFinaleReview"))){RunFinaleReview(Dt);return;}
    static bool Started=false,KeyDown=false,Preloaded=false,HunterShot=false;
    static float Warmup=0;
    static float Clock=0,ChangedAt=0,PressedAt=-10,OutsideAt=-1,ZeroAt=-1,HunterAt=-1;
    static float AirBefore=80,HealthBefore=100,ReturnAt=-1,ReturnMaxStep=0,ReturnHomeBefore=-1,PreviousMoveDt=.016f;
    static float AimAt=-1,AimRemaining=0;
    static FVector PreviousResident;
    static int32 LastStage=0,Captured=-1,Presses=0,Failures=0;
    static FVector RepairAt,BayAt,Outside,EnemyStart;
    static ACameraActor* Camera=nullptr;
    static FAbyssHunter* Resident=nullptr;
    static TArray<TSharedPtr<FJsonValue>> Stages;
    static TArray<TSharedPtr<FJsonValue>> FilmFrames;
    static float NextFilmFrame=0.f;
    static int32 FramedStages=0;
    static const bool bFilm=FParse::Param(FCommandLine::Get(),TEXT("AbyssFinaleFilm"));
    static TSharedPtr<FJsonObject> Checks=MakeShared<FJsonObject>();
    auto* P=Cast<AAbyssDiver>(UGameplayStatics::GetPlayerPawn(this,0));
    auto* PC=UGameplayStatics::GetPlayerController(this,0);
    if(!P||!PC||!PC->PlayerInput||!SubmarineHull)return;
    if(!Preloaded)
    {
        for(const TCHAR* Name:{TEXT("SM_Sub2_Repaired"),TEXT("SM_Sub2_Interior_Repaired")})
            LoadObject<UStaticMesh>(nullptr,*(FString(TEXT("/Game/IntegratedCity/NautilusMk2/Meshes/"))+Name));
        Preloaded=true;
    }
    if(!Started&&GShaderCompilingManager&&GShaderCompilingManager->GetNumRemainingJobs()>0&&Warmup<90){Warmup+=Dt;return;}
    const FString Folder=FPaths::ProjectSavedDir()/TEXT("Automation/Review/RepairSenseReview");
    auto Check=[&](bool Good,const TCHAR* Name){Checks->SetBoolField(Name,Good);if(!Good)++Failures;UE_LOG(LogTemp,Display,TEXT("REPAIR_SENSE_CHECK %s %s"),Good?TEXT("PASS"):TEXT("FAIL"),Name);};
    auto Finish=[&]()
    {
        auto Report=MakeShared<FJsonObject>();Report->SetNumberField(TEXT("failures"),Failures);Report->SetNumberField(TEXT("e_presses"),Presses);
        Report->SetArrayField(TEXT("stages"),Stages);Report->SetObjectField(TEXT("checks"),Checks.ToSharedRef());
        Report->SetArrayField(TEXT("film_frames"),FilmFrames);
        FString Text;FJsonSerializer::Serialize(Report,TJsonWriterFactory<>::Create(&Text));
        FFileHelper::SaveStringToFile(Text,*(Folder/TEXT("runtime.json")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        UE_LOG(LogTemp,Display,TEXT("REPAIR_SENSE_CHECK %s completed"),Failures?TEXT("FAIL"):TEXT("PASS"));
        FPlatformMisc::RequestExitWithStatus(false,Failures?1:0);
    };
    if(!Started)
    {
        IFileManager::Get().MakeDirectory(*Folder,true);
        const auto* Bay=CityInteriors.FindByPredicate([](const FAbyssCityInterior& R){return R.Roof&&R.Roof->ActorHasTag(TEXT("AbyssInterior_RepairBay"));});
        if(!Bay){Check(false,TEXT("repair_bay_found"));Finish();return;}
        BayAt=FVector(Bay->Center.X,Bay->Center.Y,74);
        Outside=FVector(Bay->Center.X+Bay->Extent.X+250,Bay->Center.Y,74);
        for(int32 K=0;K<3;++K){Repaired[K]=false;Inventory[K]=2;}
        bMenu=false;bEnded=false;bInventory=false;bHidden=false;bHasWelder=true;RepairSite=INDEX_NONE;RepairProgress=0;Oxygen=80;Health=40;BatteryRemaining=20;
        UpdateSubmarineModel();
        const FBox Bounds=SubmarineHull->Bounds.GetBox();const FVector Center=Bounds.GetCenter(),Extent=Bounds.GetExtent();
        bool Found=false;
        for(FVector Candidate:{FVector(Center.X+Extent.X+145,Center.Y,74),FVector(Center.X-Extent.X-145,Center.Y,74),FVector(Center.X,Center.Y+Extent.Y+145,74),FVector(Center.X,Center.Y-Extent.Y-145,74)})
        {
            P->SetActorLocation(Candidate);const int32 Target=InteractionTarget();
            if(Sites.IsValidIndex(Target)&&Sites[Target].Kind==5&&IsInRepairBay()){RepairAt=Candidate;Found=true;break;}
        }
        if(!Found){Check(false,TEXT("hull_e_target_found"));Finish();return;}
        Camera=GetWorld()->SpawnActor<ACameraActor>();Camera->GetCameraComponent()->FieldOfView=65;
        P->ViewYaw=(Center-RepairAt).Rotation().Yaw;P->EyePitch=0.f;P->Orbit(0.f);
        PC->SetViewTarget(P);
        Started=true;
    }
    Clock+=Dt;DamageCooldown=10000;P->DemoMove=FVector::ZeroVector;
    if(AimAt>=0)
    {
        if(Clock-AimAt<.7f)return;
        const auto* Blend=Cast<UAbyssBlendAnimInstance>(P->DiverMesh->GetAnimInstance());
        Check(P->DiverMesh->bPauseAnims&&FMath::IsNearlyEqual(P->ActionRemaining,AimRemaining,.001f)&&Blend&&Blend->ToTime<.08f,TEXT("aiming_pauses_pickup_pose_and_action_clock_together"));
        DroneSupport->bAiming=false;Finish();return;
    }
    if(Clock>75){Check(false,TEXT("review_timeout"));Finish();return;}
    if(KeyDown&&Clock-PressedAt>.1f){PC->PlayerInput->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::E,IE_Released,0));KeyDown=false;}
    const int32 Stage=NextRepairStage();
    if(Stage!=LastStage){LastStage=Stage;ChangedAt=Clock;}
    if(OutsideAt<0)
    {
        P->SetActorLocation(RepairAt);
        if(bFilm && Clock>=NextFilmFrame)
        {
            const FString File=FString::Printf(TEXT("repair-film-%03d.png"),FilmFrames.Num());
            FScreenshotRequest::RequestScreenshot(Folder/File,true,false);
            auto Frame=MakeShared<FJsonObject>();
            Frame->SetStringField(TEXT("file"),File);
            Frame->SetNumberField(TEXT("phase"),Stage);
            Frame->SetNumberField(TEXT("time"),Clock);
            FilmFrames.Add(MakeShared<FJsonValueObject>(Frame));
            NextFilmFrame=Clock+.16f;
        }
        if(Stage<3 && RepairSite!=INDEX_NONE && RepairProgress>.45f && !(FramedStages&(1<<Stage)))
        {
            int32 W=0,H=0;
            PC->GetViewportSize(W,H);
            const FBox Box=SubmarineHull->Bounds.GetBox();
            const FVector Eye=PC->PlayerCameraManager->GetCameraLocation();
            bool bFits=W>0 && H>0 && IsRepairBayPoint(Eye) && FVector::Dist(Eye,P->Camera->GetComponentLocation())>300.f;
            for(float X:{0.f,1.f})for(float Y:{0.f,1.f})for(float Z:{0.f,1.f})
            {
                FVector2D Screen;
                const FVector Corner=Box.Min+(Box.Max-Box.Min)*FVector(X,Y,Z);
                bFits=PC->ProjectWorldLocationToScreen(Corner,Screen) && Screen.X>=0 && Screen.X<=W && Screen.Y>=0 && Screen.Y<=H && bFits;
            }
            Check(bFits&&!P->DiverMesh->bOwnerNoSee&&!P->FPArms->IsVisible(),TEXT("repair_uses_quarter_view_with_hull_in_frame"));
            FramedStages|=1<<Stage;
        }
        if(Clock-ChangedAt>.7f&&Captured<Stage)
        {
            auto Row=MakeShared<FJsonObject>();Row->SetNumberField(TEXT("stage"),Stage);Row->SetStringField(TEXT("hull"),GetNameSafe(SubmarineHull->GetStaticMesh()));
            Row->SetBoolField(TEXT("air_safe"),IsInRepairBay());Row->SetNumberField(TEXT("oxygen"),Oxygen);
            TArray<AActor*> Cabins;UGameplayStatics::GetAllActorsWithTag(this,TEXT("AbyssMk2Cabin"),Cabins);
            auto* Cabin=Cabins.IsEmpty()?nullptr:Cabins[0]->FindComponentByClass<UStaticMeshComponent>();
            Check(Cabin&&Cabin->GetStaticMesh()->GetName().EndsWith(TEXT("_Repaired"))==Repaired[0],TEXT("cabin_matches_power_stage"));
            Check(SubmarineHull->GetStaticMesh()->GetName().EndsWith(TEXT("_Repaired"))==Repaired[1],TEXT("hull_matches_hull_stage"));
            Row->SetStringField(TEXT("cabin"),Cabin?GetNameSafe(Cabin->GetStaticMesh()):TEXT("MISSING"));
            TInlineComponentArray<UPointLightComponent*> Lamps(SubmarineHull->GetOwner());
            for(auto* Lamp:Lamps)
                if(Lamp->GetFName()==TEXT("RepairPowerLight")||Lamp->GetFName()==TEXT("RepairDriveLight"))
                {const bool Power=Lamp->GetFName()==TEXT("RepairPowerLight");Row->SetBoolField(Power?TEXT("power_light"):TEXT("drive_light"),Lamp->IsVisible());Check(Lamp->IsVisible()==(Power?Repaired[0]:Repaired[2]),TEXT("repair_lights_match_stage"));}
            Stages.Add(MakeShared<FJsonValueObject>(Row));Captured=Stage;
            FScreenshotRequest::RequestScreenshot(Folder/FString::Printf(TEXT("repair-stage-%d.png"),Stage),true,false);
        }
        if(Stage<3&&RepairSite==INDEX_NONE&&Clock-ChangedAt>1.5f&&Clock-PressedAt>1)
        {PC->PlayerInput->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::E,IE_Pressed,1));PressedAt=Clock;KeyDown=true;++Presses;}
        if(Stage==3&&Clock-ChangedAt>1.5f)
        {
            Check(Presses==3&&Stages.Num()==4,TEXT("three_e_repairs_present_four_states"));
            Check(FramedStages==7 && FVector::Dist(PC->PlayerCameraManager->GetCameraLocation(),P->Camera->GetComponentLocation())<10.f,
                TEXT("repair_view_returns_to_first_person"));
            Check(Oxygen>80.f&&Oxygen<=OxygenCapacity&&Health>40.f&&Health<=100.f&&BatteryRemaining>20.f&&BatteryRemaining<=FlashlightDuration,TEXT("bay_repairs_gradually_restore_all_three_resources"));
            P->SetActorLocation(Outside);Check(!IsInRepairBay()&&OxygenRate(false)>0,TEXT("outside_resumes_oxygen_rate"));
            OutsideAt=Clock;AirBefore=Oxygen;
        }
        return;
    }
    if(ZeroAt<0)
    {
        P->SetActorLocation(Outside);
        if(Clock-OutsideAt<2)return;
        Check(Oxygen<AirBefore-.5f,TEXT("oxygen_consumed_after_leaving_bay"));
        P->SetActorLocation(BayAt);Oxygen=0;HealthBefore=Health;ZeroAt=Clock;return;
    }
    if(HunterAt<0)
    {
        P->SetActorLocation(BayAt);
        if(Clock-ZeroAt<1)return;
        // ST-056: 산소가 가득 찬 뒤 예비 산소통이 2개까지 다시 채워지는지(2.5초에 1개).
        static float TankAt=-1;
        if(TankAt<0){Check(IsInRepairBay()&&FMath::IsFinite(Oxygen)&&Health==HealthBefore,TEXT("empty_tank_safe_inside_bay"));Inventory[3]=0;Oxygen=OxygenCapacity;TankAt=Clock;return;}
        if(Clock-TankAt<6.f){Oxygen=OxygenCapacity;return;}
        if(TankAt<1e8f){Check(Inventory[3]==StartingReserveTanks,TEXT("bay_refills_reserve_tanks_after_full_oxygen"));TankAt=1e9f;}
        Oxygen=80;bLight=true;P->bSprinting=false; // ST-062: 불을 끄면 보지 못하므로 손전등을 켠 플레이어로 추적을 시험
        for(auto& Enemy:ExtraHunters)
        {
            if(!ExplorationHomes.Contains(Enemy.Actor)||Enemy.Actor->ActorHasTag(TEXT("AbyssBobbitWorm"))||Enemy.Actor->ActorHasTag(TEXT("AbyssCaveResident")))continue;
            const FVector Home=Enemy.Actor->GetActorLocation();
            for(int32 Direction=0;Direction<16;++Direction)
            {
                FVector At=Home+FRotator(0,Direction*22.5f,0).Vector()*1600;
                FHitResult Floor;FCollisionQueryParams Q;Q.AddIgnoredActor(P);Q.AddIgnoredActor(Enemy.Actor);
                if(!GetWorld()->LineTraceSingleByChannel(Floor,At+FVector(0,0,500),At-FVector(0,0,1000),ECC_WorldStatic,Q))continue;
                At.Z=Floor.ImpactPoint.Z+74;
                const FVector Eye=Home+FVector(0,0,Enemy.Actor->ActorHasTag(TEXT("AbyssBenthicHunter"))?55:0);
                if(GetWorld()->LineTraceTestByChannel(Eye,At,ECC_Visibility,Q))continue;
                P->SetActorLocation(At);Enemy.Memory=0;bChasing=false;
                TickHunter(Enemy.Actor,Enemy.Light,Enemy.Memory,Enemy.LastKnown,Enemy.PatrolIndex,.016f,false);
                if(Enemy.Memory<=0)continue;
                Resident=&Enemy;EnemyStart=Enemy.Actor->GetActorLocation();HunterAt=Clock;
                Checks->SetStringField(TEXT("resident_actor"),Enemy.Actor->GetName());Checks->SetNumberField(TEXT("initial_detection_metres"),FVector::Dist2D(At,Home)/100);
                Check(FVector::Dist2D(At,*ExplorationHomes.Find(Enemy.Actor))>1000,TEXT("actual_resident_detects_beyond_home"));
                const FVector Look=(At+Home)*.5,View=Look+FVector(800,-800,1300);Camera->SetActorLocationAndRotation(View,(Look-View).Rotation());PC->SetViewTarget(Camera);
                return;
            }
        }
        Check(false,TEXT("actual_resident_probe_found"));Finish();return;
    }
    if(Clock-HunterAt>.8f&&!HunterShot){FScreenshotRequest::RequestScreenshot(Folder/TEXT("hunter-detection-16m.png"),true,false);HunterShot=true;}
    if(Clock-HunterAt<2)return;
    if(ReturnAt<0)
    {
        const FVector ToPlayer=(P->GetActorLocation()-EnemyStart).GetSafeNormal2D();
        const float Advance=FVector::DotProduct(Resident->Actor->GetActorLocation()-EnemyStart,ToPlayer);
        Checks->SetNumberField(TEXT("resident_approach_cm"),Advance);Check(Advance>30,TEXT("actual_resident_approaches_detected_player"));
        bHidden=true;ReturnAt=Clock;PreviousResident=Resident->Actor->GetActorLocation();
        PreviousMoveDt=Dt;
        return;
    }
    const FVector At=Resident->Actor->GetActorLocation();
    ReturnMaxStep=FMath::Max(ReturnMaxStep,float(FVector::Dist2D(At,PreviousResident)/FMath::Max(PreviousMoveDt,.0001f)));
    PreviousMoveDt=Dt;
    PreviousResident=At;
    if(Resident->Memory<=0&&ReturnHomeBefore<0)ReturnHomeBefore=FVector::Dist2D(At,*ExplorationHomes.Find(Resident->Actor));
    if(Clock-ReturnAt<5)return;
    Checks->SetNumberField(TEXT("resident_return_peak_speed_cm_s"),ReturnMaxStep);
    Check(ReturnMaxStep<=HunterPursuitSpeed+1.f,TEXT("actual_resident_loses_pursuit_without_teleport"));
    Check(Resident->Memory<=0&&FVector::Dist2D(At,*ExplorationHomes.Find(Resident->Actor))<ReturnHomeBefore,TEXT("actual_resident_returns_toward_home_after_search"));
    FScreenshotRequest::RequestScreenshot(Folder/TEXT("hunter-return-after-search.png"),true,false);
    P->PlayAction(TEXT("Pickup"));DroneSupport->bAiming=true;AimAt=Clock;AimRemaining=P->ActionRemaining;
}
