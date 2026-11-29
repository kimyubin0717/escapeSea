// [AI: ChatGPT] 시작 - 탈출 연출 회귀 검사
#include "Game/AbyssGameMode.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"

void AAbyssGameMode::RunEscapeCheck()
{
    if(SmokeStage!=-3 || Elapsed<.5f)return;
    SmokeStage=-99;bool Passed=true;int32 Checks=0;
    auto Check=[&](bool OK,const TCHAR* Name){++Checks;Passed&=OK;UE_LOG(LogTemp,Display,TEXT("ESCAPE_TEST %s: %s"),OK?TEXT("PASS"):TEXT("FAIL"),Name);};
    auto* Player=UGameplayStatics::GetPlayerPawn(this,0);
    Check(BeginEscapeEncounter(),TEXT("Escape starts with the current submarine"));
    if(!EscapeCamera || EscapeVessels.IsEmpty()){FPlatformMisc::RequestExitWithStatus(false,1);return;}
    AActor* Props=EscapeProps;ACameraActor* Camera=EscapeCamera;
    TickEscapeEncounter(.01f);
    FCollisionQueryParams ViewQuery;ViewQuery.AddIgnoredActor(Player);for(AActor* A:EscapeVessels)ViewQuery.AddIgnoredActor(A);
    Check(!GetWorld()->LineTraceTestByChannel(Camera->GetActorLocation(),EscapeVessels[0]->GetActorLocation()+FVector(0,0,350),ECC_Visibility,ViewQuery),TEXT("Opening shot has clear sight to the submarine instead of roof beams"));
    Check(BeginEscapeEncounter()&&EscapeProps==Props&&EscapeCamera==Camera,TEXT("Repeated boarding creates no duplicate props or cameras"));
    Check(Player->IsHidden()&&!Player->GetActorEnableCollision(),TEXT("Boarded diver cannot block the submarine"));
    Check(EscapeGrips.Num()==2&&EscapeGrips[0]->GetSkeletalMeshAsset()&&EscapeGrips[1]->GetSkeletalMeshAsset(),TEXT("Two wrapping tentacles have skeletal assets"));
    TickEscapeEncounter(4.f);
    Check(EscapePhase==1&&EscapeGrips[0]->IsVisible()&&EscapeCamera->GetCameraComponent()->FieldOfView==58.f,TEXT("External shot shows the tentacle capture"));
    SkipEscapeShot();TickEscapeEncounter(.01f);
    Check(EscapePhase==2&&EscapeProgress==0,TEXT("Skipping the shot still requires steering"));
    TickEscapeEncounter(.1f);
    Check(EscapeCamera->GetCameraComponent()->FieldOfView==80.f&&EscapeLights.Num()==2&&EscapeLights[0]->Intensity>0,TEXT("First-person emergency cabin lights activate"));
    bHasStarted=true;OpenPauseMenu();const float Clock=EscapeClock;Tick(2.f);
    Check(bPauseMenu&&EscapeClock==Clock,TEXT("Pause freezes the escape encounter"));ResumeFromPause();
    EscapeTimeLeft=.01f;TickEscapeEncounter(.02f);
    Check(EscapePhase==5,TEXT("Steering timeout offers retry instead of a soft lock"));
    SkipEscapeShot();Check(EscapePhase==2&&EscapeTimeLeft==18&&EscapeProgress==0,TEXT("Retry resets the steering challenge"));
    EscapeInputClock=1;SteerEscape(-1);const float Progress=EscapeProgress;
    SteerEscape(1);Check(EscapeProgress==Progress,TEXT("Duplicate rapid inputs respect the minimum interval"));
    EscapeInputClock=1;SteerEscape(-1);Check(EscapeProgress<Progress,TEXT("Repeating the same side cannot win the challenge"));
    for(int32 I=0;I<24&&EscapePhase==2;++I){EscapeInputClock=1;SteerEscape(I%2?1:-1);}
    Check(EscapePhase==3,TEXT("Alternating steering releases the submarine"));
    TickEscapeEncounter(4.6f);
    Check(bEnded&&bWon&&bEscapeEncounterComplete,TEXT("Release shot finishes in victory"));
    ResetEscapeEncounter();
    Check(!EscapeCamera&&!EscapeProps&&EscapeGrips.IsEmpty()&&EscapeLights.IsEmpty()&&EscapeVessels.IsEmpty(),TEXT("Reset clears temporary escape actors and state"));
    Check(!Player->IsHidden()&&Player->GetActorEnableCollision()&&UGameplayStatics::GetPlayerController(this,0)->GetViewTarget()==Player,TEXT("Reset restores the diver and normal camera"));
    UE_LOG(LogTemp,Display,TEXT("ESCAPE_TEST %s (%d checks)"),Passed?TEXT("ALL PASSED"):TEXT("FAILED"),Checks);
    FPlatformMisc::RequestExitWithStatus(false,Passed?0:1);
}
// [AI] 끝
