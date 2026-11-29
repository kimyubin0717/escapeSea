#include "Game/AbyssGameMode.h"
#include "Game/AbyssExperienceComponent.h"
#include "Status/AbyssConditionsComponent.h"
#include "Characters/AbyssDiver.h"
#include "Player/AbyssController.h"
#include "UI/AbyssUIComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "UnrealClient.h"
#include "ShaderCompiler.h"

// Runs only through the isolated repair review entry point, including Shipping.
void AAbyssGameMode::RunComfortReview(float Dt)
{
    static int32 Phase=-1,Failures=0;
    static bool ShotTaken=false;
    static float Clock=0,Air=0,Life=0,Power=0,Warmup=0;
    static FVector Outside,BayAt;
    static auto Checks=MakeShared<FJsonObject>();
    auto* P=Cast<AAbyssDiver>(UGameplayStatics::GetPlayerPawn(this,0));
    auto* PC=Cast<AAbyssController>(UGameplayStatics::GetPlayerController(this,0));
    if(!P||!PC||!PC->GameUI||!PC->GameUI->IsConnected())return;
    if(Phase<0&&(Warmup<2.f||(Warmup<90.f&&GShaderCompilingManager&&GShaderCompilingManager->GetNumRemainingJobs()>0))){Warmup+=Dt;return;}
    const FString Folder=FPaths::ProjectSavedDir()/TEXT("Automation/Review/ComfortReview");
    auto Check=[&](bool OK,const TCHAR* Name){Checks->SetBoolField(Name,OK);if(!OK)++Failures;UE_LOG(LogTemp,Display,TEXT("COMFORT_CHECK %s %s"),OK?TEXT("PASS"):TEXT("FAIL"),Name);};
    auto Shot=[&](const TCHAR* Name){FScreenshotRequest::RequestScreenshot(Folder/Name,true,false);};
    auto Controls=[&](bool Dark){PC->GameUI->HandleAction(TEXT("controls"),Dark?TEXT("{\"sensitivity\":100,\"shake\":100,\"invertY\":false,\"darkLighting\":true}"):TEXT("{\"sensitivity\":100,\"shake\":100,\"invertY\":false,\"darkLighting\":false}"));};
    if(Phase<0)
    {
        IFileManager::Get().MakeDirectory(*Folder,true);
        const auto* Bay=CityInteriors.FindByPredicate([](const FAbyssCityInterior& R){return R.Roof&&R.Roof->ActorHasTag(TEXT("AbyssInterior_RepairBay"));});
        if(!Bay){Check(false,TEXT("bay_found"));FPlatformMisc::RequestExitWithStatus(false,1);return;}
        BayAt=FVector(Bay->Center.X+Bay->Extent.X-350,Bay->Center.Y,74);
        Outside=FVector(Bay->Center.X+Bay->Extent.X+130,Bay->Center.Y+500,74);
        Check(Bay->Center.X+Bay->Extent.X<-1385,TEXT("whole_bay_west_of_central_road"));
        Check(CheckpointMarker&&CheckpointPosition.X<-1335,TEXT("save_point_follows_moved_submarine"));
        int32 GearCount=0;
        for(const auto& Site:Sites)if(Site.Kind==FAbyssSite::Fins||Site.Kind==FAbyssSite::Welder)
        {
            ++GearCount;const FVector D=Site.Position-Bay->Center;
            Check(FMath::Abs(D.X)<Bay->Extent.X-40&&FMath::Abs(D.Y)<Bay->Extent.Y-40,TEXT("starting_equipment_follows_moved_bay"));
        }
        Check(GearCount==2,TEXT("both_starting_tools_present"));
        Check(Experience->bDarkLighting,TEXT("dark_lighting_default"));
        Check(P->Flashlight->Intensity==18000&&P->Flashlight->OuterConeAngle==48&&P->Flashlight->AttenuationRadius==3200,TEXT("stronger_wider_flashlight"));
        bMenu=false;bEnded=false;bInventory=false;DamageCooldown=10000;Conditions->Reset();
        P->SetActorLocation(Outside);P->bAngledView=true;P->ViewYaw=0;P->ViewPitch=-20;P->Orbit(0);PC->SetViewTarget(P);
        Oxygen=80;Health=40;BatteryRemaining=20;bLight=true;Phase=0;Clock=0;return;
    }
    Clock+=Dt;DamageCooldown=10000;
    if(!ShotTaken&&Clock>.7f)
    {
        const TCHAR* Name=Phase==0?TEXT("camera-close.png"):Phase==1?TEXT("camera-clear.png"):Phase==3?TEXT("dark-bay.png"):Phase==6?TEXT("original-lighting.png"):Phase==7?TEXT("dark-lighting.png"):nullptr;
        if(Name)Shot(Name);ShotTaken=true;
    }
    if(Clock<1.2f)return;
    const FVector Focus=P->GetActorLocation()+P->CameraBoom->TargetOffset;
    if(Phase==0)
    {
        const float Distance=FVector::Dist(Focus,P->Camera->GetComponentLocation());
        Checks->SetNumberField(TEXT("wall_camera_distance_cm"),Distance);
        Check(P->CameraBoom->bDoCollisionTest&&Distance<700&&Distance>25,TEXT("wall_pulls_orbit_camera_close"));
        FCollisionQueryParams Q;Q.AddIgnoredActor(P);
        Check(!GetWorld()->LineTraceTestByChannel(Focus,P->Camera->GetComponentLocation(),ECC_Visibility,Q),TEXT("close_camera_has_unblocked_player_sightline"));
        P->ViewYaw=180;P->Orbit(0);
    }
    else if(Phase==1)
    {
        Check(FVector::Dist(Focus,P->Camera->GetComponentLocation())>1700,TEXT("camera_restores_distance_when_orbit_is_clear"));
        P->ToggleView();
    }
    else if(Phase==2)
    {
        Check(!P->bAngledView&&FVector::Dist(Focus,P->Camera->GetComponentLocation())>1900,TEXT("vertical_view_still_works"));
        P->ToggleView();P->ViewPitch=-50;P->Orbit(0);P->SetActorLocation(BayAt);Oxygen=80;Health=40;BatteryRemaining=20;
    }
    else if(Phase==3)
    {
        Check(IsInRepairBay()&&Oxygen>87&&Health>43&&BatteryRemaining>25,TEXT("all_resources_recover_gradually_inside_bay"));
        Check(Oxygen<105&&Health<55&&BatteryRemaining<40,TEXT("recovery_is_not_instant_full_refill"));
        Air=Oxygen;Life=Health;Power=BatteryRemaining;bMenu=true;
    }
    else if(Phase==4)
    {
        Check(Oxygen==Air&&Health==Life&&BatteryRemaining==Power,TEXT("pause_freezes_bay_recovery"));
        bMenu=false;P->SetActorLocation(Outside);Air=Oxygen;Life=Health;Power=BatteryRemaining;
    }
    else if(Phase==5)
    {
        Check(!IsInRepairBay()&&Oxygen<Air&&BatteryRemaining<Power&&Health==Life,TEXT("outside_consumes_resources_without_healing"));
        Controls(false);
    }
    else if(Phase==6)
    {
        Check(!Experience->bDarkLighting&&!P->Camera->PostProcessSettings.bOverride_AutoExposureBias,TEXT("original_lighting_bridge_applies"));
        Controls(true);
    }
    else if(Phase==7)
    {
        Check(Experience->bDarkLighting&&P->Camera->PostProcessSettings.bOverride_AutoExposureBias,TEXT("dark_lighting_bridge_applies"));
        P->SetActorLocation(BayAt);Oxygen=OxygenCapacity-1;Health=99;BatteryRemaining=FlashlightDuration-1;
    }
    else
    {
        Check(Oxygen==OxygenCapacity&&Health==100&&BatteryRemaining==FlashlightDuration,TEXT("recovery_clamps_at_all_resource_caps"));
        auto Report=MakeShared<FJsonObject>();Report->SetNumberField(TEXT("failures"),Failures);Report->SetObjectField(TEXT("checks"),Checks);
        FString Text;FJsonSerializer::Serialize(Report,TJsonWriterFactory<>::Create(&Text));FFileHelper::SaveStringToFile(Text,*(Folder/TEXT("runtime.json")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        FPlatformMisc::RequestExitWithStatus(false,Failures?1:0);return;
    }
    ++Phase;Clock=0;ShotTaken=false;
}
