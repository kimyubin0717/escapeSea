// [AI: ChatGPT] 시작 - 분류별 전수 검수 기록
#include "Game/AbyssGameMode.h"
#include "Characters/AbyssDiver.h"
#include "Animation/AnimSequence.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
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

// This is an isolated visual fixture tour, not a no-cheat player completion or difficulty trial.
void AAbyssGameMode::RunCensusCheck(float Dt)
{
    struct FShot { FString Name; FVector Position; float Distance; float Yaw; FName Action; TWeakObjectPtr<USkeletalMeshComponent> Subject; float Pitch=-45.f; };
    static TArray<FShot> Shots;
    static TWeakObjectPtr<ACameraActor> Camera;
    static int32 Index=0,Failures=0;
    static int32 EscapeStep=0;
    static float Clock=0;
    static float Warmup=0;
    static bool Started=false,Captured=false;
    auto* P=Cast<AAbyssDiver>(UGameplayStatics::GetPlayerPawn(this,0));
    auto* PC=UGameplayStatics::GetPlayerController(this,0);
    if(!P||!PC)return;
    static const bool LayoutOnly=FParse::Param(FCommandLine::Get(),TEXT("AbyssStreetLayoutReview"));
    static const bool BayOnly=FParse::Param(FCommandLine::Get(),TEXT("AbyssBayLightReview"));
    const FString Folder=FPaths::ProjectSavedDir()/(BayOnly?TEXT("Automation/Review/BayLighting/Views"):LayoutOnly?TEXT("Automation/Review/StreetLayout/Views"):TEXT("Automation/Review/Census"));
    if(!Started)
    {
        Started=true;bSmokeTest=false;bMenu=false;bHasStarted=true;
        DamageCooldown=10000;Oxygen=OxygenCapacity;BatteryRemaining=FlashlightDuration;
        IFileManager::Get().MakeDirectory(*Folder,true);
        TArray<TSharedPtr<FJsonValue>> Objects,Rooms,SiteRows;
        TSet<USkeletalMesh*> Kinds;
        int32 StaticCount=0,SkeletalCount=0,MissingMaterials=0;
        for(TActorIterator<AActor> It(GetWorld());It;++It)
        {
            TArray<UMeshComponent*> Meshes;It->GetComponents(Meshes);
            for(auto* Mesh:Meshes)
            {
                FString Asset;
                if(auto* S=Cast<UStaticMeshComponent>(Mesh);S && S->GetStaticMesh()){Asset=S->GetStaticMesh()->GetPathName();++StaticCount;}
                if(auto* S=Cast<USkeletalMeshComponent>(Mesh);S && S->GetSkeletalMeshAsset())
                {
                    auto* Skin=S->GetSkeletalMeshAsset();Asset=Skin->GetPathName();++SkeletalCount;
                    if(!Kinds.Contains(Skin))
                    {
                        Kinds.Add(Skin);
                        for(float Yaw:{0.f,120.f})Shots.Add({TEXT("creature_")+Skin->GetName(),S->Bounds.Origin,FMath::Clamp(float(S->Bounds.SphereRadius)*3,600.f,4000.f),Yaw,NAME_None,S});
                    }
                    if(!Skin->GetSkeleton())++Failures;
                }
                if(Asset.IsEmpty())continue;
                auto O=MakeShared<FJsonObject>();O->SetStringField(TEXT("actor"),It->GetActorNameOrLabel());
                O->SetStringField(TEXT("component"),Mesh->GetName());O->SetStringField(TEXT("asset"),Asset);
                O->SetStringField(TEXT("position"),Mesh->GetComponentLocation().ToString());
                O->SetStringField(TEXT("scale"),Mesh->GetComponentScale().ToString());
                O->SetBoolField(TEXT("hidden"),It->IsHidden()||!Mesh->IsVisible());
                O->SetNumberField(TEXT("collision"),int32(Mesh->GetCollisionEnabled()));
                TArray<TSharedPtr<FJsonValue>> Materials;
                for(int32 I=0;I<Mesh->GetNumMaterials();++I)
                {
                    auto* Mat=Mesh->GetMaterial(I);MissingMaterials+=!Mat;
                    Materials.Add(MakeShared<FJsonValueString>(Mat?Mat->GetPathName():TEXT("MISSING")));
                }
                O->SetArrayField(TEXT("materials"),Materials);Objects.Add(MakeShared<FJsonValueObject>(O));
                if(Mesh->GetComponentTransform().ContainsNaN() || Mesh->Bounds.Origin.ContainsNaN())++Failures;
            }
        }
        Failures+=MissingMaterials;
        if(LayoutOnly)Shots.Reset();
        for(int32 R=0;R<CityInteriors.Num();++R)
        {
            const auto& Room=CityInteriors[R];int32 Contents=0;
            for(const auto& Site:Sites)
                Contents+=FMath::Abs(Site.Position.X-Room.Center.X)<Room.Extent.X && FMath::Abs(Site.Position.Y-Room.Center.Y)<Room.Extent.Y;
            auto O=MakeShared<FJsonObject>();O->SetNumberField(TEXT("index"),R);O->SetStringField(TEXT("roof"),GetNameSafe(Room.Roof));
            O->SetStringField(TEXT("center"),Room.Center.ToString());O->SetStringField(TEXT("extent"),Room.Extent.ToString());
            O->SetStringField(TEXT("entrance"),Room.Entrance.ToString());O->SetNumberField(TEXT("interaction_count_2d"),Contents);
            O->SetBoolField(TEXT("refuge"),Room.bRefuge);Rooms.Add(MakeShared<FJsonValueObject>(O));
            if(LayoutOnly)
            {
                if(BayOnly&&!Room.Roof->ActorHasTag(TEXT("AbyssInterior_RepairBay")))continue;
                const FVector Out=(Room.Entrance-Room.Center).GetSafeNormal2D();
                for(float Side:{-35.f,35.f})Shots.Add({FString::Printf(TEXT("entry_%02d"),R),FVector(Room.Entrance.X,Room.Entrance.Y,260),1800,float(Out.Rotation().Yaw)+180+Side,NAME_None,nullptr,-12});
                if(BayOnly)for(float Yaw:{45.f,135.f})Shots.Add({TEXT("bay_interior"),CheckpointPosition+FVector(0,0,70),1200,Yaw,NAME_None,nullptr,-65});
            }
            else for(float Yaw:{0.f,100.f})Shots.Add({FString::Printf(TEXT("room_%02d"),R),FVector(Room.Center.X,Room.Center.Y,Room.Center.Z-100),FMath::Clamp(float(Room.Extent.Size2D())*2,1000.f,5000.f),Yaw,NAME_None});
        }
        for(int32 I=0;I<Sites.Num();++I)
        {
            const auto& Site=Sites[I];auto O=MakeShared<FJsonObject>();O->SetNumberField(TEXT("index"),I);
            O->SetNumberField(TEXT("kind"),Site.Kind);O->SetStringField(TEXT("name"),Site.Name);
            O->SetStringField(TEXT("position"),Site.Position.ToString());O->SetNumberField(TEXT("reward"),Site.CacheReward);
            O->SetNumberField(TEXT("supply"),int32(Site.ResourceDrop));O->SetBoolField(TEXT("used"),Site.bUsed);
            SiteRows.Add(MakeShared<FJsonValueObject>(O));
        }
        if(!LayoutOnly)for(const TCHAR* Action:{TEXT("Pickup"),TEXT("Install"),TEXT("Hit"),TEXT("Death"),TEXT("Hide_Enter"),TEXT("Hide_Idle"),TEXT("Hide_Exit"),TEXT("Repair_Start"),TEXT("Repair_LoopA"),TEXT("Repair_LoopB"),TEXT("Repair_LoopC"),TEXT("Repair_End")})
        {
            const UAnimSequence* Clip=P->ActionClips.FindRef(FName(Action));
            if(!Clip || Clip->GetSkeleton()!=P->DiverMesh->GetSkeletalMeshAsset()->GetSkeleton())++Failures;
            Shots.Add({FString(TEXT("diver_"))+Action,P->GetActorLocation(),700.f,60.f,FName(Action)});
        }
        auto Report=MakeShared<FJsonObject>();Report->SetStringField(TEXT("map"),GetWorld()->GetMapName());
        Report->SetBoolField(TEXT("fixture_tour_not_player_completion"),true);
        Report->SetNumberField(TEXT("static_components"),StaticCount);Report->SetNumberField(TEXT("skeletal_components"),SkeletalCount);
        Report->SetNumberField(TEXT("missing_material_slots"),MissingMaterials);Report->SetNumberField(TEXT("failures"),Failures);
        Report->SetArrayField(TEXT("objects"),Objects);Report->SetArrayField(TEXT("rooms"),Rooms);Report->SetArrayField(TEXT("sites"),SiteRows);
        FString Json;FJsonSerializer::Serialize(Report,TJsonWriterFactory<TCHAR,TCondensedJsonPrintPolicy<TCHAR>>::Create(&Json));
        FFileHelper::SaveStringToFile(Json,*(Folder/TEXT("inventory.json")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        Camera=GetWorld()->SpawnActor<ACameraActor>();Camera->GetCameraComponent()->FieldOfView=60;PC->SetViewTarget(Camera.Get());
        UE_LOG(LogTemp,Display,TEXT("CENSUS_CHECK %s: static=%d skeletal=%d rooms=%d sites=%d shots=%d missingMaterials=%d"),Failures?TEXT("FAIL"):TEXT("PASS"),StaticCount,SkeletalCount,CityInteriors.Num(),Sites.Num(),Shots.Num(),MissingMaterials);
    }
    // Resources/invulnerability here are fixture-only; record this explicitly rather than calling it normal play.
    DamageCooldown=10000;Oxygen=OxygenCapacity;bLight=false;
    // Wait for shader/texture preparation (cap 120s) so first shots show real materials, not the compile placeholder.
    if(Warmup<2.f || (Warmup<120.f && GShaderCompilingManager && GShaderCompilingManager->GetNumRemainingJobs()>0)){Warmup+=Dt;return;}
    if(Index>=Shots.Num())
    {
        if(LayoutOnly){UE_LOG(LogTemp,Display,TEXT("LAYOUT_CHECK %s exterior entry views=%d"),Failures?TEXT("FAIL"):TEXT("PASS"),Index);FPlatformMisc::RequestExitWithStatus(false,Failures?1:0);return;}
        auto CaptureEscape=[&](const TCHAR* Name)
        {
            FScreenshotRequest::RequestScreenshot(Folder/FString::Printf(TEXT("%03d_%s.png"),Shots.Num()+EscapeStep-1,Name),true,false);
            UE_LOG(LogTemp,Display,TEXT("CENSUS_ESCAPE_SHOT %s phase=%d"),Name,EscapePhase);
        };
        if(EscapeStep==0)
        {
            if(Camera.IsValid())Camera->Destroy();P->SetActorHiddenInGame(false);PC->SetViewTarget(P);
            if(!BeginEscapeEncounter()){UE_LOG(LogTemp,Error,TEXT("CENSUS_CHECK FAIL: escape fixture could not start"));FPlatformMisc::RequestExitWithStatus(false,1);return;}
            EscapeStep=1;return;
        }
        if(EscapeStep==1 && EscapePhase==1 && EscapeClock>4.5f){CaptureEscape(TEXT("escape_capture"));EscapeStep=2;}
        else if(EscapeStep==2 && EscapePhase==2 && EscapeClock>1){CaptureEscape(TEXT("escape_cabin"));EscapeStep=3;}
        else if(EscapeStep==3 && EscapePhase==5 && EscapeClock>1){CaptureEscape(TEXT("escape_fail"));EscapeStep=4;}
        else if(EscapeStep==4 && EscapePhase==5 && EscapeClock>2){SkipEscapeShot();EscapeStep=5;}
        else if(EscapeStep==5 && EscapePhase==2 && EscapeClock>.75f){CaptureEscape(TEXT("escape_retry"));EscapeStep=6;}
        else if(EscapeStep==6)
        {
            if(EscapePhase==2 && EscapeInputClock>.12f)SteerEscape(EscapeLastSide==1?-1:1);
            if(EscapePhase==3 && EscapeClock>2){CaptureEscape(TEXT("escape_release"));EscapeStep=7;Clock=0;}
        }
        else if(EscapeStep==7 && bEnded)
        {
            Clock+=Dt;if(Clock>.75f){CaptureEscape(TEXT("escape_victory"));EscapeStep=8;Clock=0;}
        }
        else if(EscapeStep==8)
        {
            Clock+=Dt;if(Clock>.5f)
            {
                UE_LOG(LogTemp,Display,TEXT("CENSUS_CHECK %s: completed %d model/room/action fixtures and six escape views"),Failures?TEXT("FAIL"):TEXT("PASS"),Index);
                FPlatformMisc::RequestExitWithStatus(false,Failures?1:0);
            }
        }
        return;
    }
    const auto& Shot=Shots[Index];
    const FVector At=Shot.Subject.IsValid()?Shot.Subject->Bounds.Origin:Shot.Position;
    if(Clock==0)
    {
        P->SetActorHiddenInGame(LayoutOnly||(Shot.Subject.IsValid()&&Shot.Subject.Get()!=P->DiverMesh));
        if(Shot.Subject.Get()!=P->DiverMesh)P->SetActorLocation(At);
        UpdateBuilding();
        if(!Shot.Action.IsNone())P->PlayAction(Shot.Action);
    }
    const FVector Offset=FRotator(Shot.Pitch,Shot.Yaw,0).Vector()*-Shot.Distance;
    const FVector Focus=At+FVector(0,0,Shot.Subject.IsValid()?0:80);
    Camera->SetActorLocationAndRotation(Focus+Offset,(-Offset).Rotation());
    Clock+=Dt;
    if(Clock>.4f && !Captured)
    {
        FScreenshotRequest::RequestScreenshot(Folder/FString::Printf(TEXT("%03d_%s.png"),Index,*Shot.Name),true,false);
        UE_LOG(LogTemp,Display,TEXT("CENSUS_SHOT %03d %s position=%s yaw=%.0f"),Index,*Shot.Name,*Shot.Position.ToString(),Shot.Yaw);
        if(!Shot.Action.IsNone())UE_LOG(LogTemp,Display,TEXT("CENSUS_POSE %s clip=%s visible=%d bounds=%s head=%s pelvis=%s"),*Shot.Name,*GetNameSafe(P->CurrentClip),P->DiverMesh->IsVisible(),*P->DiverMesh->Bounds.Origin.ToString(),*P->DiverMesh->GetBoneLocation(TEXT("head")).ToString(),*P->DiverMesh->GetBoneLocation(TEXT("pelvis")).ToString());
        Captured=true;
    }
    if(Clock>.75f){++Index;Clock=0;Captured=false;}
}
// [AI] 끝
