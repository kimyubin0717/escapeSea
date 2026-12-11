// [AI: ChatGPT] 시작 - 탈출 연출 회귀 검사
#include "Components/InstancedStaticMeshComponent.h"
#include "Game/AbyssGameMode.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "Components/PointLightComponent.h"
#include "Components/SplineMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Player/AbyssController.h"
#include "GameFramework/PlayerInput.h"
#include "InputKeyEventArgs.h"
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
    if(auto* Data=EscapeGrips[0]->GetSkeletalMeshAsset()->GetResourceForRendering();Data&&!Data->LODRenderData.IsEmpty())
    {const auto& V=Data->LODRenderData[0].StaticVertexBuffers.PositionVertexBuffer;FVector Sum=FVector::ZeroVector;int32 N=0;
        for(uint32 I=0;I<V.GetNumVertices();++I){const FVector P(V.VertexPosition(I));if(P.Z<110&&P.Z>0&&FMath::Abs(P.X)<80){Sum+=P;++N;}}
        UE_LOG(LogTemp,Display,TEXT("ESCAPE_GRIP_ROOT_DIAG n=%d near_root=%s"),N,*(N?Sum/N:FVector::ZeroVector).ToString());}

    Check(EscapePhase==4,TEXT("Boarding enters first-person ready state"));
    const FVector Docked=EscapeVessels[0]->GetActorLocation();TickEscapeEncounter(2.f);
    Check(EscapePhase==4&&EscapeVessels[0]->GetActorLocation()==Docked&&!bEnded,TEXT("Boarding waits for departure key without moving or winning"));
    bool Sealed=true;
    for(AActor* A:EscapeVessels)if(A->ActorHasTag(TEXT("AbyssMk2Attachment")))
    {auto* P=A->GetAttachParentActor();auto* C=P?Cast<UStaticMeshComponent>(P->GetRootComponent()):nullptr;const FName Socket=A->GetAttachParentSocketName();
        FTransform Expected=C?C->GetSocketTransform(Socket):FTransform::Identity;if(C){Expected.SetScale3D(C->GetComponentScale());Expected.SetRotation(C->GetComponentQuat());}
        Sealed&=C&&C->DoesSocketExist(Socket)&&A->GetActorTransform().Equals(Expected,.2f);}
    Check(Sealed,TEXT("All submarine attachments close at their own mount sockets"));
    auto* PC=Cast<AAbyssController>(UGameplayStatics::GetPlayerController(this,0));
    PC->PlayerInput->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::F,IE_Pressed,1));PC->PlayerTick(.001f);
    Check(EscapePhase==1&&EscapeClock==0,TEXT("First native F press starts departure immediately"));
    PC->PlayerInput->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::F,IE_Released,0));TickEscapeEncounter(.01f);
    FCollisionQueryParams ViewQuery;ViewQuery.AddIgnoredActor(Player);for(AActor* A:EscapeVessels)ViewQuery.AddIgnoredActor(A);
    Check(EscapePhase==1&&Camera->GetCameraComponent()->FieldOfView==80,TEXT("Departure begins in first-person driver view"));
    Check(BeginEscapeEncounter()&&EscapeProps==Props&&EscapeCamera==Camera,TEXT("Repeated boarding creates no duplicate props or cameras"));
    Check(Player->IsHidden()&&!Player->GetActorEnableCollision(),TEXT("Boarded diver cannot block the submarine"));
    Check(EscapeGrips.Num()==2&&EscapeGrips[0]->GetSkeletalMeshAsset()&&EscapeGrips[1]->GetSkeletalMeshAsset(),TEXT("Two wrapping tentacles have skeletal assets"));
    Check(!RoamingKraken||RoamingKraken->IsHidden(),TEXT("Roaming Kraken is hidden while the cinematic double is active"));
    TickEscapeEncounter(4.f);
    Check(EscapePhase==1&&EscapeKraken->IsVisible()&&EscapeVessels[0]->GetActorLocation().Z>Docked.Z+300&&FMath::Abs(EscapeVessels[0]->GetActorLocation().Y-Docked.Y)>2500,TEXT("Hull leaves the bay straight away and climbs while the kraken approaches"));
    const FVector BeforeApproach=EscapeKraken->GetComponentLocation()-EscapeVessels[0]->GetActorLocation();TickEscapeEncounter(1.9f);
    Check(EscapePhase==1&&EscapeGrips[0]->IsVisible()&&EscapeCamera->GetCameraComponent()->FieldOfView>=45.f&&EscapeCamera->GetCameraComponent()->FieldOfView<=75.f,TEXT("External shot shows the tentacle capture"));
    Check(EscapeGripRoots.Num()==2&&EscapeGripRoots[0]->IsVisible()&&EscapeGrips[0]->Bounds.GetBox().Min.Z>500,TEXT("Tentacle roots are connected and clear of the seabed"));
    TickEscapeEncounter(.5f);
    Check(FVector::Dist(BeforeApproach,EscapeKraken->GetComponentLocation()-EscapeVessels[0]->GetActorLocation())>300,TEXT("Kraken body lunges toward the ship during capture"));
    SkipEscapeShot();TickEscapeEncounter(.01f);
    Check(EscapePhase==2&&EscapeProgress==0,TEXT("Skipping the shot still requires steering"));
    TickEscapeEncounter(.1f);
    Check(EscapeCamera->GetCameraComponent()->FieldOfView==80.f&&EscapeLights.Num()==2&&EscapeLights[0]->Intensity>0,TEXT("First-person emergency cabin lights activate"));
    bHasStarted=true;OpenPauseMenu();const float Clock=EscapeClock;Tick(2.f);
    Check(bPauseMenu&&EscapeClock==Clock&&UGameplayStatics::IsGamePaused(this),TEXT("Pause freezes the escape encounter and the world"));ResumeFromPause();Tick(0.f);Check(!UGameplayStatics::IsGamePaused(this),TEXT("Resume unpauses the world"));
    EscapeTimeLeft=.01f;TickEscapeEncounter(.02f);
    Check(EscapePhase==5&&!bEnded,TEXT("Steering timeout starts the crush sequence"));
    {const FVector Scale=EscapeVessels[0]->GetActorScale3D();TickEscapeEncounter(1.8f);
     Check(EscapeVessels[0]->GetActorScale3D().Z<Scale.Z*.8f&&EscapeBlood&&EscapeBlood->IsVisible(),TEXT("Crush squeezes the hull and spills blood"));
     SkipEscapeShot();TickEscapeEncounter(.01f);
     Check(bEnded&&!bWon&&Ending.Contains(TEXT("짓눌")),TEXT("Failed steering ends the run with a crush death"));}
    // Back to a fresh steering attempt for the success path.
    bEnded=false;EscapePhase=2;EscapeClock=0;EscapeProgress=0;EscapeTimeLeft=18;EscapeLastSide=0;
    EscapeInputClock=1;SteerEscape(-1);const float Progress=EscapeProgress;
    SteerEscape(1);Check(EscapeProgress==Progress,TEXT("Duplicate rapid inputs respect the minimum interval"));
    EscapeInputClock=1;SteerEscape(-1);Check(EscapeProgress<Progress,TEXT("Repeating the same side cannot win the challenge"));
    for(int32 I=0;I<24&&EscapePhase==2;++I){EscapeInputClock=1;SteerEscape(I%2?1:-1);}
    Check(EscapePhase==3,TEXT("Alternating steering releases the submarine"));
    TickEscapeEncounter(EscapeReleaseTime+.1f);
    Check(bEnded&&bWon&&bEscapeEncounterComplete,TEXT("Release shot finishes in victory"));
    const auto Vessels=EscapeVessels;const auto Originals=EscapeVesselOrigins;const auto Sockets=EscapeVesselSockets;
    ResetEscapeEncounter();
    bool Restored=true;for(int32 I=0;I<Vessels.Num();++I)Restored&=Vessels[I]->GetActorTransform().Equals(Originals[I],.2f)&&Vessels[I]->GetAttachParentSocketName()==Sockets[I];
    Check(Restored,TEXT("Reset restores every original berth and attachment transform"));
    Check(!EscapeCamera&&!EscapeProps&&EscapeGrips.IsEmpty()&&EscapeLights.IsEmpty()&&EscapeVessels.IsEmpty(),TEXT("Reset clears temporary escape actors and state"));
    Check(!RoamingKraken||!RoamingKraken->IsHidden(),TEXT("Reset restores roaming Kraken visibility"));
    Check(!Player->IsHidden()&&Player->GetActorEnableCollision()&&UGameplayStatics::GetPlayerController(this,0)->GetViewTarget()==Player,TEXT("Reset restores the diver and normal camera"));
    UE_LOG(LogTemp,Display,TEXT("ESCAPE_TEST %s (%d checks)"),Passed?TEXT("ALL PASSED"):TEXT("FAILED"),Checks);
    FPlatformMisc::RequestExitWithStatus(false,Passed?0:1);
}
// [AI] 끝
