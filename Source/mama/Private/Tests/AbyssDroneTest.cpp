// [AI: ChatGPT] 시작 - 탐사 보조 드론 기능 구현
#include "Drone/AbyssDroneComponent.h"
#include "Game/AbyssGameMode.h"
#include "Characters/AbyssDiver.h"
#include "Player/AbyssController.h"
#include "GameFramework/PlayerInput.h"
#include "InputKeyEventArgs.h"
#include "InputCoreTypes.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Save/AbyssSaveService.h"
#include "Inventory/AbyssInventoryComponent.h"
#include "Misc/FileHelper.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "Kismet/GameplayStatics.h"

void AAbyssGameMode::RunDroneCheck()
{
    if(SmokeStage!=-3 || Elapsed<.5f)return;
    auto* P=Cast<AAbyssDiver>(UGameplayStatics::GetPlayerPawn(this,0));if(!P)return;
    bool Passed=true;int32 Checks=0;
    auto Check=[&](bool OK,const TCHAR* Name){++Checks;Passed&=OK;UE_LOG(LogTemp,Display,TEXT("DRONE_TEST %s: %s"),OK ? TEXT("PASS") : TEXT("FAIL"),Name);};
    FAbyssDroneNeed Need;Need.Oxygen=.05f;Need.Battery=.8f;
    auto Scores=UAbyssDroneComponent::Scores(Need);Check(Scores[0]>Scores[1],TEXT("Low oxygen prioritizes supply"));
    Need.Oxygen=1;Need.Battery=1;Need.Missing=2;Scores=UAbyssDroneComponent::Scores(Need);Check(Scores[1]>Scores[0],TEXT("Missing next-stage parts raise parts score"));
    Need.Missing=0;Check(UAbyssDroneComponent::Scores(Need)[1]<Scores[1],TEXT("Sufficient parts lower recommendation"));
    Need.HurtAge=0;Need.ChaseAge=0;Scores=UAbyssDroneComponent::Scores(Need);Check(Scores[2]>Scores[0]&&Scores[3]>Scores[0],TEXT("Recent damage and chase raise safety scores"));
    Need.HurtAge=46;Need.ChaseAge=46;auto OldScores=UAbyssDroneComponent::Scores(Need);Need.HurtAge=120;Need.ChaseAge=120;Check(OldScores==UAbyssDroneComponent::Scores(Need),TEXT("History older than 45 seconds expires"));
    bool Valid=true,Deterministic=true,Varies=false;int32 Counts[5]={0,0,0,0,0};auto First=UAbyssDroneComponent::Draw({10,1,1,1,1},0);
    for(int32 Seed=0;Seed<1000;++Seed)
    {
        auto C=UAbyssDroneComponent::Draw({10,1,1,1,1},Seed);TSet<int32> Unique;for(int32 Id:C)Unique.Add(Id);
        Valid&=C.Num()==3 && Unique.Num()==3 && C[0]==0;
        Deterministic&=C==UAbyssDroneComponent::Draw({10,1,1,1,1},Seed);Varies|=C!=First;
        for(int32 Id:C)++Counts[Id];
    }
    Check(Valid,TEXT("1000 seeds: exactly three distinct choices including highest need"));Check(Deterministic&&Varies,TEXT("Weighted draws are deterministic per seed and vary across seeds"));
    Check(Counts[1]>0&&Counts[2]>0&&Counts[3]>0&&Counts[4]>0,TEXT("Every remaining function has nonzero draw chance"));
    Check(UAbyssDroneComponent::Draw({1,1,1,1,1},42)[0]==0,TEXT("Equal scores use stable ID tie break"));
    int32 Heavy=0,LowWeight=0;for(int32 Seed=0;Seed<2000;++Seed){auto C=UAbyssDroneComponent::Draw({20,10,1,1,1},Seed);Heavy+=C.Contains(1);LowWeight+=C.Contains(2);}
    Check(Heavy>LowWeight*2,TEXT("Weighted alternatives favor greater need"));
    FAbyssDroneState Loaded;Check(UAbyssDroneComponent::Deserialize(nullptr,Loaded)&&!Loaded.bRecovered&&Loaded.Selected==-1,TEXT("Old saves without drone fields default to unacquired"));
    Check(DroneSupport->Wreck!=nullptr,TEXT("One authored wreck anchor exists on active map"));
    P->SetActorLocation(DroneSupport->WreckPosition+FVector(0,0,70));bMenu=false;bInventory=false;SalvageSite=INDEX_NONE;RepairSite=INDEX_NONE;
    DroneSupport->State=FAbyssDroneState();Repaired[0]=false;Check(!DroneSupport->TryRecover(),TEXT("Power repair is required before drone recovery"));Repaired[0]=true;Check(DroneSupport->TryRecover(),TEXT("E interaction recovers wreck"));
    auto Candidate=DroneSupport->State.Candidates;auto Reasons=DroneSupport->State.Reasons;
    Check(DroneSupport->bChoiceOpen&&!DroneSupport->Drone,TEXT("Choice opens before any drone function exists"));
    const float PausedElapsed=Elapsed,PausedOxygen=Oxygen;Tick(1.f);
    Check(Elapsed==PausedElapsed&&Oxygen==PausedOxygen,TEXT("Choice dialog pauses world clock and oxygen consumption"));
    auto MonstersPaused=[&](bool Expected)
    {
        for(const auto& Pair:CreatureAnimations)
            if(IsValid(Pair.Key))if(auto* Mesh=Pair.Key->FindComponentByClass<USkeletalMeshComponent>())
                if(Mesh->bPauseAnims!=Expected)return false;
        return !CreatureAnimations.IsEmpty();
    };
    Check(MonstersPaused(true),TEXT("Drone selection also pauses monster animation clocks"));
    Check(!DroneSupport->TryRecover(),TEXT("Repeated recovery is ignored"));DroneSupport->CloseChoice();DroneSupport->OpenChoice();
    Check(Candidate==DroneSupport->State.Candidates,TEXT("Close and reopen retain the same candidates"));
    Check(MonstersPaused(true),TEXT("Reopening drone selection pauses animations again"));
    Check(UAbyssDroneComponent::Deserialize(DroneSupport->ToJson(),Loaded)&&Loaded.Candidates==Candidate&&Loaded.Reasons==Reasons,TEXT("Unselected save retains candidates and reasons"));
    auto SaveFixture=[&](){Cargo->Sync(Inventory);bSmokeTest=false;const bool Result=FAbyssSaveService::SaveRun(this);bSmokeTest=true;return Result;};
    Check(FAbyssSaveService::SavePath(this).Contains(TEXT("Automation/Drone/")),TEXT("File tests are isolated from real player saves"));
    Check(SaveFixture(),TEXT("Unselected state writes through actual save service"));
    DroneSupport->Restore(FAbyssDroneState());
    Check(FAbyssSaveService::LoadRun(this)&&DroneSupport->State.Candidates==Candidate&&DroneSupport->State.Selected==-1,TEXT("Actual file load restores the same pending choices"));
    DroneSupport->Restore(Loaded);DroneSupport->OpenChoice();Check(DroneSupport->State.Candidates==Candidate,TEXT("Unselected reload cannot reroll"));
    Check(DroneSupport->Choose(Candidate[0]),TEXT("One offered feature can be selected"));auto* FirstDrone=DroneSupport->Drone.Get();
    Check(FirstDrone!=nullptr&&!DroneSupport->bChoiceOpen,TEXT("Selection creates companion and closes UI"));
    Check(MonstersPaused(false),TEXT("Choosing a feature resumes monster animation clocks"));
    Check(!DroneSupport->Choose(Candidate[1])&&DroneSupport->Drone==FirstDrone,TEXT("Duplicate input cannot create or reselect a drone"));
    Check(SaveFixture()&&FAbyssSaveService::LoadRun(this)&&DroneSupport->State.Selected==Candidate[0]&&DroneSupport->Drone,TEXT("Selected file reload restores the same one-feature companion"));
    DroneSupport->State.Cooldown=19;Check(UAbyssDroneComponent::Deserialize(DroneSupport->ToJson(),Loaded)&&Loaded.Cooldown==19,TEXT("Cooldown survives serialization"));
    DroneSupport->Restore(Loaded);DroneSupport->Restore(Loaded);
    int32 Drones=0;for(TActorIterator<AActor> It(GetWorld());It;++It)if(It->ActorHasTag(TEXT("EscapeSeaDroneRuntime"))&&!It->IsActorBeingDestroyed())++Drones;
    Check(Drones==2,TEXT("Repeated restore leaves one companion plus one wreck visual"));
    auto Bad=DroneSupport->ToJson();Bad->SetNumberField(TEXT("selected"),99);Check(!UAbyssDroneComponent::Deserialize(Bad,Loaded),TEXT("Invalid selected feature is rejected"));
    Bad=DroneSupport->ToJson();Bad->SetNumberField(TEXT("cooldown"),-1);Check(!UAbyssDroneComponent::Deserialize(Bad,Loaded),TEXT("Invalid cooldown is rejected"));
    FString LegacyText;FFileHelper::LoadFileToString(LegacyText,*FAbyssSaveService::SavePath(this));TSharedPtr<FJsonObject> Legacy;
    FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(LegacyText),Legacy);
    if(Legacy){auto S=Legacy->GetObjectField(TEXT("state"));S->RemoveField(TEXT("drone"));auto Used=S->GetArrayField(TEXT("used"));Used.RemoveAt(Used.Num()-1);S->SetArrayField(TEXT("used"),Used);LegacyText.Empty();FJsonSerializer::Serialize(Legacy.ToSharedRef(),TJsonWriterFactory<>::Create(&LegacyText));FFileHelper::SaveStringToFile(LegacyText,*FAbyssSaveService::SavePath(this));}
    Check(Legacy && FAbyssSaveService::LoadRun(this)&&!DroneSupport->State.bRecovered&&!DroneSupport->Drone,TEXT("Actual legacy file with absent drone field loads normally"));
    const int32 FirstRoad=Sites.IndexOfByPredicate([](const FAbyssSite& S){return S.bRoadSupply;});
    const int32 LateCache=FirstRoad==INDEX_NONE?Sites.Num()-1:FirstRoad-1;
    Check(Sites.IsValidIndex(LateCache)&&Sites[LateCache].Kind==FAbyssSite::LootCache&&Sites[LateCache].Visual&&Sites[LateCache].Visual->ActorHasTag(TEXT("AbyssLateCache")),TEXT("Lobby cache retains its index before appended road supplies"));
    FAbyssDroneState Pending;Pending.bRecovered=true;Pending.Candidates=Candidate;Pending.Reasons=Reasons;
    DroneSupport->Restore(Pending);DroneSupport->OpenChoice();
    auto* PC=Cast<AAbyssController>(UGameplayStatics::GetPlayerController(this,0));
    if(PC && PC->PlayerInput)
    {
        PC->PlayerInput->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::E,IE_Pressed,1.f));PC->PlayerTick(.016f);
        PC->PlayerInput->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::E,IE_Released,0.f));
        Check(DroneSupport->bChoiceOpen&&DroneSupport->State.Selected==-1,TEXT("Native fallback choice consumes the interaction key"));
        PC->PlayerInput->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::One,IE_Pressed,1.f));PC->PlayerTick(.016f);
        PC->PlayerInput->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::One,IE_Released,0.f));
        Check(DroneSupport->State.Selected==Candidate[0]&&!DroneSupport->bChoiceOpen,TEXT("Native fallback number key selects the offered feature when browser is unavailable"));
    }
    else Check(false,TEXT("Controller input exists for fallback test"));
    const FVector Base(-30000,-30000,5000);P->SetActorLocation(Base+FVector(0,0,70));
    TArray<FAbyssSite> SavedSites=Sites;Sites.Empty();
    auto MakeState=[](int32 Selected){FAbyssDroneState S;S.bRecovered=true;S.Candidates={Selected,(Selected+1)%5,(Selected+2)%5};S.Reasons={TEXT("fixture"),TEXT("fixture"),TEXT("fixture")};S.Selected=Selected;return S;};
    FAbyssSite Air;Air.Kind=3;Air.ResourceDrop=EAbyssResourceDrop::Oxygen;Air.Position=Base+FVector(400,0,70);Sites.Add(Air);
    FAbyssSite Battery=Air;Battery.ResourceDrop=EAbyssResourceDrop::Battery;Battery.Position=Base+FVector(600,0,70);Sites.Add(Battery);
    Oxygen=10;BatteryRemaining=FlashlightDuration;DroneSupport->Restore(MakeState(0));DroneSupport->Advance(1.3f);
    Check(DroneSupport->TargetSite==0,TEXT("Supply scan finds the scarce oxygen type"));Sites[0].bUsed=true;DroneSupport->Advance(1.3f);Check(DroneSupport->TargetSite==INDEX_NONE,TEXT("Used supplies are excluded"));
    Oxygen=OxygenCapacity;BatteryRemaining=1;DroneSupport->Advance(1.3f);Check(DroneSupport->TargetSite==1,TEXT("Scarcity switch selects battery"));
    Sites[1].Position=Base+FVector(4500,0,70);DroneSupport->Advance(1.3f);Check(DroneSupport->TargetSite==INDEX_NONE,TEXT("Supply scan is range limited"));
    Sites.Empty();FAbyssSite Cache;Cache.Kind=FAbyssSite::LootCache;Cache.CacheReward=1;Cache.Position=Base+FVector(400,0,70);Sites.Add(Cache);Cache.CacheReward=0;Cache.Position=Base+FVector(700,0,70);Sites.Add(Cache);
    Repaired[0]=Repaired[1]=Repaired[2]=false;Inventory[0]=0;DroneSupport->Restore(MakeState(1));DroneSupport->Advance(1.3f);Check(DroneSupport->TargetSite==1,TEXT("Parts scan uses actual cache reward for next repair stage"));
    Inventory[0]=2;DroneSupport->Advance(1.3f);Check(DroneSupport->TargetSite==INDEX_NONE,TEXT("No parts target when enough are held"));
    Inventory[0]=0;Sites[1].bUsed=true;DroneSupport->Advance(1.3f);Check(DroneSupport->TargetSite==INDEX_NONE,TEXT("Opened cache cannot remain a parts target"));
    Sites.Empty();DroneSupport->Advance(1.3f);Check(DroneSupport->TargetSite==INDEX_NONE,TEXT("Absent target waits safely"));
    TArray<AActor*> Fixtures;
    auto Wall=[&](FVector At,FVector Extent){auto* A=GetWorld()->SpawnActor<AActor>();auto* C=NewObject<UBoxComponent>(A);A->SetRootComponent(C);C->SetBoxExtent(Extent);C->SetCollisionProfileName(TEXT("BlockAll"));C->RegisterComponent();A->SetActorLocation(At);Fixtures.Add(A);return A;};
    auto* Barrier=Wall(Base+FVector(250,0,200),FVector(20,2500,250));
    DroneSupport->Restore(MakeState(3));Check(!DroneSupport->DeployAt(Base+FVector(600,0,90)),TEXT("Decoy destination behind blocking wall is rejected"));
    Check(DroneSupport->DeployAt(Base+FVector(0,500,90)),TEXT("Clear local decoy destination accepted"));Check(!DroneSupport->DeployAt(Base+FVector(0,600,90)),TEXT("Cooldown prevents immediate repeat"));
    Check(!DroneSupport->bAiming,TEXT("Valid point selection returns mouse to gameplay"));
    DroneSupport->NoisePoint=Base+FVector(500,500,90);DroneSupport->NoiseRemaining=6;DroneSupport->bGoingToNoise=false;
    auto* Enemy=GetWorld()->SpawnActor<AActor>();auto* Light=NewObject<UPointLightComponent>(Enemy);Enemy->SetRootComponent(Light);Light->RegisterComponent();Enemy->SetActorLocation(Base+FVector(500,0,70));Fixtures.Add(Enemy);
    ExplorationHomes.Add(Enemy,Enemy->GetActorLocation());auto SavedPatrol=Patrol;Patrol={Base};float M=0;FVector Known;int32 Route=0;bHidden=false;bLight=true;
    TickHunter(Enemy,Light,M,Known,Route,0,false);Check(Known.Equals(DroneSupport->NoisePoint,1),TEXT("Occluded player: hunter investigates audible drone point"));
    Barrier->SetActorEnableCollision(false);Enemy->SetActorLocation(Base+FVector(500,0,70));TickHunter(Enemy,Light,M,Known,Route,0,false);
    Check(Known.Equals(P->GetActorLocation(),1),TEXT("Direct player sight takes precedence over drone sound"));
    Barrier->SetActorEnableCollision(true);Enemy->SetActorLocation(Base+FVector(500,0,70));DroneSupport->NoisePoint=Base+FVector(2500,0,90);M=0;
    TickHunter(Enemy,Light,M,Known,Route,0,false);Check(M==0,TEXT("Noise outside habitat and hearing range is ignored"));
    DroneSupport->Restore(MakeState(2));DroneSupport->Enemies={Enemy};Enemy->SetActorLocation(Base+FVector(500,0,70));DroneSupport->Advance(1.3f);Check(DroneSupport->WarningCooldown==0,TEXT("Danger warning cannot see through a wall"));
    Barrier->SetActorEnableCollision(false);DroneSupport->Advance(1.3f);Check(DroneSupport->WarningCooldown>0,TEXT("Visible nearby enemy triggers warning"));const int32 Serial=NoticeSerial;DroneSupport->Advance(1.3f);Check(NoticeSerial==Serial,TEXT("Warning reannouncement is throttled"));
    DroneSupport->Restore(MakeState(4));bLight=false;DroneSupport->Advance(.1f);Check(DroneSupport->PlayerLightExposed(),TEXT("Auxiliary light increases exposure with flashlight off"));bHidden=true;DroneSupport->Advance(.1f);Check(!DroneSupport->PlayerLightExposed(),TEXT("Hiding switches off auxiliary light"));bHidden=false;
    Barrier->SetActorEnableCollision(true);DroneSupport->Drone->SetActorLocation(Base+FVector(100,0,110));P->SetActorLocation(Base+FVector(600,0,70));
    for(int32 I=0;I<120;++I)DroneSupport->Advance(1.f/60);
    Check(DroneSupport->Drone->GetActorLocation().X<Base.X+202,TEXT("Companion sphere sweep prevents wall penetration"));
    bEnded=true;DroneSupport->Suspend();Check(DroneSupport->Drone->IsHidden()&&!DroneSupport->bAiming&&DroneSupport->NoiseRemaining==0,TEXT("Ending clears companion motion, light and noise"));
    bEnded=false;P->SetActorRotation(FRotator::ZeroRotator);P->SetActorLocation(Base+FVector(600,-100,70));
    for(AActor* A:Fixtures)A->Destroy();Fixtures.Empty();
    Wall(Base+FVector(250,-250,200),FVector(20,150,250));Wall(Base+FVector(250,250,200),FVector(20,150,250));
    DroneSupport->Restore(MakeState(0));DroneSupport->Drone->SetActorLocation(Base+FVector(0,0,115));
    for(int32 I=0;I<300;++I)DroneSupport->Advance(1.f/60);
    Check(DroneSupport->Drone->GetActorLocation().X>Base.X+350,TEXT("Companion can pass through a clear two-meter doorway"));
    for(AActor* A:Fixtures)A->Destroy();Fixtures.Empty();
    Wall(Base+FVector(0,0,-25),FVector(1500,1500,25));DroneSupport->Drone->SetActorLocation(Base+FVector(0,0,115));P->SetActorLocation(Base+FVector(100,-100,-100));
    for(int32 I=0;I<120;++I)DroneSupport->Advance(1.f/60);
    Check(DroneSupport->Drone->GetActorLocation().Z>=Base.Z+47,TEXT("Companion cannot descend through a solid floor"));
    for(AActor* A:Fixtures)A->Destroy();ExplorationHomes.Remove(Enemy);Sites=SavedSites;Patrol=SavedPatrol;
    SmokeStage=-99;UE_LOG(LogTemp,Display,TEXT("DRONE_TEST %s (%d checks)"),Passed ? TEXT("ALL PASSED") : TEXT("FAILED"),Checks);FPlatformMisc::RequestExitWithStatus(false,Passed ? 0 : 1);
}
// [AI] 끝
