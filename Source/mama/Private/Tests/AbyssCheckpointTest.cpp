// [AI: ChatGPT] 시작 - 시작 로딩·잠수함 중간 저장 구현
#include "Game/AbyssGameMode.h"
#include "Drone/AbyssDroneComponent.h"
#include "Save/AbyssSaveService.h"
#include "Inventory/AbyssInventoryComponent.h"
#include "Characters/AbyssDiver.h"
#include "Characters/AbyssBlendAnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "Dom/JsonObject.h"

void AAbyssGameMode::RunCheckpointCheck()
{
    if(SmokeStage!=-3 || Elapsed<.5f)return;
    bool Passed=true;int32 Checks=0;
    auto Check=[&](bool OK,const TCHAR* Name){++Checks;Passed&=OK;UE_LOG(LogTemp,Display,TEXT("CHECKPOINT_TEST %s: %s"),OK ? TEXT("PASS") : TEXT("FAIL"),Name);};
    const FString Manual=FAbyssSaveService::SavePath(this,true),Auto=FAbyssSaveService::SavePath(this);
    if(!Manual.Contains(TEXT("Automation/Checkpoint/")) || !Auto.Contains(TEXT("Automation/Checkpoint/")))
    {UE_LOG(LogTemp,Error,TEXT("CHECKPOINT_TEST refusing non-fixture paths"));FPlatformMisc::RequestExitWithStatus(false,1);return;}
    auto* P=UGameplayStatics::GetPlayerPawn(this,0);
    Check(bWorldReady&&bStartupUIReady,TEXT("World initialized and non-rendering execution bypasses UI wait"));
    Check(P && CheckpointMarker,TEXT("Accessible save marker exists beside the submarine"));
    if(!P || !CheckpointMarker){FPlatformMisc::RequestExitWithStatus(false,1);return;}
    P->SetActorLocation(CheckpointPosition+FVector(0,0,70));bMenu=false;bInventory=false;
    Check(AtCheckpoint(),TEXT("Standing at the submarine save point is eligible"));
    Oxygen=123;Health=85;BatteryRemaining=65;Elapsed=100;Inventory[0]=1;Repaired[0]=true;FinsRemaining=32;
    FAbyssDroneState State;State.bRecovered=true;State.Candidates={0,2,3};State.Reasons={TEXT("fixture"),TEXT("fixture"),TEXT("fixture")};State.Selected=3;State.Cooldown=17;DroneSupport->Restore(State);
    bSmokeTest=false;const bool Saved=SaveAtCheckpoint();bSmokeTest=true;
    Check(Saved && FAbyssSaveService::HasSave(this,true),TEXT("Submarine interaction writes the manual slot"));
    Check(Manual!=Auto,TEXT("Manual and automatic slots have different paths"));
    FString Before,After;FFileHelper::LoadFileToString(Before,*Manual);
    P->SetActorLocation(CheckpointPosition+FVector(1000,0,70));Oxygen=70;Elapsed=200;
    Check(!AtCheckpoint()&&!SaveAtCheckpoint(),TEXT("Saving away from the submarine is rejected"));
    bSmokeTest=false;const bool AutoSaved=FAbyssSaveService::SaveRun(this);bSmokeTest=true;
    FFileHelper::LoadFileToString(After,*Manual);Check(AutoSaved&&Before==After,TEXT("Automatic save does not overwrite the manual checkpoint"));
    bHidden=true;Memory=3;for(auto& Enemy:ExtraHunters)Enemy.Memory=3;
    auto* Diver=Cast<AAbyssDiver>(P);if(Diver)Diver->PlayAction(TEXT("Hit"));
    UpdateCreatureAnimation(Hunter,false,false,true);
    auto* HunterMesh=Hunter?Hunter->FindComponentByClass<USkeletalMeshComponent>():nullptr;
    auto* HunterAnim=HunterMesh?Cast<UAbyssBlendAnimInstance>(HunterMesh->GetAnimInstance()):nullptr;
    Check(HunterAnim&&HunterAnim->Current()==CreatureAnimations.FindChecked(Hunter).Attack,TEXT("A real hunter attack is active before rewinding saved time"));
    CavePatrols.FindOrAdd(Hunter).Refresh=Elapsed+10;StreetLightInterests.FindOrAdd(Hunter).Until=Elapsed+10;
    Check(FAbyssSaveService::LoadRun(this,true),TEXT("Manual checkpoint loads through the existing save service"));
    UpdateCreatureAnimation(Hunter,true,false,false);
    Check(HunterAnim&&HunterAnim->Current()==CreatureAnimations.FindChecked(Hunter).Movement,TEXT("Loading earlier time immediately releases old attack animation locks"));
    Check(CavePatrols.IsEmpty()&&StreetLightInterests.IsEmpty(),TEXT("Loading earlier time clears future patrol and lamp reservations"));
    Check(!bHidden&&!bChasing&&Memory==0&&Diver&&Diver->ActionRemaining==0,TEXT("Loaded location cannot inherit unsaved hiding pursuit or diver one-shot state"));
    Check(Oxygen==123&&Health==85&&BatteryRemaining==65&&Elapsed==100&&Inventory[0]==1&&Repaired[0]&&FinsRemaining==32,TEXT("Resources, equipment, repairs and game time are restored"));
    Check(AtCheckpoint(),TEXT("Manual load returns the player to the submarine"));
    Check(DroneSupport->State.Selected==3&&DroneSupport->State.Cooldown==17&&DroneSupport->Drone,TEXT("Chosen drone and remaining cooldown are restored"));
    Check(FAbyssSaveService::LoadRun(this)&&Oxygen==70&&Elapsed==200,TEXT("Recent automatic save can still be loaded separately"));
    P->SetActorLocation(CheckpointPosition+FVector(0,0,70));bMenu=true;Check(!AtCheckpoint()&&!SaveAtCheckpoint(),TEXT("Menu state cannot write a manual checkpoint"));bMenu=false;
    EscapePhase=2;Check(!AtCheckpoint()&&!SaveAtCheckpoint(),TEXT("Escape encounter cannot write a manual checkpoint"));EscapePhase=0;
    bSmokeTest=false;const bool Replaced=SaveAtCheckpoint();bSmokeTest=true;
    Check(Replaced&&IFileManager::Get().FileExists(*(Manual+TEXT(".bak"))),TEXT("Replacing a manual checkpoint keeps a previous-file backup"));
    FFileHelper::LoadFileToString(Before,*Manual);
    const FString Temp=Manual+TEXT(".tmp");IFileManager::Get().MakeDirectory(*Temp,true);
    bSmokeTest=false;const bool Failed=SaveAtCheckpoint();bSmokeTest=true;
    FFileHelper::LoadFileToString(After,*Manual);Check(!Failed&&Before==After,TEXT("Failed temporary write preserves the existing manual checkpoint"));
    IFileManager::Get().DeleteDirectory(*Temp,false,false);
    bSmokeTest=false;const bool AutoReplaced=FAbyssSaveService::SaveRun(this);bSmokeTest=true;
    Check(AutoReplaced&&IFileManager::Get().FileExists(*(Auto+TEXT(".bak"))),TEXT("Replacing an automatic save keeps its previous-file backup"));
    FFileHelper::LoadFileToString(Before,*Auto);
    const FString AutoTemp=Auto+TEXT(".tmp");IFileManager::Get().MakeDirectory(*AutoTemp,true);
    Oxygen=42;bSmokeTest=false;const bool AutoFailed=FAbyssSaveService::SaveRun(this);bSmokeTest=true;
    FFileHelper::LoadFileToString(After,*Auto);
    Check(!AutoFailed&&Before==After,TEXT("Failed temporary write preserves the existing automatic save"));
    IFileManager::Get().DeleteDirectory(*AutoTemp,false,false);
    Check(FAbyssSaveService::LoadRun(this),TEXT("Automatic save still loads after a failed replacement"));
    for(int32 K=0;K<4;++K)Inventory[K]=K==0?46:0;
    Cargo->Sync(Inventory);
    const int32 Cache=Sites.IndexOfByPredicate([](const FAbyssSite& S){return S.Kind==FAbyssSite::LootCache;});
    Check(Cache!=INDEX_NONE&&Cargo->Items.Num()==47,TEXT("Full cargo fixture occupies all forty-nine cells"));
    if(Cache!=INDEX_NONE)
    {
        const bool Used=Sites[Cache].bUsed;const int32 Reward=Sites[Cache].CacheReward;
        Sites[Cache].bUsed=false;Sites[Cache].CacheReward=0;SalvageSite=Cache;FinishSalvage(true);
        Check(!Sites[Cache].bUsed&&Inventory[0]==46,TEXT("Full cargo rejects salvage without consuming its source"));
        Check(!TryCollectPart(3)&&Inventory[3]==0,TEXT("Full cargo rejects a reserve tank without changing counts"));
        bSmokeTest=false;const bool FullSaved=FAbyssSaveService::SaveRun(this);bSmokeTest=true;
        Check(FullSaved&&FAbyssSaveService::LoadRun(this),TEXT("Full cargo after refused pickup still saves and loads"));
        Sites[Cache].bUsed=Used;Sites[Cache].CacheReward=Reward;
    }
    bool HistorySaved=true;bSmokeTest=false;
    for(int32 I=0;I<12;++I){Elapsed=500+I*10;Health=80;Oxygen=90;HistorySaved&=FAbyssSaveService::SaveRun(this);}
    bSmokeTest=true;
    auto History=FAbyssSaveService::ReadHistory(this);
    Check(HistorySaved&&History.Num()==10,TEXT("Recent save history is persisted and bounded to ten records"));
    Check(History.Num()==10&&History[0]->AsObject()->GetNumberField(TEXT("elapsed"))==610&&History.Last()->AsObject()->GetNumberField(TEXT("elapsed"))==520,TEXT("Rapid consecutive saves retain the ten newest points in time"));
    if(History.Num()>1)
    {
        const auto Point=History[1]->AsObject();const FString Id=Point->GetStringField(TEXT("id"));
        const float Expected=Point->GetNumberField(TEXT("elapsed"));
        bEnded=true;Health=0;Elapsed=999;
        Check(FAbyssSaveService::LoadRun(this,false,Id)&&!bEnded&&Health==80&&Elapsed==Expected,TEXT("Death can restore a selected earlier save with resources and time"));
        bMenu=true;bHasStarted=false;
        Check(FAbyssSaveService::LoadRun(this,false,Id)&&!bMenu&&bHasStarted&&Elapsed==Expected,TEXT("Startup menu can load the selected persisted save"));
        const float BeforeTime=Elapsed;
        Check(!FAbyssSaveService::LoadRun(this,false,TEXT("../Run"))&&Elapsed==BeforeTime,TEXT("Save selection rejects paths without changing the run"));
        Check(!FAbyssSaveService::LoadRun(this,false,FGuid::NewGuid().ToString(EGuidFormats::Digits))&&Elapsed==BeforeTime,TEXT("Missing selected record leaves the current run intact"));
    }
    P->SetActorLocation(CheckpointPosition+FVector(130,0,70));
    auto* Wall=GetWorld()->SpawnActor<AActor>();auto* Box=NewObject<UBoxComponent>(Wall);Wall->SetRootComponent(Box);Box->SetBoxExtent(FVector(10,70,60));Box->SetCollisionProfileName(TEXT("BlockAll"));Box->RegisterComponent();Wall->SetActorLocation(CheckpointPosition+FVector(65,0,70));
    Check(!AtCheckpoint(),TEXT("Save interaction cannot reach through a wall"));Wall->Destroy();
    SmokeStage=-99;UE_LOG(LogTemp,Display,TEXT("CHECKPOINT_TEST %s (%d checks)"),Passed ? TEXT("ALL PASSED") : TEXT("FAILED"),Checks);FPlatformMisc::RequestExitWithStatus(false,Passed ? 0 : 1);
}
// [AI] 끝
