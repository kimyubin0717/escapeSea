#include "Game/AbyssGameMode.h"
#include "Characters/AbyssDiver.h"
#include "Characters/AbyssBlendAnimInstance.h"
#include "Animation/AnimSequence.h"
#include "Game/AbyssExperienceComponent.h"
#include "Status/AbyssConditionsComponent.h"
#include "Drone/AbyssDroneComponent.h"
#include "Player/AbyssController.h"
#include "UI/AbyssUIComponent.h"
#include "Save/AbyssSaveService.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "GameFramework/PlayerInput.h"
#include "InputKeyEventArgs.h"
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

void AAbyssGameMode::RunDiverComfortReview(float Dt)
{
    static int32 Stage=-1,Failures=0,Shot=0,SupplySite=INDEX_NONE,InitialSites=0,InitialRoadSeed=0;
    static float FlashBackup[4]={0,0,0,0};
static float Clock=0,Warmup=0,FirstAnim=0,LastAnim=0,RoadStarted=0,MaxFoot=0;
    static bool TimeAdvanced=false,Sampled=false,SavesChecked=false;
    static FVector Home,FirstLeft,FirstRight;
    static ACameraActor* Camera=nullptr;
    static TArray<FVector> InitialRoadPositions;
    static TArray<TSharedPtr<FJsonValue>> Samples;
    static auto Checks=MakeShared<FJsonObject>();
    const FString Folder=FPaths::ProjectSavedDir()/TEXT("Automation/Review/DiverComfortReview");
    auto* P=Cast<AAbyssDiver>(UGameplayStatics::GetPlayerPawn(this,0));
    auto* PC=Cast<AAbyssController>(UGameplayStatics::GetPlayerController(this,0));
    if(!P||!PC||!PC->PlayerInput||!PC->GameUI||!PC->GameUI->IsConnected())return;
    Warmup+=Dt;if(GShaderCompilingManager&&GShaderCompilingManager->GetNumRemainingJobs()>0&&Warmup<90)return;
    auto Check=[&](bool OK,const FString& Name){Checks->SetBoolField(Name,OK);if(!OK)++Failures;UE_LOG(LogTemp,Display,TEXT("DIVER_COMFORT_CHECK %s %s"),OK?TEXT("PASS"):TEXT("FAIL"),*Name);};
    auto Key=[&](FKey K,bool Down){PC->PlayerInput->InputKey(FInputKeyEventArgs::CreateSimulated(K,Down?IE_Pressed:IE_Released,Down?1.f:0.f));};
    auto Release=[&](){for(FKey K:{EKeys::W,EKeys::A,EKeys::S,EKeys::D,EKeys::LeftShift,EKeys::E})if(PC->IsInputKeyDown(K))Key(K,false);};
    auto Finish=[&]()
    {
        Release();auto R=MakeShared<FJsonObject>();R->SetNumberField(TEXT("failures"),Failures);R->SetObjectField(TEXT("checks"),Checks);
        R->SetArrayField(TEXT("motion_samples"),Samples);R->SetNumberField(TEXT("road_candidates"),RoadSupplyCandidates.Num());R->SetNumberField(TEXT("road_cycle_elapsed"),Elapsed-RoadStarted);
        FString Text;FJsonSerializer::Serialize(R,TJsonWriterFactory<>::Create(&Text));FFileHelper::SaveStringToFile(Text,*(Folder/TEXT("runtime.json")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        FPlatformMisc::RequestExitWithStatus(false,Failures?1:0);
    };
    auto Begin=[&](int32 Next)
    {
        Release();Stage=Next;Clock=0;Shot=0;Sampled=false;TimeAdvanced=false;MaxFoot=0;
        bMenu=false;bInventory=false;bHidden=false;bEnded=false;DroneSupport->CloseChoice();P->DemoMove=FVector::ZeroVector;
        P->SetActorLocation(Home);P->SetActorRotation(FRotator::ZeroRotator);P->ViewYaw=0;P->ActionRemaining=0;
        P->DiverMesh->SetComponentTickEnabled(true);
        if(Stage==1||Stage==5||Stage==6||Stage==7||Stage==8)Key(EKeys::W,true);
        if(Stage==2)Key(EKeys::D,true);if(Stage==3)Key(EKeys::S,true);if(Stage==4)Key(EKeys::A,true);
        if(Stage==5)Key(EKeys::LeftShift,true);
        if(Stage==6)P->PlayAction(TEXT("Pickup"));
        if(Stage==7)bInventory=true;
        if(Stage==9||Stage==10)
        {
            P->DiverMesh->SetComponentTickEnabled(false);
            if(Stage==9){FlashBackup[0]=P->Flashlight->Intensity;FlashBackup[1]=P->Flashlight->AttenuationRadius;FlashBackup[2]=P->Flashlight->InnerConeAngle;FlashBackup[3]=P->Flashlight->OuterConeAngle;P->Flashlight->SetIntensity(18000);P->Flashlight->SetAttenuationRadius(3200);P->Flashlight->SetInnerConeAngle(25);P->Flashlight->SetOuterConeAngle(48);}
            else {P->Flashlight->SetIntensity(FlashBackup[0]);P->Flashlight->SetAttenuationRadius(FlashBackup[1]);P->Flashlight->SetInnerConeAngle(FlashBackup[2]);P->Flashlight->SetOuterConeAngle(FlashBackup[3]);}
        }
        if(Stage==11)
        {
            RefreshRoadSupplies(78543);InitialRoadSeed=RoadSupplySeed;RoadStarted=Elapsed;InitialSites=Sites.Num();InitialRoadPositions.Reset();
            for(const auto& S:Sites)if(S.bRoadSupply)InitialRoadPositions.Add(S.Position);
        }
        if(Stage==11||Stage==12)
        {
            const auto Type=Stage==11?EAbyssResourceDrop::Oxygen:EAbyssResourceDrop::Battery;
            SupplySite=Sites.IndexOfByPredicate([&](const FAbyssSite& S){return S.bRoadSupply&&S.ResourceDrop==Type&&!S.bUsed;});
            if(Sites.IsValidIndex(SupplySite))P->SetActorLocation(Sites[SupplySite].Position+FVector(0,0,15));
            if(Stage==11)Oxygen=10;else BatteryRemaining=3;
            Key(EKeys::E,true);
        }
    };
    Health=100;DamageCooldown=10000;Conditions->Reset();bLight=true;P->Flashlight->SetVisibility(true);
    if(Stage!=11&&Stage!=12)Oxygen=OxygenCapacity;
    Clock+=Dt;
    if(Stage<0)
    {
        if(Clock<3)return;IFileManager::Get().MakeDirectory(*Folder,true);Home=P->GetActorLocation();bool Clear=false;
        FCollisionQueryParams Q;Q.AddIgnoredActor(P);
        for(const auto& At:RoadSupplyCandidates)
        {
            const FVector Center=At+FVector(0,0,70);bool Free=true;
            for(FVector D:{FVector(1,0,0),FVector(0,1,0),FVector(-1,0,0),FVector(0,-1,0)})
                Free&=!GetWorld()->SweepTestByChannel(Center,Center+D*1000,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(36),Q);
            if(Free){Home=Center;Clear=true;break;}
        }
        Check(Clear,TEXT("real_road_has_clear_native_input_test_area"));
        int32 Fixed[2]={0,0},Road[2]={0,0};bool ClearDrops=true;
        for(const auto& S:Sites)if(S.Kind==3&&S.ResourceDrop!=EAbyssResourceDrop::ReserveTank)
        {
            const int32 Type=S.ResourceDrop==EAbyssResourceDrop::Oxygen?0:1;
            if(S.bRoadSupply){++Road[Type];ClearDrops&=!GetWorld()->OverlapBlockingTestByChannel(S.Position+FVector(0,0,20),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(36),Q);}else ++Fixed[Type];
        }
        Check(Fixed[0]>0&&Road[0]==Fixed[0],TEXT("oxygen_supply_count_doubled"));Check(Fixed[1]>0&&Road[1]==Fixed[1],TEXT("battery_supply_count_doubled"));
        Check(ClearDrops,TEXT("all_road_drops_are_physically_accessible"));
        if(!Road[0]||!Road[1]){Finish();return;}
        Camera=GetWorld()->SpawnActor<ACameraActor>();Camera->GetCameraComponent()->FieldOfView=60;PC->SetViewTarget(Camera);
        Experience->Progress.bSkipped=true;Begin(0);return;
    }
    const FVector Focus=P->GetActorLocation()+FVector(0,0,80);
    Camera->SetActorLocation(Focus+(Stage==9||Stage==10?FVector(1400,-1600,1700):FVector(450,-600,400)));
    Camera->SetActorRotation(((Stage==9||Stage==10?Focus+FVector(1000,0,-80):Focus)-Camera->GetActorLocation()).Rotation());
    auto* Anim=Cast<UAbyssBlendAnimInstance>(P->DiverMesh->GetAnimInstance());
    if(Stage<=8)
    {
        if(Clock>.65f&&Anim)
        {
            const FVector L=P->DiverMesh->GetSocketTransform(TEXT("foot_l"),RTS_Component).GetLocation();
            const FVector R=P->DiverMesh->GetSocketTransform(TEXT("foot_r"),RTS_Component).GetLocation();
            if(!Sampled){FirstLeft=L;FirstRight=R;FirstAnim=LastAnim=Anim->ToTime;Sampled=true;}
            MaxFoot=FMath::Max(MaxFoot,float(FMath::Max(FVector::Dist(L,FirstLeft),FVector::Dist(R,FirstRight))));
            TimeAdvanced|=FMath::Abs(Anim->ToTime-LastAnim)>.001f;LastAnim=Anim->ToTime;
        }
        if((Shot==0&&Clock>1.2f)||(Shot==1&&Clock>1.8f))
        {FScreenshotRequest::RequestScreenshot(Folder/FString::Printf(TEXT("motion-%02d-%d.png"),Stage,Shot++),true,false);}
        if(Clock<2.2f)return;
        const FString Name=FString::Printf(TEXT("native_stage_%d_"),Stage);
        if(Stage==0){Check(Anim&&Anim->Current()==P->IdleClip,Name+TEXT("underwater_idle_instead_of_standing"));Check(TimeAdvanced,Name+TEXT("idle_time_advances"));}
        else if(Stage==7){Check(FVector::Dist(Home,P->GetActorLocation())<1,Name+TEXT("inventory_pauses_movement"));Check(!TimeAdvanced,Name+TEXT("inventory_pauses_animation"));}
        else
        {
            Check(FVector::Dist2D(Home,P->GetActorLocation())>150,Name+TEXT("actual_key_moves_diver"));
            Check(TimeAdvanced&&MaxFoot>8,Name+TEXT("leg_pose_keeps_kicking"));
            Check(Anim&&Anim->Current()&&Anim->Current()!=P->IdleClip&&Anim->Current()->GetName().Contains(TEXT("Swim")),Name+TEXT("swim_clip_is_active"));
        }
        auto Row=MakeShared<FJsonObject>();Row->SetNumberField(TEXT("stage"),Stage);Row->SetNumberField(TEXT("distance_cm"),FVector::Dist2D(Home,P->GetActorLocation()));Row->SetNumberField(TEXT("foot_pose_excursion_cm"),MaxFoot);Row->SetStringField(TEXT("clip"),Anim?GetNameSafe(Anim->Current()):TEXT("NONE"));Samples.Add(MakeShared<FJsonValueObject>(Row));
        if(Stage==8&&Failures){Finish();return;}
        Begin(Stage+1);return;
    }
    if(Stage==9||Stage==10)
    {
        if(Shot==0&&Clock>1){FScreenshotRequest::RequestScreenshot(Folder/(Stage==9?TEXT("flashlight-before.png"):TEXT("flashlight-after.png")),true,false);++Shot;}
        if(Clock<1.6f)return;
        if(Stage==10)Check(P->Flashlight->Intensity==90000&&P->Flashlight->AttenuationRadius==7500&&P->Flashlight->OuterConeAngle==38&&P->Flashlight->VolumetricScatteringIntensity>=1.5f&&P->Flashlight->GetAttachParent()==P->Camera,TEXT("eye_level_wide_cone_75m_flashlight"));
        Begin(Stage+1);return;
    }
    if(Stage==11||Stage==12)
    {
        if(Clock>.2f)Key(EKeys::E,false);if(Clock<.6f)return;
        Check(Sites.IsValidIndex(SupplySite)&&Sites[SupplySite].bUsed&&(Stage==11?Oxygen>10:BatteryRemaining>3),Stage==11?TEXT("actual_E_collects_road_oxygen"):TEXT("actual_E_collects_road_battery"));
        Begin(Stage+1);return;
    }
    if(!SavesChecked)
    {
        const FString Path=FAbyssSaveService::SavePath(this,true);Check(Path.Contains(TEXT("Automation/Review/")),TEXT("review_save_is_isolated"));
        if(!Path.Contains(TEXT("Automation/Review/"))){Finish();return;}
        const int32 Seed=RoadSupplySeed;const float Remaining=RoadSupplyRemaining;
        const bool Saved=FAbyssSaveService::SaveRun(this,true);FString Original;FFileHelper::LoadFileToString(Original,*Path);
        RefreshRoadSupplies(Seed+1);RoadSupplyRemaining=1;
        Check(Saved&&FAbyssSaveService::LoadRun(this,true)&&RoadSupplySeed==Seed&&FMath::IsNearlyEqual(RoadSupplyRemaining,Remaining,.001f),TEXT("save_restores_supply_layout_and_lifetime"));
        int32 Restored=0;bool SamePositions=true;
        for(const auto& S:Sites)if(S.bRoadSupply)SamePositions&=S.Position.Equals(InitialRoadPositions[Restored++],.01);
        Check(SamePositions,TEXT("saved_road_positions_restore_exactly"));
        TSharedPtr<FJsonObject> O;FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Original),O);
        if(!O){Check(false,TEXT("saved_state_decodes"));Finish();return;}
        auto State=O->GetObjectField(TEXT("state"));State->SetNumberField(TEXT("roadSupplyRemaining"),61);
        FString Bad;FJsonSerializer::Serialize(O,TJsonWriterFactory<>::Create(&Bad));FFileHelper::SaveStringToFile(Bad,*Path);
        Check(!FAbyssSaveService::LoadRun(this,true)&&RoadSupplySeed==Seed&&RoadSupplyRemaining==Remaining,TEXT("invalid_supply_timer_rejected_without_mutation"));
        State->RemoveField(TEXT("roadSupplySeed"));State->RemoveField(TEXT("roadSupplyRemaining"));
        auto Used=State->GetArrayField(TEXT("used"));Used.SetNum(Sites.IndexOfByPredicate([](const FAbyssSite& S){return S.bRoadSupply;}));State->SetArrayField(TEXT("used"),Used);
        FString Legacy;FJsonSerializer::Serialize(O,TJsonWriterFactory<>::Create(&Legacy));FFileHelper::SaveStringToFile(Legacy,*Path);
        Check(FAbyssSaveService::LoadRun(this,true),TEXT("older_save_without_road_slots_still_loads"));
        FFileHelper::SaveStringToFile(Original,*Path);Check(FAbyssSaveService::LoadRun(this,true),TEXT("current_save_restored_after_legacy_probe"));
        SavesChecked=true;return;
    }
    if(RoadSupplySeed==InitialRoadSeed)
    {
        if(Elapsed-RoadStarted>62){Check(false,TEXT("road_supply_60_second_renewal"));Finish();}return;
    }
    int32 Index=0,Moved=0;bool Renewed=true,RestoredPositions=true;
    for(const auto& S:Sites)if(S.bRoadSupply){Moved+=FVector::Dist2D(S.Position,InitialRoadPositions[Index++])>100;Renewed&=!S.bUsed&&!S.Visual->IsHidden();RestoredPositions&=!S.Position.ContainsNaN();}
    Check(Elapsed-RoadStarted>=59.9f&&Elapsed-RoadStarted<61,TEXT("road_supply_60_second_renewal"));
    Check(Moved>=InitialRoadPositions.Num()*3/4,TEXT("renewal_uses_new_random_road_locations"));
    Check(Renewed&&RestoredPositions,TEXT("collected_and_expired_drops_respawn"));
    Check(Sites.Num()==InitialSites,TEXT("refresh_reuses_fixed_actor_pool_and_site_ids"));Finish();
}
