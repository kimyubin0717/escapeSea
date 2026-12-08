// [AI: ChatGPT] 시작 - 검수 전용 프레임·메모리 계측
#include "Game/AbyssGameMode.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformProcess.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/App.h"
#include "UnrealClient.h"
#include "Characters/AbyssBlendAnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimSequence.h"
#include "Engine/SkeletalMesh.h"
#include "Components/SphereComponent.h"
#include "DrawDebugHelpers.h"
#include "EngineUtils.h"
#include "Components/AudioComponent.h"
#include "UI/AbyssUIComponent.h"

void AbyssRecordReviewFrame(AAbyssGameMode* Game)
{
    // [AI: ChatGPT] 시작 - 검수에서만 원본 모델/수동 이동 검사체/공격 범위 표시
    if(FParse::Param(FCommandLine::Get(),TEXT("AbyssConsistencyDebug")))
    {
        if(auto* P=UGameplayStatics::GetPlayerPawn(Game,0))
        {
            if(auto* Sphere=P->FindComponentByClass<USphereComponent>())DrawDebugSphere(Game->GetWorld(),Sphere->GetComponentLocation(),Sphere->GetScaledSphereRadius(),16,FColor::Green,false,-1,0,2);
            for(const auto& Pair:Game->CreatureAnimations)if(IsValid(Pair.Key))
            {
                auto* A=Pair.Key.Get();auto* M=A->FindComponentByClass<USkeletalMeshComponent>();if(!M||!M->GetSkeletalMeshAsset())continue;
                const FVector At=A->GetActorLocation();if(FVector::DistSquared2D(At,P->GetActorLocation())>FMath::Square(8000.f))continue;
                DrawDebugBox(Game->GetWorld(),M->Bounds.Origin,M->Bounds.BoxExtent,FColor::Cyan,false,-1,0,2);
                if(A!=Game->RoamingKraken&&A->ActorHasTag(TEXT("AbyssCaveResident")))
                {
                    const auto B=M->GetSkeletalMeshAsset()->GetBounds();const FVector Scale=M->GetComponentScale().GetAbs();
                    DrawDebugBox(Game->GetWorld(),At+M->GetComponentQuat().RotateVector(B.Origin*Scale),B.BoxExtent*Scale,M->GetComponentQuat(),FColor::Green,false,-1,0,2);
                }
                else if(A!=Game->RoamingKraken)DrawDebugSphere(Game->GetWorld(),At+FVector(0,0,A->ActorHasTag(TEXT("AbyssBenthicHunter"))?65.f:0.f),60,16,FColor::Green,false,-1,0,2);
                const bool Kraken=A==Game->RoamingKraken;const float Radius=Kraken?650.f:A->ActorHasTag(TEXT("AbyssBobbitWorm"))?180.f:110.f;const float Z=Kraken?900.f:180.f;
                DrawDebugCylinder(Game->GetWorld(),At-FVector(0,0,Z),At+FVector(0,0,Z),Radius,24,FColor::Red,false,-1,0,1);
                DrawDebugLine(Game->GetWorld(),At,P->GetActorLocation(),FColor::Yellow,false,-1,0,1);
            }
        }
    }
    // [AI] 끝
    static const bool Enabled=FParse::Param(FCommandLine::Get(),TEXT("AbyssProfile"));
    if(!Enabled)return;
    static double Previous=0,WindowStart=0,Start=0;
    static TArray<float> Frames;
    static int32 AppFocusFrames=0,ViewportFocusFrames=0;
    static float MaxMouseDelta=0;
    const double Now=FPlatformTime::Seconds();
    if(!Previous){Previous=WindowStart=Start=Now;Frames.Reserve(512);return;}
    const float MS=(Now-Previous)*1000;Previous=Now;
    if(Frames.Num()<8192)Frames.Add(MS);
    AppFocusFrames+=FApp::HasFocus();
    ViewportFocusFrames+=GEngine && GEngine->GameViewport && GEngine->GameViewport->Viewport && GEngine->GameViewport->Viewport->HasFocus();
    if(auto* PC=UGameplayStatics::GetPlayerController(Game,0);PC && PC->PlayerInput)
        MaxMouseDelta=FMath::Max(MaxMouseDelta,FMath::Max(FMath::Abs(PC->PlayerInput->GetRawKeyValue(EKeys::MouseX)),FMath::Abs(PC->PlayerInput->GetRawKeyValue(EKeys::MouseY))));
    if(Now-WindowStart<5 || Frames.IsEmpty())return;
    float Sum=0;int32 Long=0,Over33=0;for(float F:Frames){Sum+=F;Long+=F>50;Over33+=F>33.3333f;}
    Frames.Sort();
    const auto Memory=FPlatformMemory::GetStats();
    auto O=MakeShared<FJsonObject>();O->SetNumberField(TEXT("seconds"),Now-Start);
    if(GEngine&&GEngine->GameViewport&&GEngine->GameViewport->Viewport){const auto Size=GEngine->GameViewport->Viewport->GetSizeXY();O->SetNumberField(TEXT("viewport_width"),Size.X);O->SetNumberField(TEXT("viewport_height"),Size.Y);}
    O->SetStringField(TEXT("phase"),!Game->bStartupUIReady ? TEXT("loading") : Game->bMenu ? TEXT("menu") : Game->EscapePhase>0 ? TEXT("escape") : TEXT("play"));
    if(auto* Player=UGameplayStatics::GetPlayerPawn(Game,0))
    {
        const FVector At=Player->GetActorLocation();TArray<TSharedPtr<FJsonValue>> XYZ;
        for(double V:{At.X,At.Y,At.Z})XYZ.Add(MakeShared<FJsonValueNumber>(V));
        O->SetArrayField(TEXT("player_position"),XYZ);
    }
    O->SetNumberField(TEXT("frame_interval_mean_ms"),Sum/Frames.Num());
    O->SetNumberField(TEXT("frame_interval_p95_ms"),Frames[FMath::Min(Frames.Num()-1,FMath::FloorToInt(Frames.Num()*.95f))]);
    O->SetNumberField(TEXT("frame_interval_p99_ms"),Frames[FMath::Min(Frames.Num()-1,FMath::FloorToInt(Frames.Num()*.99f))]);
    O->SetNumberField(TEXT("frame_interval_max_ms"),Frames.Last());O->SetNumberField(TEXT("frames_over_33ms"),Over33);
    O->SetNumberField(TEXT("frames"),Frames.Num());O->SetNumberField(TEXT("frames_over_50ms"),Long);
    O->SetNumberField(TEXT("app_focus_frames"),AppFocusFrames);
    O->SetNumberField(TEXT("viewport_focus_frames"),ViewportFocusFrames);
    O->SetNumberField(TEXT("max_raw_mouse_delta"),MaxMouseDelta);
    O->SetNumberField(TEXT("process_working_set_mb"),Memory.UsedPhysical/(1024.0*1024));
    // [AI: ChatGPT] 시작 - 반복 재시작의 현재 월드 리소스 계측
    if(FParse::Param(FCommandLine::Get(),TEXT("AbyssConsistencyLifecycle")))
    {
        int32 Actors=0,Components=0,Audio=0,UI=0;
        for(TActorIterator<AActor> It(Game->GetWorld());It;++It)if(IsValid(*It)&&!It->IsActorBeingDestroyed())
        {
            ++Actors;TArray<UActorComponent*> C;It->GetComponents(C);Components+=C.Num();
            for(auto* Item:C){Audio+=Item->IsA<UAudioComponent>();UI+=Item->IsA<UAbyssUIComponent>();}
        }
        O->SetNumberField(TEXT("live_actors"),Actors);O->SetNumberField(TEXT("actor_components"),Components);O->SetNumberField(TEXT("audio_components"),Audio);O->SetNumberField(TEXT("ui_components"),UI);
    }
    // [AI] 끝

    O->SetNumberField(TEXT("process_peak_working_set_mb"),Memory.PeakUsedPhysical/(1024.0*1024));
    // Profile every active creature in its original habitat; no movement or AI state is changed.
    TArray<TSharedPtr<FJsonValue>> Hunters;
    const APawn* Observer=UGameplayStatics::GetPlayerPawn(Game,0);
    for(const auto& Entry:Game->CreatureAnimations)
    {
        AActor* Actor=Entry.Key;
        auto* Mesh=Actor?Actor->FindComponentByClass<USkeletalMeshComponent>():nullptr;
        auto* Anim=Mesh?Cast<UAbyssBlendAnimInstance>(Mesh->GetAnimInstance()):nullptr;
        if(!Mesh||!Mesh->GetSkeletalMeshAsset()||!Anim)continue;
        auto H=MakeShared<FJsonObject>();H->SetStringField(TEXT("actor"),Actor->GetName());
        H->SetStringField(TEXT("mesh"),Mesh->GetSkeletalMeshAsset()->GetName());
        H->SetStringField(TEXT("clip"),GetNameSafe(Anim->Current()));H->SetNumberField(TEXT("anim_time"),Anim->ToTime);
        H->SetBoolField(TEXT("locomotion"),Anim->Current()==Entry.Value.Movement);
        H->SetBoolField(TEXT("stationary_species"),Actor->ActorHasTag(TEXT("AbyssBobbitWorm")));
        H->SetBoolField(TEXT("visible"),Mesh->IsVisible()&&!Actor->IsHidden());
        H->SetBoolField(TEXT("recently_rendered"),Mesh->WasRecentlyRendered(.5f));
        H->SetBoolField(TEXT("nearby_simulation"),!Game->ExplorationHomes.Contains(Actor)||(Observer&&FVector::DistSquared2D(Actor->GetActorLocation(),Observer->GetActorLocation())<=FMath::Square(4500.f)));
        const FVector At=Actor->GetActorLocation();
        TArray<TSharedPtr<FJsonValue>> Position;for(double V:{At.X,At.Y,At.Z})Position.Add(MakeShared<FJsonValueNumber>(V));
        H->SetArrayField(TEXT("position"),Position);
        const FVector Extent=Mesh->GetSkeletalMeshAsset()->GetBounds().BoxExtent*Mesh->GetComponentScale().GetAbs();
        H->SetNumberField(TEXT("radius"),FMath::Max(Extent.X,Extent.Y));
        TArray<TSharedPtr<FJsonValue>> Bones;
        for(int32 B=0;B<Mesh->GetNumBones();++B)
        {
            const FVector V=Actor->GetActorTransform().InverseTransformPosition(Mesh->GetBoneLocation(Mesh->GetBoneName(B)));
            TArray<TSharedPtr<FJsonValue>> XYZ;for(double N:{V.X,V.Y,V.Z})XYZ.Add(MakeShared<FJsonValueNumber>(N));
            Bones.Add(MakeShared<FJsonValueArray>(XYZ));
        }
        H->SetArrayField(TEXT("pose"),Bones);Hunters.Add(MakeShared<FJsonValueObject>(H));
    }
    O->SetArrayField(TEXT("hunters"),Hunters);
    FString Json;FJsonSerializer::Serialize(O,TJsonWriterFactory<TCHAR,TCondensedJsonPrintPolicy<TCHAR>>::Create(&Json));
    const FString Folder=FPaths::ProjectSavedDir()/TEXT("Automation/Review");IFileManager::Get().MakeDirectory(*Folder,true);
    const FString Path=Folder/FString::Printf(TEXT("Perf-%u.jsonl"),FPlatformProcess::GetCurrentProcessId());
    FFileHelper::SaveStringToFile(Json+TEXT("\n"),*Path,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append);
    UE_LOG(LogTemp,Display,TEXT("ABYSS_PERF mean=%.2fms p95=%.2fms rss=%.0fMB"),Sum/Frames.Num(),Frames[FMath::Min(Frames.Num()-1,FMath::FloorToInt(Frames.Num()*.95f))],Memory.UsedPhysical/(1024.0*1024));
    Frames.Reset();AppFocusFrames=ViewportFocusFrames=0;MaxMouseDelta=0;WindowStart=Now;
}
// [AI] 끝
