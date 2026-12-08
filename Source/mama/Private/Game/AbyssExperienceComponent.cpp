// [AI: ChatGPT] 시작 - 플레이 편의·튜토리얼·일시정지 UI 구현
#include "Game/AbyssExperienceComponent.h"
#include "Game/AbyssGameMode.h"
#include "Drone/AbyssDroneComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Dom/JsonObject.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/PointLightComponent.h"

namespace
{
FName RoomKey(AActor* Roof)
{
    if(Roof)for(FName Tag:Roof->Tags)if(Tag.ToString().StartsWith(TEXT("AbyssInterior_")))return Tag;
    return NAME_None;
}
}
UAbyssExperienceComponent::UAbyssExperienceComponent(){PrimaryComponentTick.bCanEverTick=false;}
AAbyssGameMode* UAbyssExperienceComponent::Game() const{return Cast<AAbyssGameMode>(GetOwner());}
void UAbyssExperienceComponent::Initialize()
{
    if(const auto* P=UGameplayStatics::GetPlayerPawn(this,0))Home=TutorialOrigin=P->GetActorLocation();
    auto* G=Game();if(!G || !G->CheckpointMarker || StatusAnchor)return;
    StatusAnchor=GetWorld()->SpawnActor<AActor>();auto* Root=NewObject<USceneComponent>(StatusAnchor);StatusAnchor->SetRootComponent(Root);Root->RegisterComponent();
    for(int32 I=0;I<3;++I)
    {
        auto* Light=NewObject<UPointLightComponent>(StatusAnchor);Light->SetupAttachment(Root);Light->SetIntensity(30);Light->SetAttenuationRadius(160);Light->SetCastShadows(false);Light->RegisterComponent();
        Light->SetWorldLocation(G->CheckpointPosition+FVector(-100,I*55-55,150));StatusLights.Add(Light);
    }
}
void UAbyssExperienceComponent::SetPaused(bool Paused)
{
    auto* G=Game();if(!G)return;
    for(const auto& Pair:G->CreatureAnimations)if(IsValid(Pair.Key))if(auto* Skin=Pair.Key->FindComponentByClass<USkeletalMeshComponent>())Skin->bPauseAnims=Paused;
    if(G->EscapeKraken)G->EscapeKraken->bPauseAnims=Paused;
}
void UAbyssExperienceComponent::SetTutorial(bool Enabled,bool Restart)
{
    Progress.bSkipped=!Enabled;
    if(Restart){Progress.Seen=0;if(const auto* P=UGameplayStatics::GetPlayerPawn(this,0))TutorialOrigin=P->GetActorLocation();}
}
FString UAbyssExperienceComponent::Tutorial() const
{
    auto* G=Game();if(!G || Progress.bSkipped || G->bEnded || G->EscapePhase>0)return FString();
    const auto Unseen=[&](int32 Flag){return !(Progress.Seen&Flag);};
    if(G->SalvageSite!=INDEX_NONE && Unseen(Timing))return TEXT("회수 타이밍 · 흰 선이 녹색 구간에 들어오면 [SPACE]를 누르세요. 실패하면 소리가 납니다.");
    if(G->bInventory && Unseen(Inventory))return TEXT("장비 보관함 · 아이템을 드래그해서 정리할 수 있습니다. [TAB]으로 닫으면 잠수를 계속합니다.");
    if(G->AtCheckpoint() && Unseen(Save))return TEXT("잠수함 중간 저장 · 청록색 SAVE 지점에서 [E]. 자동 저장과 별도로 보관됩니다.");
    if(G->DroneSupport->State.bRecovered && G->DroneSupport->State.Selected<0 && Unseen(Drone))return TEXT("탐사 드론 · [G]로 제안을 열고 기능 하나를 선택하세요. 선택 후에는 변경할 수 없습니다.");
    if(G->Oxygen<G->OxygenCapacity*.6f && G->Inventory[3]>0 && Unseen(Oxygen))return TEXT("산소 보충 · [Q]로 예비 산소통을 사용하세요. 산소가 가득 차면 사용하지 않습니다.");
    if(G->BatteryRemaining<G->FlashlightDuration*.4f && Unseen(Light))return TEXT("배터리 아끼기 · [F]로 손전등을 끌 수 있습니다. 어두워지지만 적에게 덜 노출됩니다.");
    if(Unseen(Move))return TEXT("첫 잠수 · [W A S D]로 주변을 움직여보세요. [SHIFT]는 빠르지만 산소를 더 소모합니다.");
    if(Unseen(Look))return TEXT("주변 살피기 · 마우스로 시점을 움직이세요. [V]로 시점을 바꾸고 ESC 설정에서 감도를 조절할 수 있습니다.");
    if(Unseen(Interact))return TEXT("장비 챙기기 · 대상 가까이에서 이름과 [E] 안내를 확인하세요. 밝게 강조된 대상 하나에만 상호작용합니다.");
    if(Unseen(Inventory))return TEXT("장비 확인 · [TAB]으로 인벤토리를 열어 산소통과 부품을 확인해보세요.");
    const int32 Stage=G->NextRepairStage();
    if(Stage<3 && G->Inventory[Stage]>=2 && G->bHasWelder && Unseen(Repair))return TEXT("잠수함 수리 · 선체 가까이에서 [E]를 누른 뒤 4초 동안 근처에 머무르세요. 전력 → 선체 → 추진 순서입니다.");
    return FString();
}
FName UAbyssExperienceComponent::CurrentRoom() const
{
    if(auto* G=Game())for(const auto& Room:G->CityInteriors)if(Room.bInside)return RoomKey(Room.Roof);
    return NAME_None;
}
FString UAbyssExperienceComponent::RoomName(FName Key)
{
    const FString S=Key.ToString();
    if(S.Contains(TEXT("RepairBay")))return TEXT("노틸러스 정비소");
    if(S.Contains(TEXT("PortAuth")))return TEXT("항만청");
    if(S.Contains(TEXT("Bank")))return TEXT("메리디언 은행");
    if(S.Contains(TEXT("Market")))return TEXT("코너 마켓");
    if(S.Contains(TEXT("Warehouse")))return TEXT("항만 창고 ")+S.Right(1);
    if(S.Contains(TEXT("SeaCave")))return TEXT("해저 동굴");
    if(S.Contains(TEXT("Shipwreck")))return TEXT("난파선");
    // Display only (save keys use the FName): show the trailing building number, not the mesh asset name (SM_Block_05_13).
    FString Number;S.Split(TEXT("_"),nullptr,&Number,ESearchCase::IgnoreCase,ESearchDir::FromEnd);
    return Number.IsNumeric() ? TEXT("침수 건물 ")+Number+TEXT("동") : TEXT("침수 건물");
}
FString UAbyssExperienceComponent::Area() const
{
    const FName Room=CurrentRoom();if(!Room.IsNone())return RoomName(Room);
    const auto* P=UGameplayStatics::GetPlayerPawn(this,0);if(!P)return FString();
    const FVector At=P->GetActorLocation();
    if(FVector::DistSquared2D(At,Home)<FMath::Square(3200.f))return TEXT("항만 · 노틸러스 정비 구역");
    if(FMath::Abs(At.X)<3500)return At.Y>0 ? TEXT("중앙 대로 · 북부") : TEXT("중앙 대로 · 남부");
    return At.X<0 ? (At.Y>0 ? TEXT("서부 도심 · 북부") : TEXT("서부 도심 · 남부")) : (At.Y>0 ? TEXT("동부 도심 · 북부") : TEXT("동부 도심 · 남부"));
}
TArray<FString> UAbyssExperienceComponent::NearbyLandmarks() const
{
    TArray<FString> Result;const auto* G=Game();const auto* P=UGameplayStatics::GetPlayerPawn(this,0);if(!G || !P)return Result;
    TArray<TPair<double,FString>> Nearby;
    // [AI: ChatGPT] 시작 - 먼 건물의 태그·이름·제곱근 계산 생략
    const FVector At=P->GetActorLocation();
    for(const auto& Room:G->CityInteriors)
    {
        const FVector D=Room.Center-At;if(D.SizeSquared2D()>FMath::Square(5000.0))continue;
        const FName Key=RoomKey(Room.Roof);if(Key.IsNone() || Key.ToString().Contains(TEXT("Lobby_")))continue;
        const double Distance=D.Size2D();
        // [AI] 끝
        const TCHAR* Bearing=FMath::Abs(D.X)>FMath::Abs(D.Y) ? (D.X>0 ? TEXT("동") : TEXT("서")) : (D.Y>0 ? TEXT("북") : TEXT("남"));
        Nearby.Emplace(Distance,FString::Printf(TEXT("%s · %s쪽 %dm"),*RoomName(Key),Bearing,FMath::RoundToInt(Distance/100)));
    }
    Nearby.Sort([](const auto& A,const auto& B){return A.Key<B.Key;});
    for(int32 I=0;I<FMath::Min(3,Nearby.Num());++I)Result.Add(Nearby[I].Value);
    return Result;
}
TArray<FString> UAbyssExperienceComponent::Journal() const
{
    TArray<FString> Result;auto* G=Game();if(!G || Progress.Visited.IsEmpty())return Result;
    // [AI: ChatGPT] 시작 - 방문한 방마다 전체 보급함을 다시 훑지 않도록 한 번 집계
    TMap<FName,FIntPoint> Counts;
    for(const auto& Site:G->Sites)if(Site.Kind==FAbyssSite::LootCache && Site.InteriorRoof)
    {
        auto& Count=Counts.FindOrAdd(RoomKey(Site.InteriorRoof),FIntPoint(0,0));++Count.X;Count.Y+=Site.bUsed;
    }
    for(FName Key:Progress.Visited)
    {
        const FIntPoint* Count=Counts.Find(Key);const int32 Total=Count?Count->X:0,Opened=Count?Count->Y:0;
        Result.Add(RoomName(Key)+(Total>0 ? FString::Printf(TEXT(" · 보급함 %d/%d%s"),Opened,Total,Opened==Total ? TEXT(" · 확인 완료") : TEXT(" · 남은 보급함 있음")) : TEXT(" · 방문함")));
    }
    // [AI] 끝
    Result.Sort();return Result;
}
FString UAbyssExperienceComponent::RoomStatus() const
{
    const FName Key=CurrentRoom();if(Key.IsNone())return FString();
    auto* G=Game();int32 Total=0,Opened=0;
    for(const auto& Site:G->Sites)if(Site.Kind==FAbyssSite::LootCache && Site.InteriorRoof && RoomKey(Site.InteriorRoof)==Key){++Total;Opened+=Site.bUsed;}
    return Total>0 ? FString::Printf(TEXT("보급함 %d/%d · %s"),Opened,Total,Opened==Total ? TEXT("보급함 확인 완료") : TEXT("아직 열지 않은 보급함 있음")) : TEXT("방문 기록 저장됨");
}
bool UAbyssExperienceComponent::SafeRestorePoint(const FVector& Saved,FVector& Out) const
{
    const auto* G=Game();if(!G || Saved.ContainsNaN())return false;
    FCollisionQueryParams Q;Q.AddIgnoredActor(UGameplayStatics::GetPlayerPawn(this,0));Q.AddIgnoredActor(G->DroneSupport->Drone);
    for(const FVector Base:{Saved,Home})
        for(int32 Ring=0;Ring<=5;++Ring)
            for(int32 I=0;I<(Ring ? 8 : 1);++I)
            {
                const float Angle=I*PI/4;const FVector Candidate=Base+FVector(FMath::Cos(Angle),FMath::Sin(Angle),0)*Ring*70.f;
                if(FMath::Abs(Candidate.X)>G->MapHalfExtent || FMath::Abs(Candidate.Y)>G->MapHalfExtent)continue;
                FHitResult Floor;
                if(!GetWorld()->LineTraceSingleByChannel(Floor,Candidate+FVector(0,0,140),Candidate-FVector(0,0,240),ECC_WorldStatic,Q)||Floor.bStartPenetrating||Floor.ImpactNormal.Z<.65f)continue;
                const FVector Standing=Floor.ImpactPoint+FVector(0,0,70);
                if(GetWorld()->OverlapBlockingTestByChannel(Standing,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(40),Q))continue;
                Out=Standing;return true;
            }
    return false;
}
bool UAbyssExperienceComponent::WarnAmbush(int32 Index)
{
    auto* G=Game();if(!G || !G->Sites.IsValidIndex(Index) || !G->Sites[Index].bUsed || !G->Sites[Index].bAmbushPlanned || G->CacheMonsters.Contains(Index) || PendingAmbushes.Contains(Index) || G->CacheMonsters.Num()+PendingAmbushes.Num()>=G->MaximumCacheAmbushes)return false;
    for(const auto& Room:G->CityInteriors)if(Room.bRefuge && Room.Roof==G->Sites[Index].InteriorRoof)return false;
    PendingAmbushes.Add(Index,1.8f);
    G->Notify(TEXT("상자 안쪽에서 긁는 소리가 들립니다. 한 걸음 물러나세요."),TEXT("warning"),85);
    G->PlayCue(TEXT("cache_open"));G->TriggerWorldEffect(TEXT("repair_start"),G->Sites[Index].Position);
    return true;
}
void UAbyssExperienceComponent::Advance(float Dt)
{
    auto* G=Game();const auto* P=UGameplayStatics::GetPlayerPawn(this,0);if(!G || !P)return;
    LoadGrace=FMath::Max(0.f,LoadGrace-Dt);
    if(FVector::DistSquared2D(P->GetActorLocation(),TutorialOrigin)>FMath::Square(200.f))Mark(Move);
    for(int32 I=0;I<StatusLights.Num();++I){StatusLights[I]->SetLightColor(G->Repaired[I] ? FLinearColor(.15f,.8f,.5f) : FLinearColor(.65f,.3f,.06f));StatusLights[I]->SetIntensity(G->Repaired[I] ? 80.f : 20.f);}
    if(bInventoryWasOpen&&!G->bInventory)Mark(Inventory);bInventoryWasOpen=G->bInventory;
    if(G->DroneSupport->State.Selected>=0)Mark(Drone);
    RoomClock-=Dt;if(RoomClock<=0){RoomClock=.5f;const FName Key=CurrentRoom();if(!Key.IsNone())Progress.Visited.AddUnique(Key);}
    TArray<int32> Ready;
    for(auto& Entry:PendingAmbushes){Entry.Value-=Dt;if(Entry.Value<=0)Ready.Add(Entry.Key);}
    for(int32 Index:Ready){PendingAmbushes.Remove(Index);G->SpawnCacheAmbush(Index);}
}
TSharedRef<FJsonObject> UAbyssExperienceComponent::ToJson() const
{
    auto O=MakeShared<FJsonObject>();O->SetNumberField(TEXT("seen"),Progress.Seen);O->SetBoolField(TEXT("skipped"),Progress.bSkipped);
    TArray<TSharedPtr<FJsonValue>> Rooms;for(FName Key:Progress.Visited)Rooms.Add(MakeShared<FJsonValueString>(Key.ToString()));
    O->SetArrayField(TEXT("visited"),Rooms);return O;
}
bool UAbyssExperienceComponent::Deserialize(const TSharedPtr<FJsonObject>& O,FAbyssExperienceProgress& Out)
{
    Out=FAbyssExperienceProgress();if(!O){Out.bSkipped=true;return true;}
    double Seen;bool Skipped;const TArray<TSharedPtr<FJsonValue>>* Rooms;
    if(!O->TryGetNumberField(TEXT("seen"),Seen)||!FMath::IsFinite(Seen)||Seen<0||Seen>1023||Seen!=FMath::FloorToDouble(Seen)||!O->TryGetBoolField(TEXT("skipped"),Skipped)||!O->TryGetArrayField(TEXT("visited"),Rooms)||Rooms->Num()>256)return false;
    Out.Seen=int32(Seen);Out.bSkipped=Skipped;
    for(const auto& V:*Rooms){FString Key;if(!V->TryGetString(Key)||Key.Len()>128||!Key.StartsWith(TEXT("AbyssInterior_")))return false;Out.Visited.AddUnique(FName(*Key));}
    return true;
}
void UAbyssExperienceComponent::Restore(const FAbyssExperienceProgress& In)
{
    Progress=In;PendingAmbushes.Empty();bInventoryWasOpen=false;LoadGrace=Game()->bSmokeTest ? 0.f : 1.5f;SetPaused(false);
}
// [AI] 끝
