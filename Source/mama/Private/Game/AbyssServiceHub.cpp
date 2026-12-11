#include "Game/AbyssGameMode.h"
#include "Characters/AbyssDiver.h"
#include "Game/AbyssExperienceComponent.h"
#include "Status/AbyssConditionsComponent.h"
#include "Drone/AbyssDroneComponent.h"
#include "Inventory/AbyssInventoryComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

bool AAbyssGameMode::IsRepairBayPoint(const FVector& At,float Margin) const
{
    for(const auto& R:CityInteriors)if(R.Roof&&R.Roof->ActorHasTag(TEXT("AbyssInterior_RepairBay")))
        if(FMath::Abs(At.X-R.Center.X)<R.Extent.X-70+Margin&&FMath::Abs(At.Y-R.Center.Y)<R.Extent.Y-70+Margin&&At.Z<R.Center.Z&&At.Z>R.Center.Z-1200)return true;
    return false;
}
bool AAbyssGameMode::CrossesRepairBay(const FVector& From,const FVector& To,float Margin) const
{
    for(const auto& R:CityInteriors)if(R.Roof&&R.Roof->ActorHasTag(TEXT("AbyssInterior_RepairBay")))
    {
        const FVector E(R.Extent.X-70+Margin,R.Extent.Y-70+Margin,30000);
        if(FMath::LineBoxIntersection(FBox(R.Center-E,R.Center+E),From,To,To-From))return true;
    }
    return false;
}
FVector AAbyssGameMode::RepairBayOutside(const FVector& At,float Margin) const
{
    FVector Result=At;
    for(const auto& R:CityInteriors)if(R.Roof&&R.Roof->ActorHasTag(TEXT("AbyssInterior_RepairBay")))
    {
        const float X=R.Extent.X-70+Margin,Y=R.Extent.Y-70+Margin;
        if(FMath::Abs(At.X-R.Center.X)>X||FMath::Abs(At.Y-R.Center.Y)>Y)continue;
        if(X-FMath::Abs(At.X-R.Center.X)<Y-FMath::Abs(At.Y-R.Center.Y))Result.X=R.Center.X+(At.X<R.Center.X?-X-10:X+10);
        else Result.Y=R.Center.Y+(At.Y<R.Center.Y?-Y-10:Y+10);
    }
    return Result;
}
FVector AAbyssGameMode::AvoidRepairBay(const FVector& From,const FVector& To,float Margin) const
{
    if(!CrossesRepairBay(From,To,Margin))return To;
    for(const auto& R:CityInteriors)if(R.Roof&&R.Roof->ActorHasTag(TEXT("AbyssInterior_RepairBay")))
    {
        const double DX=FMath::Abs(From.X-R.Center.X)-(R.Extent.X-70+Margin),DY=FMath::Abs(From.Y-R.Center.Y)-(R.Extent.Y-70+Margin);
        FVector Tangent=FVector::ZeroVector;
        if(DX>0&&(DY<=0||DX<DY))Tangent.Y=To.Y<R.Center.Y?-1:1;
        else Tangent.X=To.X<R.Center.X?-1:1;
        const FVector Next=From+Tangent*FVector::Dist2D(From,To);
        if(!CrossesRepairBay(From,Next,Margin))return Next;
    }
    return From;
}
void AAbyssGameMode::UpdateKrakenAwareness()
{
    auto* P=UGameplayStatics::GetPlayerPawn(this,0);if(!P||!RoamingKraken)return;
    const bool Safe=IsInRepairBay();
    if(Safe || (bKrakenTrackingLight&&(bInsideBuilding||!bLight||BatteryRemaining<=0||bHidden)))
    {
        if(bKrakenTrackingLight||KrakenInvestigateRemaining>0)KrakenPatrolAlong+=8000.f;
        bKrakenTrackingLight=false;KrakenInvestigateRemaining=0;bKrakenInvestigatingNoise=false;KrakenClearanceAge=1.f;return;
    }
    // A failed QTE reveals the sound's position, never a hidden player's live position.
    if(bKrakenInvestigatingNoise&&KrakenInvestigateRemaining>0)return;
    const bool Sees=!bInsideBuilding&&PlayerLightVisible(RoamingKraken,RoamingKraken->GetActorLocation(),MapHalfExtent*2.f);
    if(Sees){KrakenInvestigateTarget=P->GetActorLocation();KrakenInvestigateRemaining=2.f;bKrakenTrackingLight=true;bKrakenInvestigatingNoise=false;}
    else if(bKrakenTrackingLight){bKrakenTrackingLight=false;KrakenInvestigateRemaining=0;KrakenPatrolAlong+=8000.f;KrakenClearanceAge=1.f;}
}
void AAbyssGameMode::ToggleAdmin()
{
    const double Now=FPlatformTime::Seconds();if(Now-AdminToggleTime<.15)return;AdminToggleTime=Now;
    bAdminOpen=!bAdminOpen;bInventory=false;if(DroneSupport->bChoiceOpen||DroneSupport->bAiming)DroneSupport->CloseChoice();Experience->SetPaused(bMenu||bAdminOpen);
}
void AAbyssGameMode::AdminAction(const FString& Action)
{
    if(!bAdminOpen)return;
    auto* P=Cast<AAbyssDiver>(UGameplayStatics::GetPlayerPawn(this,0));if(!P)return;
    auto Playing=[&](){bMenu=false;bEnded=false;bWon=false;bHasStarted=true;Elapsed=FMath::Max(.001f,Elapsed);};
    if(Action==TEXT("time1")||Action==TEXT("time2")||Action==TEXT("time4"))
    {AdminTimeScale=Action==TEXT("time4")?4.f:Action==TEXT("time2")?2.f:1.f;UGameplayStatics::SetGlobalTimeDilation(this,AdminTimeScale);}
    else if(Action==TEXT("minute")||Action==TEXT("day"))
    {const float Step=Action==TEXT("day")?Conditions->SecondsPerDay:60.f;Elapsed+=Step;Conditions->Advance(Step,Elapsed);AdvanceRoadSupplies(Step);}
    else if(Action.StartsWith(TEXT("stage"))&&Action.Len()==6&&Action[5]>=TEXT('0')&&Action[5]<=TEXT('3'))
    {Playing();ResetEscapeEncounter();const int32 Stage=Action[5]-TEXT('0');for(int32 I=0;I<3;++I)Repaired[I]=I<Stage;RepairSite=SalvageSite=INDEX_NONE;RepairProgress=0;UpdateSubmarineModel();}
    else if(Action==TEXT("refill")){Oxygen=OxygenCapacity;Health=100;BatteryRemaining=FlashlightDuration;FAbyssConditionState Clean;Clean.NextEvent=Conditions->MinimumInterval;Conditions->Restore(Clean,Elapsed);}
    else if(Action.StartsWith(TEXT("item"))&&Action.Len()==5&&Action[4]>=TEXT('0')&&Action[4]<=TEXT('3'))
    {Playing();TryCollectPart(Action[4]-TEXT('0'));}
    else if(Action==TEXT("gear"))
    {Playing();bHasWelder=true;FinsRemaining=60;for(auto& S:Sites)if(S.Kind==FAbyssSite::Fins||S.Kind==FAbyssSite::Welder){S.bUsed=true;if(S.Visual)S.Visual->SetActorHiddenInGame(true);if(S.LabelVisual)S.LabelVisual->SetActorHiddenInGame(true);}}
    else if(Action==TEXT("bay")){Playing();P->SetActorLocation(CheckpointPosition+FVector(0,0,70));UpdateBuilding();}
    else if(Action==TEXT("drops"))RefreshRoadSupplies(FMath::Rand());
    else if(Action==TEXT("qte"))
    {
        Playing();ResetEscapeEncounter();SalvageSite=RepairSite=INDEX_NONE;
        for(int32 I=0;I<Sites.Num();++I)if(!Sites[I].bUsed&&(Sites[I].Kind<3||Sites[I].Kind==FAbyssSite::LootCache))
        {P->SetActorLocation(Sites[I].Position+FVector(0,0,70));UpdateBuilding();if(InteractionTarget()==I){Interact();break;}}
    }
    else if((Action==TEXT("qtewin")||Action==TEXT("qtefail"))&&SalvageSite!=INDEX_NONE)
    {SalvageTime=Action==TEXT("qtewin")?SalvageTarget*SalvageDuration:0.f;SubmitSalvage();}
    else if(Action.StartsWith(TEXT("drone"))&&Action.Len()==6&&Action[5]>=TEXT('0')&&Action[5]<=TEXT('5'))
    {Playing();Repaired[0]=true;UpdateSubmarineModel();FAbyssDroneState State;State.bRecovered=true;State.Selected=Action[5]-TEXT('0');State.Candidates={0,1,2,3,4,5};DroneSupport->Restore(State);}
    else if(Action.StartsWith(TEXT("effect"))&&Action.Len()==7&&Action[6]>=TEXT('0')&&Action[6]<=TEXT('4'))
    {Playing();Elapsed=FMath::Max(Elapsed,Conditions->FirstEventTime());FAbyssConditionState State;State.Active=static_cast<EAbyssCondition>(Action[6]-TEXT('0'));State.Remaining=State.Active==EAbyssCondition::None?0:Conditions->Duration;State.NextEvent=Conditions->MinimumInterval;Conditions->Restore(State,Elapsed);}
    else if(Action==TEXT("escape"))
    {Playing();ResetEscapeEncounter();for(bool& R:Repaired)R=true;UpdateSubmarineModel();SalvageSite=RepairSite=INDEX_NONE;P->SetActorLocation(Sites[HarborHatchIndex].Position+FVector(0,0,70));BeginEscapeEncounter();}
    else if(Action==TEXT("launch"))StartSubmarineDeparture();
    else if(Action==TEXT("shot"))SkipEscapeShot();
    else if(Action==TEXT("left"))SteerEscape(-1);
    else if(Action==TEXT("right"))SteerEscape(1);
    else if(Action==TEXT("win")){Playing();ResetEscapeEncounter();bEscapeEncounterComplete=true;EndRun(true,TEXT("ADMIN / ESCAPE PREVIEW"));}
    else if(Action==TEXT("drown")){Playing();EndRun(false,TEXT("OXYGEN DEPLETED / ADMIN PREVIEW"));}
    else if(Action==TEXT("hit")){Playing();EndRun(false,TEXT("DIVER LOST / ADMIN PREVIEW"));}
    else {Notify(TEXT("현재 상태에서 실행할 수 없는 디버그 동작입니다."));return;}
    Cargo->Sync(Inventory);Experience->SetPaused(bMenu||bAdminOpen);
}
