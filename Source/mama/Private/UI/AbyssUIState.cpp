#include "UI/AbyssUIComponent.h"
// [AI: ChatGPT] 시작 - 탐사 보조 드론 기능 구현
#include "Drone/AbyssDroneComponent.h"
#include "World/AbyssExplorationComponent.h"
// [AI] 끝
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
// [AI: ChatGPT] 시작 - UI 상태 전송 경량화
FString EncodeUIState(const TSharedRef<FJsonObject>& O){FString S;FJsonSerializer::Serialize(O,TJsonWriterFactory<TCHAR,TCondensedJsonPrintPolicy<TCHAR>>::Create(&S));return S;}
// [AI] 끝
}
// [AI: ChatGPT] 시작 - 플레이 편의·튜토리얼·일시정지 UI 구현
void UAbyssUIComponent::SendState()
{
    auto G=Game();if(!G || !G->bWorldReady || !Browser.IsValid() || !bReady)return;
// [AI: ChatGPT] 시작 - UI 상태 전송 경량화
    if(G->Cargo)G->Cargo->Sync(G->Inventory);
// [AI] 끝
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
    // [AI: ChatGPT] 시작 - 실제 QTE 속도를 화면에 표시
    O->SetNumberField(TEXT("salvageSpeed"),G->SalvageSpeed);
    // [AI] 끝
    O->SetBoolField(TEXT("inventory"),G->bInventory);O->SetBoolField(TEXT("mapOpen"),G->Exploration&&G->Exploration->bMapOpen);O->SetBoolField(TEXT("menu"),G->bMenu);O->SetBoolField(TEXT("hasSave"),HasSave());
// [AI: ChatGPT] 시작 - 시작 로딩·잠수함 중간 저장 구현
    O->SetBoolField(TEXT("hasCheckpoint"),HasCheckpoint());
    auto Saves=MakeShared<FJsonObject>();Saves->SetObjectField(TEXT("auto"),AutoSaveInfo);Saves->SetObjectField(TEXT("checkpoint"),CheckpointSaveInfo);Saves->SetArrayField(TEXT("history"),SaveHistory);O->SetObjectField(TEXT("saves"),Saves);
    O->SetBoolField(TEXT("pauseMenu"),G->bPauseMenu);O->SetBoolField(TEXT("hasStarted"),G->bHasStarted);
    O->SetStringField(TEXT("tutorial"),G->Experience->Tutorial());O->SetBoolField(TEXT("tutorialSkipped"),G->Experience->Progress.bSkipped);
    O->SetStringField(TEXT("area"),G->Experience->Area());O->SetStringField(TEXT("roomStatus"),G->Experience->RoomStatus());
    auto Strings=[](const TArray<FString>& Values){TArray<TSharedPtr<FJsonValue>> Result;for(const auto& V:Values)Result.Add(MakeShared<FJsonValueString>(V));return Result;};
    O->SetArrayField(TEXT("landmarks"),Strings(G->Experience->NearbyLandmarks()));O->SetArrayField(TEXT("journal"),Strings(G->Experience->Journal()));
    O->SetStringField(TEXT("failureTip"),G->bEnded&&!G->bWon ? G->Ending.Contains(TEXT("OXYGEN")) ? TEXT("산소가 소진됐습니다. 다음 잠수에서는 30% 경고가 뜰 때 보급 위치와 예비 산소통 [Q]를 확인하세요.") : G->Ending.Contains(TEXT("짓눌")) ? TEXT("조타 시간이 끝나 촉수가 선체를 짓눌렀습니다. 다음에는 [A]와 [D]를 쉬지 말고 번갈아 눌러 게이지를 끝까지 채우세요.") : TEXT("적의 공격으로 체력이 소진됐습니다. 시야를 끊고, 걷거나 손전등을 꺼 노출을 줄이세요. 피난처 표지도 활용할 수 있습니다.") : FString());
// [AI] 끝
    O->SetBoolField(TEXT("hidden"),G->bHidden);O->SetBoolField(TEXT("light"),G->bLight);O->SetBoolField(TEXT("inside"),G->bInsideBuilding);
    O->SetBoolField(TEXT("alert"),G->Alert>0.15f);O->SetBoolField(TEXT("chasing"),G->bChasing);
    O->SetBoolField(TEXT("salvage"),G->SalvageSite!=INDEX_NONE);O->SetBoolField(TEXT("ended"),G->bEnded);O->SetBoolField(TEXT("won"),G->bWon);
// [AI: ChatGPT] 시작 - 탐사 보조 드론 기능 구현
    O->SetStringField(TEXT("reason"),G->Ending);
    O->SetStringField(TEXT("prompt"),G->InteractionPrompt());
    O->SetNumberField(TEXT("escapePhase"),G->EscapePhase);O->SetBoolField(TEXT("escapeCapturing"),G->EscapePhase==1&&G->EscapeClock>G->EscapeGrabStart-.2f);O->SetNumberField(TEXT("escapeProgress"),G->EscapeProgress);O->SetNumberField(TEXT("escapeTime"),G->EscapeTimeLeft);O->SetNumberField(TEXT("escapeSide"),G->EscapeLastSide);
    auto D=G->DroneSupport->ToJson();D->SetBoolField(TEXT("open"),G->DroneSupport->bChoiceOpen);D->SetBoolField(TEXT("aiming"),G->DroneSupport->bAiming);D->SetStringField(TEXT("status"),G->DroneSupport->Status);D->SetStringField(TEXT("guidance"),G->DroneSupport->Guidance);O->SetObjectField(TEXT("drone"),D);
// [AI] 끝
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
// [AI: ChatGPT] 시작 - UI 상태 전송 경량화
    FString Payload=TEXT("window.abyssRuntime && window.abyssRuntime.receive(")+EncodeUIState(O)+TEXT(",")+Cargo+TEXT(");");
    if(Payload!=LastStatePayload){LastStatePayload=MoveTemp(Payload);Browser->ExecuteJavascript(LastStatePayload);}
// [AI] 끝
}
// [AI] 끝
