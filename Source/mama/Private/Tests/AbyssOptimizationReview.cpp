#include "Game/AbyssGameMode.h"
#include "Characters/AbyssDiver.h"
#include "Player/AbyssController.h"
#include "UI/AbyssUIComponent.h"
#include "Game/AbyssExperienceComponent.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "UnrealClient.h"
#include "ShaderCompiler.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

// Same loaded world, fixed 60Hz steps, interleaved old/new FX and two identical Kraken starts.
void AAbyssGameMode::RunOptimizationReview(float Dt)
{
    static float Warmup=0;
    static int32 Batch=0,Failures=0,FXCalls[2]={0,0},RoofCalls[2]={0,0};
    static double FXSeconds[2]={0,0},KrakenSeconds[2]={0,0},MaxVisibleError=0,MaxPathError=0,MaxStep=0;
    static TArray<FVector> ReferencePath;
    static FVector Start,Target;
    static float StartElapsed=0;
    static float CameraStarted=-1;
    static bool ScreenshotRequested=false;
    static auto Checks=MakeShared<FJsonObject>();
    auto* P=Cast<AAbyssDiver>(UGameplayStatics::GetPlayerPawn(this,0));
    auto* PC=Cast<AAbyssController>(UGameplayStatics::GetPlayerController(this,0));
    if(!P||!PC||!PC->GameUI||!PC->GameUI->IsConnected()||!RoamingKraken)return;
    bMenu=false;
    Warmup+=Dt;if(Warmup<4)return;
    if(GShaderCompilingManager&&GShaderCompilingManager->GetNumRemainingJobs()>0&&Warmup<90)return;
    auto Check=[&](bool OK,const TCHAR* Name){Checks->SetBoolField(Name,OK);if(!OK)++Failures;UE_LOG(LogTemp,Display,TEXT("OPTIMIZATION_CHECK %s %s"),OK?TEXT("PASS"):TEXT("FAIL"),Name);};
    if(Batch==0)
    {
        Start=RoamingKraken->GetActorLocation();StartElapsed=Elapsed;
        Target=KrakenRoute.Num()>1?KrakenRoute[KrakenRoute.Num()/2]:Start+FVector(8000,8000,0);
        ReferencePath.Reserve(600);
    }
    if(Batch<10)
    {
        // Advance the effect's clock equally, rather than benchmarking identical no-op transforms.
        for(int32 Step=0;Step<30;++Step)
        {
            Elapsed=StartElapsed+(Batch*30+Step)/60.f;
            for(int32 Pass=0;Pass<2;++Pass)
            {
                const int32 Before=ReviewFloatingUpdates;
                const double Begin=FPlatformTime::Seconds();UpdateInteractionEffects(Pass==0);
                FXSeconds[Pass]+=FPlatformTime::Seconds()-Begin;FXCalls[Pass]+=ReviewFloatingUpdates-Before;
            }
            for(int32 I=0;I<Sites.Num();++I)
            {
                const auto& S=Sites[I];
                if(S.bFloating&&!S.bUsed&&S.Visual&&S.Visual->WasRecentlyRendered(.5f))
                    MaxVisibleError=FMath::Max(MaxVisibleError,FVector::Dist(S.Visual->GetActorLocation(),S.HoverOrigin+FVector(0,0,2.5f*FMath::Sin(Elapsed*1.5f+I))));
            }
        }
        Elapsed=StartElapsed;
    }
    else if(Batch<30)
    {
        const int32 Pass=(Batch-10)/10;
        if((Batch-10)%10==0)
        {
            RoamingKraken->SetActorLocation(Start);HearKrakenNoise(Target);
            KrakenClearanceAge=1.f;
        }
        for(int32 Step=0;Step<60;++Step)
        {
            const FVector Before=RoamingKraken->GetActorLocation();const int32 CallsBefore=ReviewRoofSweeps;
            const double Begin=FPlatformTime::Seconds();const FVector Next=AdvanceKraken(1.f/60.f,Pass==0);
            KrakenSeconds[Pass]+=FPlatformTime::Seconds()-Begin;RoofCalls[Pass]+=ReviewRoofSweeps-CallsBefore;
            RoamingKraken->SetActorLocation(Next);MaxStep=FMath::Max(MaxStep,FVector::Dist(Before,Next));
            if(Pass==0)ReferencePath.Add(Next);
            else MaxPathError=FMath::Max(MaxPathError,FVector::Dist(ReferencePath[((Batch-20)*60)+Step],Next));
        }
    }
    if(Batch<30){++Batch;return;}
    if(CameraStarted<0)
    {
        for(const auto& S:Sites)if(S.bFloating&&!S.bUsed&&S.Visual)
        {
            auto* Camera=GetWorld()->SpawnActor<ACameraActor>();
            const FVector At=S.Visual->GetActorLocation();
            Camera->SetActorLocation(At+FVector(250,-350,180));
            Camera->SetActorRotation((At-Camera->GetActorLocation()).Rotation());Camera->GetCameraComponent()->FieldOfView=60;
            PC->SetViewTarget(Camera);break;
        }
        CameraStarted=Warmup;return;
    }
    if(Warmup-CameraStarted<1)return;
    if(!ScreenshotRequested)
    {
        Elapsed=StartElapsed+1.234f;UpdateInteractionEffects();int32 Visible=0;
        for(int32 I=0;I<Sites.Num();++I)
        {
            const auto& S=Sites[I];if(!S.bFloating||S.bUsed||!S.Visual||!S.Visual->WasRecentlyRendered(.5f))continue;
            ++Visible;MaxVisibleError=FMath::Max(MaxVisibleError,FVector::Dist(S.Visual->GetActorLocation(),S.HoverOrigin+FVector(0,0,2.5f*FMath::Sin(Elapsed*1.5f+I))));
        }
        Check(Visible>0,TEXT("visible_pickup_sample_is_actually_rendered"));
        if(!FXParticles.IsEmpty())
        {
            const int32 Particle=NextFXParticle%FXParticles.Num();TriggerWorldEffect(TEXT("repair_complete"),P->GetActorLocation()+FVector(100000,0,0));
            UpdateInteractionEffects();Check(FXAges[Particle]>0,TEXT("offscreen_pooled_effect_age_still_advances"));
            FXAges[Particle]=FXLives[Particle];UpdateInteractionEffects();
            Check(FXAges[Particle]<0&&!FXParticles[Particle]->IsVisible(),TEXT("offscreen_pooled_effect_still_expires"));
        }
        const FString Folder=FPaths::ProjectSavedDir()/TEXT("Automation/Review/OptimizationReview");IFileManager::Get().MakeDirectory(*Folder,true);
        FScreenshotRequest::RequestScreenshot(Folder/TEXT("pickup-visible.png"),true,false);
        ScreenshotRequested=true;CameraStarted=Warmup;return;
    }
    if(Warmup-CameraStarted<.3f)return;
    Check(FXCalls[0]>0&&FXCalls[1]<FXCalls[0],TEXT("unrendered_pickup_transforms_are_skipped"));
    Check(MaxVisibleError<.01,TEXT("rendered_pickup_bob_matches_original"));
    Check(RoofCalls[0]==1800&&RoofCalls[1]<RoofCalls[0]/3,TEXT("roof_queries_reduced_on_identical_600_step_route"));
    Check(MaxPathError<150,TEXT("cached_clearance_stays_within_1_5m_of_full_rate_path"));
    Check(MaxStep<40,TEXT("continuous_collision_checked_motion_at_60hz"));
    HearKrakenNoise(RoamingKraken->GetActorLocation()-FVector(0,0,600));ReviewRoofSweeps=0;
    AdvanceKraken(1.f/60.f);AdvanceKraken(1.f/60.f);
    Check(ReviewRoofSweeps==3,TEXT("stationary_clearance_reuses_query_until_expiry"));
    ReviewRoofSweeps=0;HearKrakenNoise(Start+FVector(-9000,0,0));AdvanceKraken(1.f/60.f);
    Check(ReviewRoofSweeps==3,TEXT("new_sound_invalidates_clearance_immediately"));
    RoamingKraken->SetActorLocation(Start+FVector(5000,0,0));ReviewRoofSweeps=0;AdvanceKraken(1.f/60.f);
    Check(ReviewRoofSweeps==3,TEXT("large_position_change_invalidates_clearance"));
    // [AI: ChatGPT] 시작 - 기존 UI 문자열과 실제 월드 경계·복원 결과 비교
    const auto OriginalProgress=Experience->Progress;const FVector OriginalPosition=P->GetActorLocation();
    TArray<bool> OriginalUsed;for(const auto& S:Sites)OriginalUsed.Add(S.bUsed);
    auto Key=[](AActor* Roof)->FName{if(Roof)for(FName Tag:Roof->Tags)if(Tag.ToString().StartsWith(TEXT("AbyssInterior_")))return Tag;return NAME_None;};
    auto OriginalJournal=[&]()
    {
        TArray<FString> Out;
        for(FName Room:Experience->Progress.Visited)
        {
            int32 Total=0,Opened=0;
            for(const auto& S:Sites)if(S.Kind==FAbyssSite::LootCache&&S.InteriorRoof&&Key(S.InteriorRoof)==Room){++Total;Opened+=S.bUsed;}
            Out.Add(UAbyssExperienceComponent::RoomName(Room)+(Total>0?FString::Printf(TEXT(" · 보급함 %d/%d%s"),Opened,Total,Opened==Total?TEXT(" · 확인 완료"):TEXT(" · 남은 보급함 있음")):TEXT(" · 방문함")));
        }
        Out.Sort();return Out;
    };
    auto OriginalLandmarks=[&]()
    {
        TArray<TPair<double,FString>> Nearby;TArray<FString> Out;
        for(const auto& Room:CityInteriors)
        {
            const FName K=Key(Room.Roof);if(K.IsNone()||K.ToString().Contains(TEXT("Lobby_")))continue;
            const FVector D=Room.Center-P->GetActorLocation();const double Distance=D.Size2D();if(Distance>5000)continue;
            const TCHAR* Bearing=FMath::Abs(D.X)>FMath::Abs(D.Y)?(D.X>0?TEXT("동"):TEXT("서")):(D.Y>0?TEXT("북"):TEXT("남"));
            Nearby.Emplace(Distance,FString::Printf(TEXT("%s · %s쪽 %dm"),*UAbyssExperienceComponent::RoomName(K),Bearing,FMath::RoundToInt(Distance/100)));
        }
        Nearby.Sort([](const auto& A,const auto& B){return A.Key<B.Key;});
        for(int32 I=0;I<FMath::Min(3,Nearby.Num());++I)Out.Add(Nearby[I].Value);
        return Out;
    };
    Experience->Progress.Visited.Reset();Check(Experience->Journal()==OriginalJournal(),TEXT("journal_empty_history_matches_original"));
    TArray<FName> Rooms;for(const auto& Room:CityInteriors){const FName K=Key(Room.Roof);if(!K.IsNone())Rooms.AddUnique(K);}
    Check(!Rooms.IsEmpty()&&Sites.ContainsByPredicate([](const auto& S){return S.Kind==FAbyssSite::LootCache&&S.InteriorRoof;}),TEXT("ui_benchmark_uses_authored_rooms_and_caches"));
    Experience->Progress.Visited=Rooms;Experience->Progress.Visited.Add(TEXT("AbyssInterior_UnvisitedFixture"));
    for(int32 Case=0;Case<3;++Case)
    {
        for(int32 I=0;I<Sites.Num();++I)if(Sites[I].Kind==FAbyssSite::LootCache)Sites[I].bUsed=Case==1||(Case==2&&I%2==0);
        Check(Experience->Journal()==OriginalJournal(),Case==0?TEXT("journal_closed_and_unknown_rooms_match"):Case==1?TEXT("journal_opened_rooms_update_without_stale_cache"):TEXT("journal_mixed_rewards_match_original"));
    }
    for(int32 I=0;I<Sites.Num();++I)Sites[I].bUsed=OriginalUsed[I];
    Check(Experience->Journal()==OriginalJournal(),TEXT("journal_restored_site_flags_update_immediately"));
    bool LandmarksMatch=Experience->NearbyLandmarks()==OriginalLandmarks();
    if(!CityInteriors.IsEmpty())for(float Distance:{0.f,4999.99f,5000.f,5000.01f,10000.f})
    {
        P->SetActorLocation(CityInteriors[0].Center+FVector(Distance,0,0));
        LandmarksMatch&=Experience->NearbyLandmarks()==OriginalLandmarks();
    }
    Check(LandmarksMatch,TEXT("landmark_names_order_and_50m_boundary_match_original"));P->SetActorLocation(OriginalPosition);
    Experience->Progress.Visited=Rooms;
    double JournalMS[2]={0,0},LandmarkMS[2]={0,0};int32 ObservedStrings=0;
    for(int32 I=0;I<200;++I)for(int32 Turn=0;Turn<2;++Turn)
    {
        const int32 Pass=(I+Turn)%2;double Begin=FPlatformTime::Seconds();
        ObservedStrings+=(Pass?Experience->Journal():OriginalJournal()).Num();JournalMS[Pass]+=(FPlatformTime::Seconds()-Begin)*1000;
        Begin=FPlatformTime::Seconds();ObservedStrings+=(Pass?Experience->NearbyLandmarks():OriginalLandmarks()).Num();LandmarkMS[Pass]+=(FPlatformTime::Seconds()-Begin)*1000;
    }
    Experience->Progress=OriginalProgress;
    Check(Experience->Journal()==OriginalJournal(),TEXT("journal_progress_restore_matches_original"));
    // [AI] 끝
    auto R=MakeShared<FJsonObject>();R->SetNumberField(TEXT("failures"),Failures);R->SetObjectField(TEXT("checks"),Checks);
    // [AI: ChatGPT] 시작 - 함수 시간만 보고하며 전체 FPS 향상으로 해석하지 않음
    auto UI=MakeShared<FJsonObject>();UI->SetNumberField(TEXT("calls_per_implementation"),200);UI->SetNumberField(TEXT("authored_visited_rooms"),Rooms.Num());UI->SetNumberField(TEXT("sites"),Sites.Num());UI->SetNumberField(TEXT("observed_strings"),ObservedStrings);
    UI->SetNumberField(TEXT("journal_original_ms"),JournalMS[0]);UI->SetNumberField(TEXT("journal_optimized_ms"),JournalMS[1]);UI->SetNumberField(TEXT("landmarks_original_ms"),LandmarkMS[0]);UI->SetNumberField(TEXT("landmarks_optimized_ms"),LandmarkMS[1]);R->SetObjectField(TEXT("ui_cpu"),UI);
    // [AI] 끝
    for(int32 Pass=0;Pass<2;++Pass)
    {
        auto O=MakeShared<FJsonObject>();O->SetNumberField(TEXT("fx_updates_300_calls"),FXCalls[Pass]);O->SetNumberField(TEXT("fx_total_ms"),FXSeconds[Pass]*1000);
        O->SetNumberField(TEXT("roof_sweeps_600_steps"),RoofCalls[Pass]);O->SetNumberField(TEXT("kraken_total_ms"),KrakenSeconds[Pass]*1000);
        R->SetObjectField(Pass==0?TEXT("original"):TEXT("optimized"),O);
    }
    R->SetNumberField(TEXT("maximum_visible_fx_error_cm"),MaxVisibleError);R->SetNumberField(TEXT("maximum_path_difference_cm"),MaxPathError);
    R->SetStringField(TEXT("scope"),TEXT("CPU function microbenchmark, fixed loaded scene; not total frame or GPU gain"));
    const FString Folder=FPaths::ProjectSavedDir()/TEXT("Automation/Review/OptimizationReview");IFileManager::Get().MakeDirectory(*Folder,true);
    FString Text;FJsonSerializer::Serialize(R,TJsonWriterFactory<>::Create(&Text));FFileHelper::SaveStringToFile(Text,*(Folder/TEXT("runtime.json")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    FPlatformMisc::RequestExitWithStatus(false,Failures?1:0);
}
