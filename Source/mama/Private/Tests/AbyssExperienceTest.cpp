// [AI: ChatGPT] 시작 - 플레이 편의·튜토리얼·일시정지 UI 구현
#include "Game/AbyssExperienceComponent.h"
#include "Game/AbyssGameMode.h"
#include "Drone/AbyssDroneComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Dom/JsonObject.h"
#include "Misc/AutomationTest.h"
#include "Kismet/GameplayStatics.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbyssExperienceRulesTest,"Abyss.Experience.Progress",
    EAutomationTestFlags::ClientContext|EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FAbyssExperienceRulesTest::RunTest(const FString& Parameters)
{
    FAbyssExperienceProgress P;
    TestEqual(TEXT("Building names hide asset identifiers"),UAbyssExperienceComponent::RoomName(TEXT("AbyssInterior_Lobby_SM_Block_05_13")),FString(TEXT("침수 건물 13동")));
    TestTrue(TEXT("Old saves deserialize"),UAbyssExperienceComponent::Deserialize(nullptr,P));
    TestTrue(TEXT("Old players are not forced through the first tutorial"),P.bSkipped);
    auto* E=NewObject<UAbyssExperienceComponent>();E->Mark(UAbyssExperienceComponent::Move|UAbyssExperienceComponent::Look);E->Progress.Visited.Add(TEXT("AbyssInterior_Bank"));
    TestTrue(TEXT("New progress roundtrips"),UAbyssExperienceComponent::Deserialize(E->ToJson(),P));
    TestEqual(TEXT("Seen hints persist"),P.Seen,3);TestEqual(TEXT("Room history persists"),P.Visited.Num(),1);
    E->SetTutorial(false);TestTrue(TEXT("Tutorial can be skipped"),E->Progress.bSkipped);E->SetTutorial(true);TestFalse(TEXT("Hints can resume without resetting progress"),E->Progress.bSkipped);TestEqual(TEXT("Progress retained on enabling"),E->Progress.Seen,3);
    auto Invalid=E->ToJson();Invalid->SetNumberField(TEXT("seen"),1024);TestFalse(TEXT("Unknown progress bits rejected"),UAbyssExperienceComponent::Deserialize(Invalid,P));
    Invalid=E->ToJson();TArray<TSharedPtr<FJsonValue>> Rooms{MakeShared<FJsonValueString>(TEXT("invalid_room"))};Invalid->SetArrayField(TEXT("visited"),Rooms);TestFalse(TEXT("Invalid room tags rejected"),UAbyssExperienceComponent::Deserialize(Invalid,P));
    return true;
}
#endif

void AAbyssGameMode::RunExperienceCheck()
{
    if(SmokeStage!=-3 || Elapsed<.5f)return;
    bool Passed=true;int32 Checks=0;
    auto Check=[&](bool OK,const TCHAR* Name){++Checks;Passed&=OK;UE_LOG(LogTemp,Display,TEXT("EXPERIENCE_TEST %s: %s"),OK ? TEXT("PASS") : TEXT("FAIL"),Name);};
    auto* P=UGameplayStatics::GetPlayerPawn(this,0);if(!P)return;
    const FVector Original=P->GetActorLocation();const float Time=Elapsed,Air=Oxygen;
    bHasStarted=true;bMenu=false;OpenPauseMenu();Tick(2.f);
    Check(bMenu&&bPauseMenu&&Elapsed==Time&&Oxygen==Air,TEXT("Pause freezes world progression and oxygen"));ResumeFromPause();
    Check(!bMenu&&!bPauseMenu&&P->GetActorLocation().Equals(Original),TEXT("Resume keeps current run and position without loading"));
    const auto* Bay=CityInteriors.FindByPredicate([](const FAbyssCityInterior& R){return R.Roof&&R.Roof->ActorHasTag(TEXT("AbyssInterior_RepairBay"));});
    const FAbyssCityWall* Gantry=Bay?Bay->Walls.FindByPredicate([](const FAbyssCityWall& W){return W.Component&&W.Component->GetStaticMesh()&&W.Component->GetStaticMesh()->GetName()==TEXT("SM_RepairBay_Gantry");}):nullptr;
    Check(Gantry&&Gantry->OriginalMaterials.Num()>0,TEXT("Repair bay gantry participates in the existing cutaway"));
    if(Gantry)
    {
        const auto Collision=Gantry->Component->GetCollisionEnabled();
        P->SetActorLocation(FVector(Bay->Center.X,Bay->Center.Y,74));UpdateBuilding();
        Check(Gantry->Component->GetMaterial(0)==CityWallGlass&&Gantry->Component->GetCollisionEnabled()==Collision,TEXT("Inside bay gantry becomes transparent without changing collision"));
        P->SetActorLocation(FVector(Bay->Center.X+Bay->Extent.X+100,Bay->Center.Y,74));UpdateBuilding();
        Check(Gantry->Component->GetMaterial(0)==Gantry->OriginalMaterials[0],TEXT("Leaving bay restores gantry original material"));
        P->SetActorLocation(Original);UpdateBuilding();
    }
    auto SavedSites=Sites;Sites.Empty();
    FAbyssSite Site;Site.Kind=FAbyssSite::LootCache;Site.Position=CheckpointPosition+FVector(40,0,70);Site.Name=TEXT("fixture");Sites.Add(Site);
    P->SetActorLocation(CheckpointPosition+FVector(0,0,70));Check(InteractionTarget()==-2,TEXT("Closest checkpoint takes focus"));
    P->SetActorLocation(Site.Position);Check(InteractionTarget()==0,TEXT("Closer item takes focus instead of the checkpoint"));
    FVector Safe;Check(Experience->SafeRestorePoint(Experience->Home+FVector(100000,100000,0),Safe)&&FVector::Dist2D(Safe,Experience->Home)<400,TEXT("Invalid distant location falls back near the known home"));
    auto* Wall=GetWorld()->SpawnActor<AActor>();auto* Box=NewObject<UBoxComponent>(Wall);Wall->SetRootComponent(Box);Box->SetBoxExtent(FVector(70,70,250));Box->SetCollisionProfileName(TEXT("BlockAll"));Box->RegisterComponent();Wall->SetActorLocation(Original);
    Check(Experience->SafeRestorePoint(Original,Safe)&&!Safe.Equals(Original,1.f),TEXT("Blocked saved point is replaced with a clear floor point"));Wall->Destroy();
    Sites=SavedSites;P->SetActorLocation(Original);bSmokeTest=false;NoticeTime=0;
    Notify(TEXT("critical"),TEXT("warning"),100);const int32 Serial=NoticeSerial;Notify(TEXT("low priority"),TEXT("info"),20);
    Check(Notice==TEXT("critical")&&NoticeSerial==Serial,TEXT("Routine notices cannot replace an active urgent warning"));
    NoticeTime=0;Notify(TEXT("new info"));Check(Notice==TEXT("new info"),TEXT("Routine notices resume after the urgent warning expires"));bSmokeTest=true;
// [AI: ChatGPT] 시작 - 피격 표시와 무적 시간 분리 회귀 검사
    const float SavedHealth=Health;Health=100;DamageCooldown=0;Experience->LoadGrace=0;
    DamageDiver(5);Check(Health==95&&HurtFeedbackRemaining>0,TEXT("Actual damage starts the red-edge feedback"));
    DamageCooldown=100;HurtFeedbackRemaining=0;DamageDiver(5);
    Check(Health==95&&HurtFeedbackRemaining==0,TEXT("Invulnerability alone cannot create a false hit overlay"));Health=SavedHealth;
// [AI] 끝
    SmokeStage=-99;UE_LOG(LogTemp,Display,TEXT("EXPERIENCE_TEST %s (%d checks)"),Passed?TEXT("ALL PASSED"):TEXT("FAILED"),Checks);FPlatformMisc::RequestExitWithStatus(false,Passed?0:1);
}
// [AI] 끝
