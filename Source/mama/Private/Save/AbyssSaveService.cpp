#include "Save/AbyssSaveService.h"
#include "Game/AbyssExperienceComponent.h"
// [AI: ChatGPT] 시작 - 탐사 보조 드론 기능 구현
#include "Drone/AbyssDroneComponent.h"
// [AI] 끝
// [AI: ChatGPT] 시작 - 탐사 보조 드론 기능 구현
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
// [AI] 끝
#include "Status/AbyssConditionsComponent.h"
#include "World/AbyssExplorationComponent.h"
#include "Game/AbyssGameLookup.h"
#include "Inventory/AbyssInventoryComponent.h"
#include "Characters/AbyssDiver.h"
#include "GameFramework/Pawn.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
namespace {
FString EncodeRun(const TSharedRef<FJsonObject>& O){FString S;FJsonSerializer::Serialize(O,TJsonWriterFactory<>::Create(&S));return S;}
TSharedPtr<FJsonObject> DecodeRun(const FString& S){TSharedPtr<FJsonObject> O;FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(S),O);return O;}
FString HistoryFolder(const UObject* Context)
{
    const FString Path=FAbyssSaveService::SavePath(Context);
    return FPaths::GetPath(Path)/TEXT("History")/FPaths::GetBaseFilename(Path);
}
FString SnapshotPath(const UObject* Context,const FString& Id)
{
    FGuid Guid;
    return FGuid::ParseExact(Id,EGuidFormats::Digits,Guid)?HistoryFolder(Context)/(Id+TEXT(".json")):FString();
}
TArray<FString> HistoryFiles(const UObject* Context)
{
    TArray<FString> Files;const FString Folder=HistoryFolder(Context);
    IFileManager::Get().FindFiles(Files,*(Folder/TEXT("*.json")),true,false);
    Files.RemoveAll([](const FString& Name){FGuid Id;return !FGuid::ParseExact(FPaths::GetBaseFilename(Name),EGuidFormats::Digits,Id);});
    // UE file timestamps can tie within one second; use the save's millisecond timestamp.
    TMap<FString,FString> Stamps;
    for(const FString& File:Files)
    {
        FString Text,Stamp;TSharedPtr<FJsonObject> O;
        if(FFileHelper::LoadFileToString(Text,*(Folder/File)))O=DecodeRun(Text);
        if(O)O->TryGetStringField(TEXT("savedAt"),Stamp);
        Stamps.Add(File,Stamp);
    }
    Files.Sort([&](const FString& A,const FString& B){return Stamps[A]==Stamps[B]?A>B:Stamps[A]>Stamps[B];});
    return Files;
}
void RememberRun(const UObject* Context,const FString& Data)
{
    const FString Folder=HistoryFolder(Context),Path=Folder/(FGuid::NewGuid().ToString(EGuidFormats::Digits)+TEXT(".json"));
    IFileManager::Get().MakeDirectory(*Folder,true);
    if(!FFileHelper::SaveStringToFile(Data,*(Path+TEXT(".tmp")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)||!IFileManager::Get().Move(*Path,*(Path+TEXT(".tmp")),false,false,false,true))
    {UE_LOG(LogTemp,Warning,TEXT("Save history write failed; latest save remains available"));return;}
    const auto Files=HistoryFiles(Context);
    for(int32 I=10;I<Files.Num();++I)IFileManager::Get().Delete(*(Folder/Files[I]));
}
}
// [AI: ChatGPT] 시작 - 탐사 보조 드론 기능 구현
FString FAbyssSaveService::SavePath(const UObject* Context,bool bCheckpoint)
{
    // The explicit drone test process can only read/write its own fixture file.
// [AI: ChatGPT] 시작 - 시작 로딩·잠수함 중간 저장 구현
    if(FParse::Param(FCommandLine::Get(),TEXT("AbyssDroneCheck")))return FPaths::ProjectSavedDir()/(bCheckpoint ? TEXT("Automation/Drone/Checkpoint.json") : TEXT("Automation/Drone/Run.json"));
    if(FParse::Param(FCommandLine::Get(),TEXT("AbyssCheckpointCheck")))return FPaths::ProjectSavedDir()/(bCheckpoint ? TEXT("Automation/Checkpoint/Checkpoint.json") : TEXT("Automation/Checkpoint/Run.json"));
    if(FParse::Param(FCommandLine::Get(),TEXT("AbyssExperienceCheck")))return FPaths::ProjectSavedDir()/(bCheckpoint ? TEXT("Automation/Experience/Checkpoint.json") : TEXT("Automation/Experience/Run.json"));
// [AI: ChatGPT] 시작 - 종합 검수 저장 격리
    if(FParse::Param(FCommandLine::Get(),TEXT("AbyssReviewCheck")))return FPaths::ProjectSavedDir()/(bCheckpoint ? TEXT("Automation/Review/Checkpoint.json") : TEXT("Automation/Review/Run.json"));
// [AI] 끝
    FString Path=FPaths::ProjectSavedDir()/(Abyss::Game(Context) && Abyss::Game(Context)->bImportedCity ? (Abyss::Game(Context)->CityScale<1 ? TEXT("SaveGames/AbyssCompactRun.json") : TEXT("SaveGames/AbyssCityRun.json")) : TEXT("SaveGames/AbyssRun.json"));
    if(bCheckpoint)Path.ReplaceInline(TEXT("Run.json"),TEXT("Checkpoint.json"));
    return Path;
// [AI] 끝
}
// [AI] 끝

bool FAbyssSaveService::HasSave(const UObject* Context,bool bCheckpoint)
{
    FString S;if(!FFileHelper::LoadFileToString(S,*SavePath(Context,bCheckpoint)))return false;
    const auto O=DecodeRun(S);double Version;
    return O && O->TryGetNumberField(TEXT("version"),Version) && Version==1 && O->HasTypedField<EJson::Object>(TEXT("state"));
}

// [AI: ChatGPT] 시작 - 플레이 편의·튜토리얼·일시정지 UI 구현
bool FAbyssSaveService::SaveRun(const UObject* Context,bool bCheckpoint,bool bAllowPause)
{
    auto G=Abyss::Game(Context);if(!G || (G->bMenu && !(bAllowPause&&G->bPauseMenu&&!bCheckpoint)) || G->bEnded || G->bSmokeTest || G->EscapePhase>0)return false;
// [AI: ChatGPT] 시작 - 시작 로딩·잠수함 중간 저장 구현
    G->Cargo->Sync(G->Inventory);
// [AI] 끝
    auto O=MakeShared<FJsonObject>();auto S=MakeShared<FJsonObject>();O->SetNumberField(TEXT("version"),1);
    O->SetStringField(TEXT("savedAt"),FDateTime::UtcNow().ToIso8601());
    O->SetStringField(TEXT("saveKind"),bCheckpoint?TEXT("checkpoint"):TEXT("auto"));
    S->SetNumberField(TEXT("oxygen"),G->Oxygen);S->SetNumberField(TEXT("health"),G->Health);S->SetNumberField(TEXT("battery"),G->BatteryRemaining);S->SetNumberField(TEXT("elapsed"),G->Elapsed);S->SetBoolField(TEXT("light"),G->bLight);
    TArray<TSharedPtr<FJsonValue>> Counts,Repaired,Used;
    for(int32 I=0;I<4;++I)Counts.Add(MakeShared<FJsonValueNumber>(G->Inventory[I]));
    for(int32 I=0;I<3;++I)Repaired.Add(MakeShared<FJsonValueBoolean>(G->Repaired[I]));
    for(const auto& Site:G->Sites)Used.Add(MakeShared<FJsonValueBoolean>(Site.bUsed));
    S->SetNumberField(TEXT("oxygenCapacity"),G->OxygenCapacity);
    S->SetNumberField(TEXT("finsRemaining"),G->FinsRemaining);
    S->SetNumberField(TEXT("cacheLayoutSeed"),G->CacheLayoutSeed);
    S->SetNumberField(TEXT("resourceLayoutVersion"),G->ResourceLayoutVersion);
    S->SetNumberField(TEXT("roadSupplySeed"),G->RoadSupplySeed);
    S->SetNumberField(TEXT("roadSupplyRemaining"),G->RoadSupplyRemaining);
    S->SetObjectField(TEXT("conditions"),G->Conditions->ToJson());
    S->SetObjectField(TEXT("experience"),G->Experience->ToJson());
    S->SetStringField(TEXT("area"),G->Experience->Area());
    S->SetArrayField(TEXT("counts"),Counts);S->SetArrayField(TEXT("repaired"),Repaired);S->SetArrayField(TEXT("used"),Used);
    if(auto P=UGameplayStatics::GetPlayerPawn(Context,0)){const auto Pos=P->GetActorLocation();S->SetNumberField(TEXT("x"),Pos.X);S->SetNumberField(TEXT("y"),Pos.Y);S->SetNumberField(TEXT("z"),Pos.Z);}
// [AI: ChatGPT] 시작 - 탐사 보조 드론 기능 구현
    S->SetObjectField(TEXT("drone"),G->DroneSupport->ToJson());
    if(G->Exploration->GridSize>0)S->SetObjectField(TEXT("exploration"),G->Exploration->ToJson());
    O->SetObjectField(TEXT("state"),S);O->SetStringField(TEXT("cargo"),G->Cargo->ToJson());
// [AI] 끝
// [AI: ChatGPT] 시작 - 시작 로딩·잠수함 중간 저장 구현
    const FString Path=SavePath(Context,bCheckpoint),Data=EncodeRun(O);
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path),true);
    const FString Temp=Path+TEXT(".tmp"),Backup=Path+TEXT(".bak");
    if(!FFileHelper::SaveStringToFile(Data,*Temp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))return false;
    const bool HadPrevious=IFileManager::Get().FileExists(*Path);
    if(HadPrevious && IFileManager::Get().Copy(*Backup,*Path,true,true)!=COPY_OK)return false;
    if(IFileManager::Get().Move(*Path,*Temp,true,false,false,true)){RememberRun(Context,Data);return true;}
    if(HadPrevious)IFileManager::Get().Copy(*Path,*Backup,true,true);
    return false;
// [AI] 끝
}
// [AI] 끝

// [AI: ChatGPT] 시작 - 플레이 편의·튜토리얼·일시정지 UI 구현
bool FAbyssSaveService::LoadRun(const UObject* Context,bool bCheckpoint,const FString& Snapshot)
{
    const FString Path=Snapshot.IsEmpty()?SavePath(Context,bCheckpoint):SnapshotPath(Context,Snapshot);
    auto G=Abyss::Game(Context);FString Json;if(!G || Path.IsEmpty() || !FFileHelper::LoadFileToString(Json,*Path))return false;
// [AI: ChatGPT] 시작 - 시작 로딩·잠수함 중간 저장 구현
    const auto O=DecodeRun(Json);double Version;
    if(!O || !O->TryGetNumberField(TEXT("version"),Version) || Version!=1 || !O->HasTypedField<EJson::Object>(TEXT("state")))return false;
// [AI] 끝
    const auto S=O->GetObjectField(TEXT("state"));
    double Oxygen,Health,Battery,Elapsed,X,Y;bool Light;FString CargoJson;
    if(!S->TryGetNumberField(TEXT("oxygen"),Oxygen)||!S->TryGetNumberField(TEXT("health"),Health)||!S->TryGetNumberField(TEXT("battery"),Battery)||!S->TryGetNumberField(TEXT("elapsed"),Elapsed)||!S->TryGetNumberField(TEXT("x"),X)||!S->TryGetNumberField(TEXT("y"),Y)||!S->TryGetBoolField(TEXT("light"),Light)||!O->TryGetStringField(TEXT("cargo"),CargoJson))return false;
    double SavedCapacity=100.f;
    S->TryGetNumberField(TEXT("oxygenCapacity"),SavedCapacity);
    if (!FMath::IsFinite(SavedCapacity) || SavedCapacity <= 0 || Oxygen > SavedCapacity) return false;
    Oxygen *= G->OxygenCapacity/SavedCapacity;
    if(!FMath::IsFinite(Oxygen)||!FMath::IsFinite(Health)||!FMath::IsFinite(Battery)||!FMath::IsFinite(Elapsed)||!FMath::IsFinite(X)||!FMath::IsFinite(Y)||Oxygen<0||Oxygen>G->OxygenCapacity||Health<=0||Health>100||Battery<0||Battery>G->FlashlightDuration||Elapsed<0||Elapsed>1e8||FMath::Abs(X)>G->MapHalfExtent||FMath::Abs(Y)>G->MapHalfExtent)return false;
    const TArray<TSharedPtr<FJsonValue>> *Counts,*Repaired,*Used;
    if(!S->TryGetArrayField(TEXT("counts"),Counts)||Counts->Num()!=4||!S->TryGetArrayField(TEXT("repaired"),Repaired)||Repaired->Num()!=3||!S->TryGetArrayField(TEXT("used"),Used)||Used->Num()>G->Sites.Num())return false;
    for(int32 I=Used->Num();I<G->Sites.Num();++I)if (G->Sites[I].Kind<FAbyssSite::LootCache&&G->Sites[I].Kind!=4&&!G->Sites[I].bRoadSupply)return false; // 뒤에 추가된 해초 은신처는 사용 상태가 없다
    double RoadSeed=G->RoadSupplySeed,RoadRemaining=60;
    if(S->HasField(TEXT("roadSupplySeed"))||S->HasField(TEXT("roadSupplyRemaining")))
        if(!S->TryGetNumberField(TEXT("roadSupplySeed"),RoadSeed)||!S->TryGetNumberField(TEXT("roadSupplyRemaining"),RoadRemaining)||
            !FMath::IsFinite(RoadSeed)||RoadSeed<0||RoadSeed>MAX_int32||RoadSeed!=FMath::FloorToDouble(RoadSeed)||
            !FMath::IsFinite(RoadRemaining)||RoadRemaining<0||RoadRemaining>60)return false;
    int32 Values[4];for(int32 I=0;I<4;++I){double V;if(!(*Counts)[I]->TryGetNumber(V)||V<0||V>49||V!=FMath::FloorToDouble(V))return false;Values[I]=int32(V);}
    for(const auto& V:*Repaired)if(V->Type!=EJson::Boolean)return false;
    for(const auto& V:*Used)if(V->Type!=EJson::Boolean)return false;
    double Fins=0;
    S->TryGetNumberField(TEXT("finsRemaining"),Fins);
    if(!FMath::IsFinite(Fins) || Fins<0 || Fins>60)return false;
    FAbyssConditionState Conditions;
    TSharedPtr<FJsonObject> ConditionJson;
    if (S->HasField(TEXT("conditions")))
    {
        if (!S->HasTypedField<EJson::Object>(TEXT("conditions"))) return false;
        ConditionJson = S->GetObjectField(TEXT("conditions"));
    }
    if (!UAbyssConditionsComponent::Deserialize(ConditionJson, Conditions)) return false;
    int32 LayoutVersion=1;
    if (S->HasField(TEXT("resourceLayoutVersion")) &&
        (!S->TryGetNumberField(TEXT("resourceLayoutVersion"),LayoutVersion) || (LayoutVersion!=1 && LayoutVersion!=2))) return false;
// [AI: ChatGPT] 시작 - 탐사 보조 드론 기능 구현
    FAbyssDroneState DroneState;
    TSharedPtr<FJsonObject> DroneJson;
    if(S->HasField(TEXT("drone"))){if(!S->HasTypedField<EJson::Object>(TEXT("drone")))return false;DroneJson=S->GetObjectField(TEXT("drone"));}
    if(!UAbyssDroneComponent::Deserialize(DroneJson,DroneState))return false;
    FAbyssExperienceProgress Progress;TSharedPtr<FJsonObject> ExperienceJson;
    if(S->HasField(TEXT("experience"))){if(!S->HasTypedField<EJson::Object>(TEXT("experience")))return false;ExperienceJson=S->GetObjectField(TEXT("experience"));}
    if(!UAbyssExperienceComponent::Deserialize(ExperienceJson,Progress))return false;
    double Z=70;S->TryGetNumberField(TEXT("z"),Z);if(!FMath::IsFinite(Z)||Z< -1000||Z>10000)Z=70;
    // ST-059: 저장된 배경 건물 배치·탐사 안개를 먼저 되살려야 복귀 지점 검사가 그 배치 기준이 된다(옛 저장은 필드 없음 → 현재 배치 유지).
    if(S->HasTypedField<EJson::Object>(TEXT("exploration")))G->Exploration->Restore(S->GetObjectField(TEXT("exploration")));
    FVector RestoreAt;if(!G->Experience->SafeRestorePoint(FVector(X,Y,Z),RestoreAt))return false;
    if(!G->Cargo->Restore(CargoJson,Values))return false;
// [AI] 끝
    G->ResetEscapeEncounter();
    G->KrakenInvestigateRemaining=0;G->bKrakenInvestigatingNoise=false;
    G->ResourceLayoutVersion=LayoutVersion;
    for(int32 I=0;I<4;++I)G->Inventory[I]=Values[I];for(int32 I=0;I<3;++I)G->Repaired[I]=(*Repaired)[I]->AsBool();
    int32 Seed;
    if(S->TryGetNumberField(TEXT("cacheLayoutSeed"),Seed)) G->SetCacheLayout(Seed);
    G->RefreshRoadSupplies(int32(RoadSeed));G->RoadSupplyRemaining=float(RoadRemaining);
    for(int32 I=0;I<G->Sites.Num();++I){auto& Site=G->Sites[I];Site.bUsed=Used->IsValidIndex(I)&&(*Used)[I]->AsBool();if(Site.Kind==FAbyssSite::LootCache && Site.OpenedVisual){if(Site.Visual)Site.Visual->SetActorHiddenInGame(Site.bUsed);Site.OpenedVisual->SetActorHiddenInGame(!Site.bUsed);}if(Site.Kind<4){if(Site.Visual)Site.Visual->SetActorHiddenInGame(Site.bUsed);if(Site.LabelVisual)Site.LabelVisual->SetActorHiddenInGame(Site.bUsed);}}
    G->FinsRemaining=Fins;
    G->Conditions->Restore(Conditions, Elapsed);
    G->bHasWelder=false;
    for (auto& Site:G->Sites)
    {
        if (Site.Kind!=FAbyssSite::Fins && Site.Kind!=FAbyssSite::Welder) continue;
        if (Site.Visual) Site.Visual->SetActorHiddenInGame(Site.bUsed);
        if (Site.LabelVisual) Site.LabelVisual->SetActorHiddenInGame(Site.bUsed);
        if (Site.Kind==FAbyssSite::Welder) G->bHasWelder=Site.bUsed;
    }
    G->Oxygen=Oxygen;G->Health=Health;G->BatteryRemaining=Battery;G->Elapsed=Elapsed;G->bLight=Light;G->bMenu=false;G->bEnded=false;G->bWon=false;G->bInventory=false;G->SalvageSite=INDEX_NONE;G->RepairSite=INDEX_NONE;G->RepairProgress=0;
    G->bHasStarted=true;G->bPauseMenu=false;G->NoticeTime=0;G->NoticePriority=0;
    // Elapsed rewinds on load; reservations and unsaved actions belong to the abandoned timeline.
    for(auto& Pair:G->CreatureAnimations)Pair.Value.AttackEnds=0;
    G->CavePatrols.Empty();G->StreetLightInterests.Empty();
    G->bHidden=false;G->bChasing=false;G->Alert=0;G->Memory=0;
    for(auto& Enemy:G->ExtraHunters)Enemy.Memory=0;
    G->FlashStuns.Empty();
    G->MissingPartsUntil=0;G->MissingPart=INDEX_NONE;
// [AI: ChatGPT] 시작 - 실제 피격과 무적 시간 표시 분리
    G->DamageCooldown=0;G->HurtFeedbackRemaining=0;
// [AI] 끝
    if(auto P=UGameplayStatics::GetPlayerPawn(Context,0))
    {
        P->SetActorLocation(RestoreAt);
        if(auto* Diver=Cast<AAbyssDiver>(P)){Diver->ActionRemaining=0;Diver->bSprinting=false;}
    }
    G->Experience->Restore(Progress);
// [AI: ChatGPT] 시작 - 탐사 보조 드론 기능 구현
    G->DroneSupport->Restore(DroneState);
    G->UpdateSubmarineModel();
// [AI] 끝
    G->RestoreCacheAmbushes();
    G->Notify(TEXT("Saved dive restored."));return true;
}
// [AI] 끝

// [AI: ChatGPT] 시작 - 플레이 편의·튜토리얼·일시정지 UI 구현
TSharedRef<FJsonObject> FAbyssSaveService::ReadSummary(const UObject* Context,bool bCheckpoint,const FString& Snapshot)
{
    auto Result=MakeShared<FJsonObject>();Result->SetBoolField(TEXT("available"),false);
    FString Text;const FString Path=Snapshot.IsEmpty()?SavePath(Context,bCheckpoint):SnapshotPath(Context,Snapshot);
    if(Path.IsEmpty())return Result;
    if(!FFileHelper::LoadFileToString(Text,*Path))return Result;
    const auto O=DecodeRun(Text);double Version;
    if(!O||!O->TryGetNumberField(TEXT("version"),Version)||Version!=1||!O->HasTypedField<EJson::Object>(TEXT("state")))return Result;
    const auto S=O->GetObjectField(TEXT("state"));double Elapsed=0;S->TryGetNumberField(TEXT("elapsed"),Elapsed);
    if(!FMath::IsFinite(Elapsed)||Elapsed<0)return Result;
    Result->SetBoolField(TEXT("available"),true);Result->SetNumberField(TEXT("elapsed"),Elapsed);
    FString SavedAt;if(!O->TryGetStringField(TEXT("savedAt"),SavedAt))SavedAt=IFileManager::Get().GetTimeStamp(*Path).ToIso8601();
    Result->SetStringField(TEXT("savedAt"),SavedAt);
    FString Kind;if(!O->TryGetStringField(TEXT("saveKind"),Kind))Kind=bCheckpoint?TEXT("checkpoint"):TEXT("auto");
    Result->SetStringField(TEXT("kind"),Kind);
    FString Area;S->TryGetStringField(TEXT("area"),Area);Result->SetStringField(TEXT("area"),Area);
    int32 Repaired=0;const TArray<TSharedPtr<FJsonValue>>* Flags;
    if(S->TryGetArrayField(TEXT("repaired"),Flags))for(const auto& F:*Flags){bool B;if(F->TryGetBool(B)&&B)++Repaired;}
    Result->SetNumberField(TEXT("repaired"),FMath::Clamp(Repaired,0,3));
    TArray<TSharedPtr<FJsonValue>> Parts;const TArray<TSharedPtr<FJsonValue>>* Counts;
    if(S->TryGetArrayField(TEXT("counts"),Counts))for(int32 I=0;I<FMath::Min(3,Counts->Num());++I){double N=0;(*Counts)[I]->TryGetNumber(N);Parts.Add(MakeShared<FJsonValueNumber>(FMath::IsFinite(N)?FMath::Clamp(N,0.0,49.0):0));}
    Result->SetArrayField(TEXT("parts"),Parts);return Result;
}
// [AI] 끝

TArray<TSharedPtr<FJsonValue>> FAbyssSaveService::ReadHistory(const UObject* Context)
{
    TArray<TSharedPtr<FJsonValue>> Result;
    for(const FString& File:HistoryFiles(Context))
    {
        const FString Id=FPaths::GetBaseFilename(File);auto Summary=ReadSummary(Context,false,Id);
        if(!Summary->GetBoolField(TEXT("available")))continue;
        Summary->SetStringField(TEXT("id"),Id);Result.Add(MakeShared<FJsonValueObject>(Summary));
        if(Result.Num()==10)break;
    }
    return Result;
}

