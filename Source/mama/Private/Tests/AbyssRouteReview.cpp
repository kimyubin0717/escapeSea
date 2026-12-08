// [AI: ChatGPT] 시작 - 정상 자원·AI 진행 관찰 검수
#include "Game/AbyssGameMode.h"
#include "Characters/AbyssDiver.h"
#include "Drone/AbyssDroneComponent.h"
#include "Game/AbyssExperienceComponent.h"
#include "Save/AbyssSaveService.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"
#include "AbyssReviewNavigation.h"

// Review-only grid A*: 150cm cells, floor traced per cell, steps <=55cm, 36cm sphere sweep between cells.
static bool FindGridPath(AActor* P,const FVector& From,const FVector& To,TArray<FVector>& Out)
{
    UWorld* W=P->GetWorld();FCollisionQueryParams Q;Q.AddIgnoredActor(P);float Radius=36,Half=0;P->GetSimpleCollisionCylinder(Radius,Half);Radius=FMath::Max(36.f,Radius+8);
    const float Cell=150;const FVector O=From;
    auto Key=[](int32 X,int32 Y){return int64((uint64(uint32(X))<<32)|uint32(Y));};
    TMap<int64,float> FloorZ;
    auto Floor=[&](int32 X,int32 Y,float Ref)
    {
        if(const float* F=FloorZ.Find(Key(X,Y)))return *F;
        const FVector C=O+FVector(X*Cell,Y*Cell,0);FHitResult H;
        const float Z=W->LineTraceSingleByChannel(H,FVector(C.X,C.Y,Ref+300),FVector(C.X,C.Y,Ref-400),ECC_Pawn,Q)?H.ImpactPoint.Z:Ref-70;
        return FloorZ.Add(Key(X,Y),Z);
    };
    const int32 TX=FMath::RoundToInt((To.X-O.X)/Cell),TY=FMath::RoundToInt((To.Y-O.Y)/Cell);
    const int32 MinX=FMath::Min(0,TX)-30,MaxX=FMath::Max(0,TX)+30,MinY=FMath::Min(0,TY)-30,MaxY=FMath::Max(0,TY)+30;
    struct FNode{float F;int64 K;int32 X,Y;};
    TArray<FNode> Open;TMap<int64,float> G;TMap<int64,int64> Parent;
    Open.HeapPush({0,Key(0,0),0,0},[](const FNode& A,const FNode& B){return A.F<B.F;});G.Add(Key(0,0),0);FloorZ.Add(Key(0,0),From.Z-70);
    int32 Expanded=0;
    while(!Open.IsEmpty() && ++Expanded<60000)
    {
        FNode N;Open.HeapPop(N,[](const FNode& A,const FNode& B){return A.F<B.F;});
        const FVector NP=O+FVector(N.X*Cell,N.Y*Cell,0);const float NZ=FloorZ[N.K];
        if(FVector::Dist2D(NP,To)<160 && FMath::Abs(NZ+70-To.Z)<260)
        {
            FHitResult LastHit;
            if(W->SweepSingleByChannel(LastHit,FVector(NP.X,NP.Y,NZ+70),To,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(Radius),Q))continue;
            TArray<FVector> Rev;int64 K=N.K;
            while(K!=Key(0,0)){const int32 X=int32(K>>32),Y=int32(uint32(K&0xffffffff));Rev.Add(O+FVector(X*Cell,Y*Cell,FloorZ[K]+70-O.Z));K=Parent[K];}
            Out.Reset();for(int32 I=Rev.Num()-1;I>=0;--I)Out.Add(Rev[I]);Out.Add(To);return true;
        }
        for(const FIntPoint D:{FIntPoint(1,0),FIntPoint(-1,0),FIntPoint(0,1),FIntPoint(0,-1),FIntPoint(1,1),FIntPoint(1,-1),FIntPoint(-1,1),FIntPoint(-1,-1)})
        {
            const int32 X=N.X+D.X,Y=N.Y+D.Y;if(X<MinX||X>MaxX||Y<MinY||Y>MaxY)continue;
            const int64 K=Key(X,Y);const float Step=(D.X&&D.Y)?1.414f:1.f;const float NG=G[N.K]+Step;
            if(const float* Old=G.Find(K);Old && *Old<=NG)continue;
            const float Z=Floor(X,Y,NZ);if(FMath::Abs(Z-NZ)>55)continue;
            FHitResult H;const FVector A=FVector(NP.X,NP.Y,NZ+70),B=O+FVector(X*Cell,Y*Cell,0);
            if(W->SweepSingleByChannel(H,A,FVector(B.X,B.Y,Z+70),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(Radius),Q))continue;
            G.Add(K,NG);Parent.Add(K,N.K);
            Open.HeapPush({NG+FMath::Sqrt(float(FMath::Square(TX-X)+FMath::Square(TY-Y))),K,X,Y},[](const FNode& A,const FNode& B){return A.F<B.F;});
        }
    }
    return false;
}

// [AI: ChatGPT] 시작 - 입구 중심을 격자와 독립적으로 통과
void BuildReviewWaypoints(AActor* P,const FVector& Target,TArray<FVector>& Out)
{
    Out.Reset();auto* Game=P->GetWorld()->GetAuthGameMode<AAbyssGameMode>();
    if(Game)for(const auto& Room:Game->CityInteriors)
    {
        auto Inside=[&](const FVector& V){return FMath::Abs(V.X-Room.Center.X)<Room.Extent.X && FMath::Abs(V.Y-Room.Center.Y)<Room.Extent.Y;};
        const bool StartInside=Inside(P->GetActorLocation()),EndInside=Inside(Target);if(StartInside==EndInside)continue;
        const FVector D=Room.Entrance-Room.Center;
        const FVector Normal=FMath::Abs(D.X)*Room.Extent.Y>=FMath::Abs(D.Y)*Room.Extent.X?FVector(FMath::Sign(D.X),0,0):FVector(0,FMath::Sign(D.Y),0);
        const FVector Inner=Room.Entrance-Normal*180,Outer=Room.Entrance+Normal*180;
        if(StartInside){Out.Insert(Outer,0);Out.Insert(Inner,0);}else{Out.Add(Outer);Out.Add(Inner);}
    }
    Out.Add(Target);
    // Interaction anchors may be under a floor; review movement follows the same floor height as the diver.
    FCollisionQueryParams FloorQuery;FloorQuery.AddIgnoredActor(P);
    for(FVector& Stop:Out)
    {
        FHitResult Floor;
        if(P->GetWorld()->LineTraceSingleByChannel(Floor,Stop+FVector(0,0,160),Stop-FVector(0,0,400),ECC_Pawn,FloorQuery) && Floor.ImpactNormal.Z>.65f)
            Stop.Z=Floor.ImpactPoint.Z+70.f;
    }
}
bool ReviewSegmentClear(AActor* P,const FVector& From,const FVector& To)
{
    FCollisionQueryParams Query;Query.AddIgnoredActor(P);FHitResult Hit;
    return !P->GetWorld()->SweepSingleByChannel(Hit,From,To,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(40),Query);
}
bool FindRoutePath(AActor* P,const FVector& From,const FVector& To,TArray<FVector>& Out)
{
    auto Build=[&](const FVector& End,TArray<FVector>& Result)
    {
    TArray<FVector> Stops;BuildReviewWaypoints(P,End,Stops);Result.Reset();FVector At=From;
    FCollisionQueryParams Query;Query.AddIgnoredActor(P);
    for(const FVector& Stop:Stops)
    {
        FHitResult Hit;
        if(!P->GetWorld()->SweepSingleByChannel(Hit,At,Stop,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(40),Query))Result.Add(Stop);
        else{TArray<FVector> Leg;if(!FindGridPath(P,At,Stop,Leg)){Result.Reset();return false;}Result.Append(Leg);}
        At=Stop;
    }
    return !Result.IsEmpty();
    };
    if(Build(To,Out))return true;
    // An interactable crate can block its center while remaining reachable from beside it.
    auto* Game=P->GetWorld()->GetAuthGameMode<AAbyssGameMode>();
    const auto* Site=Game?Game->Sites.FindByPredicate([&](const FAbyssSite& S){return S.Kind==FAbyssSite::LootCache&&S.Position.Equals(To,1.f);}):nullptr;
    if(!Site)return false;
    FCollisionQueryParams Q;Q.AddIgnoredActor(P);Q.AddIgnoredActor(Site->Visual);Q.AddIgnoredActor(Site->OpenedVisual);
    for(int32 I=0;I<8;++I)
    {
        FVector Stand=To+FRotator(0,I*45,0).Vector()*110;FHitResult Floor;
        if(!P->GetWorld()->LineTraceSingleByChannel(Floor,Stand+FVector(0,0,160),Stand-FVector(0,0,400),ECC_Pawn,Q)||Floor.ImpactNormal.Z<.65f)continue;
        Stand.Z=Floor.ImpactPoint.Z+70;
        if(FVector::DistSquared(Stand,To)>=FMath::Square(120.f)||P->GetWorld()->LineTraceTestByChannel(Stand,To,ECC_Visibility,Q))continue;
        if(Build(Stand,Out))return true;
    }
    return false;
}
// [AI] 끝

// Automated movement uses the same collision movement. No teleport, free parts or invulnerability.
// Perfect salvage timing and automatic goal knowledge make this an optimistic expert trial, not a human difficulty score.
void AAbyssGameMode::RunRouteReview(float Dt)
{
    static bool Started=false,Saved=false,Finished=false,NoGoals=false,Resumed=false;
    static int32 Goal=INDEX_NONE,LastStage=-1,Interactions=0;
    static float Clock=0,LastProgress=0,BestDistance=MAX_flt,NextAction=0,ChaseSeconds=0,LowestHP=100,Distance=0;
    static FVector Last=FVector::ZeroVector;
    static TArray<FVector> Waypoints;
    static TSet<int32> Skipped;static TMap<int32,int32> Replanned;
    static TArray<TSharedPtr<FJsonValue>> Events;
    auto* P=Cast<AAbyssDiver>(UGameplayStatics::GetPlayerPawn(this,0));if(!P||Finished)return;
    const FString Folder=FPaths::ProjectSavedDir()/TEXT("Automation/Review");
    auto Event=[&](const FString& Name)
    {
        auto O=MakeShared<FJsonObject>();O->SetStringField(TEXT("event"),Name);O->SetNumberField(TEXT("seconds"),Clock);
        O->SetStringField(TEXT("position"),P->GetActorLocation().ToString());O->SetNumberField(TEXT("oxygen"),Oxygen);
        O->SetNumberField(TEXT("health"),Health);O->SetNumberField(TEXT("repair_stage"),NextRepairStage());
        Events.Add(MakeShared<FJsonValueObject>(O));UE_LOG(LogTemp,Display,TEXT("ROUTE_EVENT %.1fs %s hp=%.0f oxygen=%.0f at=%s"),Clock,*Name,Health,Oxygen,*P->GetActorLocation().ToString());
        FScreenshotRequest::RequestScreenshot(Folder/FString::Printf(TEXT("Route_%02d.png"),Events.Num()),true,false);
    };
    if(!Started)
    {
        if(FParse::Param(FCommandLine::Get(),TEXT("AbyssRouteResume")))
        {
            if(!FAbyssSaveService::LoadRun(this)){UE_LOG(LogTemp,Error,TEXT("ROUTE_CHECK FAIL: resume save could not load"));FPlatformMisc::RequestExitWithStatus(false,1);return;}
            Resumed=true;Saved=true;
        }
        Started=true;bMenu=false;bPauseMenu=false;bHasStarted=true;bSmokeTest=false;Last=P->GetActorLocation();Event(Resumed?TEXT("normal_resource_saved_retry_started"):TEXT("normal_resource_trial_started"));
    }
    Clock+=Dt;ChaseSeconds+=bChasing?Dt:0;LowestHP=FMath::Min(LowestHP,Health);
    Distance+=FVector::Dist2D(Last,P->GetActorLocation());Last=P->GetActorLocation();
    if(bEnded || Clock>420 || NoGoals)
    {
        Finished=true;auto O=MakeShared<FJsonObject>();O->SetStringField(TEXT("result"),bEnded?(bWon?TEXT("won"):TEXT("died")):NoGoals?TEXT("automated_navigation_exhausted"):TEXT("time_limited_incomplete"));
        O->SetBoolField(TEXT("automated_optimistic_trial"),true);O->SetBoolField(TEXT("teleport_or_free_resources"),false);O->SetBoolField(TEXT("resumed_from_saved_run"),Resumed);
        O->SetNumberField(TEXT("seconds"),Clock);O->SetNumberField(TEXT("distance_m"),Distance/100);
        O->SetNumberField(TEXT("health"),Health);O->SetNumberField(TEXT("lowest_health"),LowestHP);
        O->SetNumberField(TEXT("oxygen"),Oxygen);O->SetNumberField(TEXT("battery_seconds"),BatteryRemaining);
        O->SetNumberField(TEXT("chase_seconds"),ChaseSeconds);O->SetNumberField(TEXT("repair_stage"),NextRepairStage());
        O->SetNumberField(TEXT("interactions"),Interactions);O->SetNumberField(TEXT("skipped_blocked_goals"),Skipped.Num());
        O->SetBoolField(TEXT("checkpoint_saved"),Saved);O->SetBoolField(TEXT("drone_recovered"),DroneSupport->State.bRecovered);
        O->SetArrayField(TEXT("events"),Events);FString Json;FJsonSerializer::Serialize(O,TJsonWriterFactory<TCHAR,TCondensedJsonPrintPolicy<TCHAR>>::Create(&Json));
        FFileHelper::SaveStringToFile(Json,*(Folder/TEXT("route-trial.json")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        UE_LOG(LogTemp,Display,TEXT("ROUTE_CHECK PASS: observed normal runtime; completion=%s stage=%d distance=%.0fm hp=%.0f chase=%.1fs"),bWon?TEXT("won"):bEnded?TEXT("died"):TEXT("incomplete"),NextRepairStage(),Distance/100,Health,ChaseSeconds);
        FPlatformMisc::RequestExitWithStatus(false,0);return;
    }
    if(Clock<2)return;
    bInventory=false;
    if(DroneSupport->bChoiceOpen)
    {
        if(!DroneSupport->State.Candidates.IsEmpty())DroneSupport->Choose(DroneSupport->State.Candidates[0]);
        Event(TEXT("drone_chosen"));Goal=INDEX_NONE;return;
    }
    if(EscapePhase>0)
    {
        if(EscapePhase==2 && EscapeInputClock>.16f)SteerEscape(EscapeLastSide==1?-1:1);
        return;
    }
    if(Oxygen<OxygenCapacity*.35f && Inventory[3]>0){UseOxygen();Event(TEXT("reserve_oxygen_used"));}
    if(BatteryRemaining<FlashlightDuration*.15f && bLight)ToggleFlashlight();
    if(SalvageSite!=INDEX_NONE)
    {
        if(SalvageTime/SalvageDuration>=SalvageTarget+SalvageWindow*.4f)SubmitSalvage();
        return;
    }
    if(RepairSite!=INDEX_NONE)return;
    if(NextRepairStage()!=LastStage){LastStage=NextRepairStage();Event(TEXT("repair_stage_changed"));Goal=INDEX_NONE;}
    if(Sites.IsValidIndex(Goal)&&Sites[Goal].bUsed){Event(TEXT("collected_")+Sites[Goal].Name);Goal=INDEX_NONE;}
    if(Goal==INDEX_NONE)
    {
        int32 Kind=NextRepairStage()<3 && Inventory[NextRepairStage()]<2 ? NextRepairStage() : 5+NextRepairStage();
        if(Kind>7)Kind=8;
        if(Sites.ContainsByPredicate([](const FAbyssSite& S){return S.Kind==FAbyssSite::Fins&&!S.bUsed;}))Kind=FAbyssSite::Fins;
        else if(!bHasWelder)Kind=FAbyssSite::Welder;
        float Best=MAX_flt;
        for(int32 I=0;I<Sites.Num();++I)
        {
            const auto& S=Sites[I];if(S.bUsed||Skipped.Contains(I))continue;
            if(S.Kind!=Kind && !(Kind<3&&S.Kind==FAbyssSite::LootCache&&S.CacheReward==Kind))continue;
            const float D=FVector::DistSquared2D(S.Position,P->GetActorLocation());if(D<Best){Best=D;Goal=I;}
        }
        if(Kind<FAbyssSite::Fins && !Saved && !Skipped.Contains(-2) && CheckpointMarker)Goal=-2;
        else if(Kind<FAbyssSite::Fins && !Skipped.Contains(-3) && Repaired[0] && !DroneSupport->State.bRecovered && DroneSupport->Wreck)Goal=-3;
        if(Goal==INDEX_NONE){NoGoals=true;Event(TEXT("no_remaining_automated_goals"));return;}
        Waypoints.Empty();BestDistance=MAX_flt;LastProgress=Clock;
        FVector Target=Goal==-2?CheckpointPosition:Goal==-3?DroneSupport->WreckPosition:Sites.IsValidIndex(Goal)?Sites[Goal].Position:P->GetActorLocation();
        if(!FindRoutePath(P,P->GetActorLocation(),Target,Waypoints))BuildReviewWaypoints(P,Target,Waypoints);
        Event(FString::Printf(TEXT("goal_%d"),Goal));
    }
    if(Waypoints.IsEmpty())return;
    const FVector Target=Waypoints[0];const float Gap=FVector::Dist2D(P->GetActorLocation(),Target);
    if(Gap<90 && Waypoints.Num()>1 && (Gap<1.f || ReviewSegmentClear(P,P->GetActorLocation(),Waypoints[1]))){Waypoints.RemoveAt(0);BestDistance=MAX_flt;LastProgress=Clock;return;}
    if(Gap+10<BestDistance){BestDistance=Gap;LastProgress=Clock;}
    if(Clock-LastProgress>15)
    {
        // Greedy steering is stuck: replan once with a collision-checked grid A* before calling the goal blocked.
        // "unreachable" means no walkable grid path exists (a map/placement defect candidate); "blocked_after_replan" is a steering limit.
        if(Replanned.FindOrAdd(Goal)<2)
        {
            ++Replanned[Goal];TArray<FVector> Path;
            if(FindRoutePath(P,P->GetActorLocation(),Waypoints.Last(),Path))
            {Waypoints=Path;BestDistance=MAX_flt;LastProgress=Clock;Event(FString::Printf(TEXT("navigation_replanned_goal_%d_points_%d"),Goal,Path.Num()));return;}
            Event(FString::Printf(TEXT("navigation_unreachable_goal_%d_gap_%.0f"),Goal,Gap));
        }
        else Event(FString::Printf(TEXT("navigation_blocked_after_replan_goal_%d_gap_%.0f"),Goal,Gap));
        Skipped.Add(Goal);if(Goal==-2)Saved=false;
        Goal=INDEX_NONE;return;
    }
    if(Gap<120 && Waypoints.Num()==1 && Clock>NextAction)
    {
        if(Goal==-2){Saved=SaveAtCheckpoint();if(Saved){Event(TEXT("checkpoint_saved"));Goal=INDEX_NONE;}}
        else if(Goal==-3){if(DroneSupport->TryRecover()){Event(TEXT("drone_recovered"));Goal=INDEX_NONE;}}
        else {Interact();++Interactions;}
        NextAction=Clock+.4f;
    }
    const FVector Direction=(Target-P->GetActorLocation()).GetSafeNormal2D();
    FCollisionQueryParams Q;Q.AddIgnoredActor(P);FHitResult Hit;
    FVector Move=Direction;
    for(float Angle:{0.f,40.f,-40.f,80.f,-80.f,120.f,-120.f})
    {
        const FVector Candidate=FRotator(0,Angle,0).RotateVector(Direction);
        if(!GetWorld()->SweepSingleByChannel(Hit,P->GetActorLocation(),P->GetActorLocation()+Candidate*100,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(36),Q)){Move=Candidate;break;}
    }
    if(Waypoints.Num()>1 || Gap>15)P->MoveDiver(Move*FMath::Min(Gap,SwimSpeed(false)*FMath::Min(Dt,.05f)));
}
// [AI] 끝
