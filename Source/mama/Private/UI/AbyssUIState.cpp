// 역할 — 게임 상태를 브라우저 UI에 보낼 데이터로 변환한다.
#include "UI/AbyssUIComponent.h"
// AI 시작
#include "World/AbyssExplorationComponent.h"
// AI 끝
#include "Game/AbyssExperienceComponent.h"
#include "Status/AbyssConditionsComponent.h"
#include "Game/AbyssGameMode.h"
#include "GameFramework/Pawn.h"
#include "Inventory/AbyssInventoryComponent.h"
#include "SWebBrowser.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HAL/FileManager.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "UnrealClient.h"

namespace
{
// AI 시작
FString EncodeUIState(const TSharedRef<FJsonObject>& O){FString S;FJsonSerializer::Serialize(O,TJsonWriterFactory<TCHAR,TCondensedJsonPrintPolicy<TCHAR>>::Create(&S));return S;}
// AI 끝
}
// AI 시작
void UAbyssUIComponent::SendState()
{
    auto G=Game();if(!G || !G->bWorldReady || !Browser.IsValid() || !bReady)return;
    if(G->Cargo)G->Cargo->Sync(G->Inventory);
    auto O=MakeShared<FJsonObject>();
    O->SetBoolField(TEXT("adminOpen"),G->bAdminOpen);O->SetNumberField(TEXT("adminTimeScale"),G->AdminTimeScale);
    O->SetBoolField(TEXT("safeBay"),G->IsInRepairBay());
    const auto& Condition = G->Conditions->GetState();
    O->SetNumberField(TEXT("gameDay"), G->Conditions->GameDay(G->Elapsed));
    O->SetNumberField(TEXT("gameMinute"), G->Conditions->GameMinute(G->Elapsed));
    O->SetNumberField(TEXT("condition"), static_cast<uint8>(Condition.Active != EAbyssCondition::None ? Condition.Active : Condition.Pending));
    O->SetNumberField(TEXT("conditionRemaining"), Condition.Remaining);
    O->SetBoolField(TEXT("conditionWarning"), Condition.Pending != EAbyssCondition::None);
    O->SetNumberField(TEXT("conditionDuration"), Condition.Pending != EAbyssCondition::None ? G->Conditions->WarningDuration : G->Conditions->Duration);
    O->SetNumberField(TEXT("fins"), G->FinsRemaining);  // 오리발 이동속도 버프 남은 시간(버프 아이콘)
    O->SetNumberField(TEXT("oxygen"),100.f*G->Oxygen/G->OxygenCapacity);O->SetNumberField(TEXT("health"),G->Health);
    O->SetNumberField(TEXT("hurt"),FMath::Clamp(G->HurtFeedbackRemaining/1.5f,0.f,1.f));
    O->SetNumberField(TEXT("battery"),G->BatteryRemaining);O->SetNumberField(TEXT("tanks"),G->Inventory[3]);
    O->SetNumberField(TEXT("elapsed"),G->Elapsed);O->SetNumberField(TEXT("repair"),G->RepairProgress);
    O->SetNumberField(TEXT("phase"),G->SalvageTime/G->SalvageDuration);O->SetNumberField(TEXT("salvageTarget"),G->SalvageTarget);O->SetNumberField(TEXT("salvageWindow"),G->SalvageWindow);
    O->SetNumberField(TEXT("salvageSpeed"),G->SalvageSpeed);
// AI 끝


    O->SetBoolField(TEXT("inventory"),G->IsInventoryOpen());O->SetBoolField(TEXT("mapOpen"),G->Exploration&&G->Exploration->bMapOpen);O->SetBoolField(TEXT("menu"),G->IsMenuOpen());O->SetBoolField(TEXT("hasSave"),HasSave());
    if(G->Exploration&&G->Exploration->bMapOpen)
    {
        const auto& Map=*G->Exploration;
        const APawn* Player=UGameplayStatics::GetPlayerPawn(this,0);
        const FVector At=Player?Player->GetActorLocation():FVector::ZeroVector;
        O->SetNumberField(TEXT("mapRadius"),FMath::RoundToInt(Map.RevealRadius()/100.f));
        O->SetNumberField(TEXT("mapExplored"),FMath::RoundToInt(Map.ExploredRatio()*1000.f)/10.f);
        O->SetNumberField(TEXT("mapBattery"),FMath::RoundToInt(100.f*G->BatteryRemaining/FMath::Max(1.f,G->FlashlightDuration)));
        TArray<TSharedPtr<FJsonValue>> Buildings;
        for(int32 Id:Map.KnownBuildings())
        {
            const auto& B=Map.Buildings[Id];
            const auto Item=MakeShared<FJsonObject>();
            Item->SetNumberField(TEXT("id"),Id);
            Item->SetStringField(TEXT("name"),B.Name);
            Item->SetNumberField(TEXT("distance"),FMath::RoundToInt(FVector::Dist2D(At,B.Location)/100.f));
            Buildings.Add(MakeShared<FJsonValueObject>(Item));
        }
        O->SetArrayField(TEXT("mapBuildings"),Buildings);
        if(const auto Target=Map.WaypointLocation())
        {
            const auto Item=MakeShared<FJsonObject>();
            Item->SetNumberField(TEXT("id"),Map.Waypoint);
            Item->SetStringField(TEXT("name"),Map.WaypointName());
            Item->SetNumberField(TEXT("distance"),FMath::RoundToInt(FVector::Dist2D(At,*Target)/100.f));
            Item->SetNumberField(TEXT("x"),FMath::RoundToInt(Target->X/100.f));
            Item->SetNumberField(TEXT("y"),FMath::RoundToInt(Target->Y/100.f));
            O->SetObjectField(TEXT("mapWaypoint"),Item);
        }
    }


    // AI 시작
    O->SetBoolField(TEXT("hasCheckpoint"),HasCheckpoint());
    auto Saves=MakeShared<FJsonObject>();Saves->SetObjectField(TEXT("auto"),AutoSaveInfo);Saves->SetObjectField(TEXT("checkpoint"),CheckpointSaveInfo);Saves->SetArrayField(TEXT("history"),SaveHistory);O->SetObjectField(TEXT("saves"),Saves);
    O->SetBoolField(TEXT("pauseMenu"),G->IsPauseMenu());O->SetBoolField(TEXT("hasStarted"),G->HasStarted());
    O->SetStringField(TEXT("tutorial"),G->Experience->Tutorial());O->SetBoolField(TEXT("tutorialSkipped"),G->Experience->Progress.bSkipped);
    O->SetStringField(TEXT("area"),G->Experience->Area());O->SetStringField(TEXT("roomStatus"),G->Experience->RoomStatus());
    auto Strings=[](const TArray<FString>& Values){TArray<TSharedPtr<FJsonValue>> Result;for(const auto& V:Values)Result.Add(MakeShared<FJsonValueString>(V));return Result;};
    O->SetArrayField(TEXT("landmarks"),Strings(G->Experience->NearbyLandmarks()));O->SetArrayField(TEXT("journal"),Strings(G->Experience->Journal()));
    O->SetStringField(TEXT("failureTip"),G->IsEnded()&&!G->bWon ? G->Ending.Contains(TEXT("OXYGEN")) ? TEXT("산소가 소진됐습니다. 다음 잠수에서는 30% 경고가 뜰 때 보급 위치와 예비 산소통 [Q]를 확인하세요.") : G->Ending.Contains(TEXT("짓눌")) ? TEXT("조타 시간이 끝나 촉수가 선체를 짓눌렀습니다. 다음에는 [A]와 [D]를 쉬지 말고 번갈아 눌러 게이지를 끝까지 채우세요.") : TEXT("적의 공격으로 체력이 소진됐습니다. 시야를 끊고, 걷거나 손전등을 꺼 노출을 줄이세요. 피난처 표지도 활용할 수 있습니다.") : FString());

    O->SetBoolField(TEXT("hidden"),G->IsDiverHidden());O->SetBoolField(TEXT("light"),G->bLight);O->SetBoolField(TEXT("inside"),G->bInsideBuilding);
    O->SetBoolField(TEXT("alert"),G->Alert>0.15f);O->SetBoolField(TEXT("chasing"),G->bChasing);
    O->SetBoolField(TEXT("salvage"),G->GetSalvageSite()!=INDEX_NONE);O->SetBoolField(TEXT("ended"),G->IsEnded());O->SetBoolField(TEXT("won"),G->bWon);

    O->SetStringField(TEXT("reason"),G->Ending);
    O->SetStringField(TEXT("prompt"),G->InteractionPrompt());
    O->SetNumberField(TEXT("escapePhase"),G->GetEscapePhase());O->SetBoolField(TEXT("escapeCapturing"),G->GetEscapePhase()==1&&G->EscapeClock>G->EscapeGrabStart-.2f);O->SetNumberField(TEXT("escapeProgress"),G->EscapeProgress);O->SetNumberField(TEXT("escapeTime"),G->EscapeTimeLeft);O->SetNumberField(TEXT("escapeSide"),G->EscapeLastSide);
    // AI 끝
    FString Guide;
    const FAbyssSite* Supply=G->SurvivalTarget();
    if (const FAbyssSite* Target=Supply ? Supply : G->FirstDiveTarget())
    {
        const APawn* Player=UGameplayStatics::GetPlayerPawn(this,0);
        const TCHAR* Task=Supply ? (Supply->ResourceDrop==EAbyssResourceDrop::Oxygen ? TEXT("산소 부족 · 보급 산소통을 [E]로 사용하세요") : TEXT("배터리 부족 · 가까운 배터리를 [E]로 챙기세요")) : Target->Kind==FAbyssSite::Fins ? TEXT("부두 오리발을 [E]로 챙기세요") :
            Target->Kind==FAbyssSite::Welder ? TEXT("부두 용접기를 [E]로 챙기세요") : TEXT("청록색 입구 안 보급함을 [E]로 열고 [SPACE]로 잠금을 푸세요");
        Guide=FString::Printf(TEXT("%s · %dm"),Task,FMath::RoundToInt(FVector::Dist2D(Player->GetActorLocation(),Target->Position)/100.0));
    }
    O->SetStringField(TEXT("guide"),Guide);
    FString Shelter;
    for (const FAbyssCityInterior& Room:G->CityInteriors)
        if (Room.bInside) { Shelter=G->IsInRepairBay() ? TEXT("정비소 안전 구역 · 몬스터 진입 금지 · 산소·체력·배터리 회복") : Room.bRefuge ? TEXT("피난처 · 추적을 피할 수 있습니다. 산소는 계속 소모됩니다.") : TEXT("추적 가능 구역 · 입구에서 떨어져 숨으세요."); break; }
    O->SetStringField(TEXT("shelter"),Shelter);
    O->SetStringField(TEXT("notice"),G->NoticeTime>0 ? G->Notice : FString());O->SetNumberField(TEXT("noticeSerial"),G->NoticeSerial);O->SetStringField(TEXT("noticeKind"),G->NoticeKind);
    TArray<TSharedPtr<FJsonValue>> Parts,Repaired;
    for(int32 I=0;I<3;++I){Parts.Add(MakeShared<FJsonValueNumber>(G->Inventory[I]));Repaired.Add(MakeShared<FJsonValueBoolean>(G->Repaired[I]));}
    O->SetArrayField(TEXT("parts"),Parts);O->SetArrayField(TEXT("repaired"),Repaired);
    O->SetNumberField(TEXT("missingPart"), G->MissingPartsUntil>G->Elapsed ? G->MissingPart : INDEX_NONE);
    const FString Cargo=G->Cargo ? G->Cargo->ToJson() : TEXT("[]");
    FString Payload=TEXT("window.abyssRuntime && window.abyssRuntime.receive(")+EncodeUIState(O)+TEXT(",")+Cargo+TEXT(");");
    if(Payload!=LastStatePayload){LastStatePayload=MoveTemp(Payload);Browser->ExecuteJavascript(LastStatePayload);}

}
