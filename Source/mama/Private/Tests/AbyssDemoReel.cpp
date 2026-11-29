// 시연 영상용 자동 연출 촬영 (-AbyssDemoReel). 검수 전용: 일반 실행에서는 동작하지 않는다.
// 콘티(Claude 앱 "Escape Sea 중간 시연 영상 콘티")의 장면을 순서대로 연출하고 매 프레임을 PNG로 저장한다.
// 이동은 키 입력과 같은 경로(AAbyssDiver::DemoMove)이며 순간이동·공짜 부품은 쓰지 않는다. 몬스터 조우 장면만 가까운 몬스터를 앞으로 옮기고 피해를 끈다.
#include "Game/AbyssGameMode.h"
#include "Game/AbyssExperienceComponent.h"
#include "Characters/AbyssDiver.h"
#include "Player/AbyssController.h"
#include "UI/AbyssUIComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "UnrealClient.h"
#include "ShaderCompiler.h"

#include "AbyssReviewNavigation.h"

void AAbyssGameMode::RunDemoReel(float Dt)
{
    enum EStage{S_Menu,S_Tutorial,S_TopView,S_Orbiting,S_Gear,S_Inventory,S_Welder,S_City,S_Lobby,S_Monster,S_Flee,S_Salvage,S_Return,S_Repair,S_Done};
    static int32 Stage=S_Menu,Frame=0,Goal=INDEX_NONE,Replans=0;
    static float Clock=0,StageClock=0,LastProgress=0,Best=MAX_flt;
    static TArray<FVector> Waypoints;
    static TArray<FString> Marks,Positions;
    static int32 Room=INDEX_NONE;
    static float Done0=-1,EncounterSide=1;
    static TArray<FBox> Solids;
    // [AI: ChatGPT] 시작 - 촬영 시야 가림 처리
    static TArray<TWeakObjectPtr<UStaticMeshComponent>> CameraObstacles,CameraHidden;
    // [AI] 끝
    auto* P=Cast<AAbyssDiver>(UGameplayStatics::GetPlayerPawn(this,0));
    auto* PC=Cast<AAbyssController>(UGameplayStatics::GetPlayerController(this,0));
    if(P){P->DemoMove=FVector::ZeroVector;P->bDemoSprint=false;} // 이번 프레임에 Travel이 다시 정한다
    if(!P||!PC||Stage==S_Done)return;
    const FString Folder=FPaths::ProjectSavedDir()/TEXT("Automation/Review/Demo");
    static float Warm=0;
    if(Frame==0 && Warm<90.f && GShaderCompilingManager && GShaderCompilingManager->GetNumRemainingJobs()>0){Warm+=Dt;return;}
    // 연출용: 예비 산소통을 쓰고, 그래도 20% 아래로는 내려가지 않게 한다(시연 중 사망 방지).
    if(!bMenu && Oxygen<OxygenCapacity*.4f && Inventory[3]>0)UseOxygen();
    if(!bMenu)Oxygen=FMath::Max(Oxygen,OxygenCapacity*.2f);
    // [AI: ChatGPT] 시작 - 촬영 카메라의 벽 관통 방지
    if(Frame==0)
    {
        IFileManager::Get().MakeDirectory(*(Folder/TEXT("frames")),true);
        // Visual cutaways below handle decorative shells without pulling the camera into the diver.
        P->CameraBoom->bDoCollisionTest=false;
        P->CameraBoom->ProbeChannel=ECC_Visibility;
        P->CameraBoom->ProbeSize=18.f;
        for(TActorIterator<AActor> It(GetWorld());It;++It)
        {
            if(It->IsHidden())continue;
            TArray<UStaticMeshComponent*> Meshes;It->GetComponents(Meshes);
            for(auto* C:Meshes)if(C->IsVisible() && C->Bounds.SphereRadius>250 && C->Bounds.SphereRadius<20000)CameraObstacles.Add(C);
        }
    }
    // [AI] 끝
    FScreenshotRequest::RequestScreenshot(Folder/FString::Printf(TEXT("frames/%05d.png"),Frame),true,false);
    if(Frame%30==0)Positions.Add(FString::Printf(TEXT("[%d,%.0f,%.0f]"),Frame,P->GetActorLocation().X,P->GetActorLocation().Y));
    ++Frame;Clock+=Dt;StageClock+=Dt;
    static float InteractFail=0;
    static bool bAllowHit=false;static float HitAt=-1;static TWeakObjectPtr<AActor> EncounterEnemy;
    if(!bAllowHit)DamageCooldown=FMath::Max(DamageCooldown,10.f); // 연출용: 조우 피격 장면 외에는 피격·사망 방지
    auto Enter=[&](int32 Next,const TCHAR* Name){Stage=Next;StageClock=0;Marks.Add(FString::Printf(TEXT("{\"name\":\"%s\",\"frame\":%d}"),Name,Frame));UE_LOG(LogTemp,Display,TEXT("DEMO_STAGE %s frame=%d t=%.1f"),Name,Frame,Clock);};
    if(Frame==1)Marks.Add(TEXT("{\"name\":\"menu\",\"frame\":0}"));
    // [AI: ChatGPT] 시작 - 촬영 카메라·충돌 경로 및 코너 통과
    // 부드러운 카메라: 목표 각도로 천천히 보간한다(마우스를 조금씩 나눠 움직이는 효과).
    auto Camera=[&](float Pitch,float Yaw,float Arm,float Speed=1.6f)
    {
        P->ViewPitch=FMath::FInterpTo(P->ViewPitch,Pitch,Dt,Speed);
        P->ViewYaw=FRotator::NormalizeAxis(P->ViewYaw+FMath::FindDeltaAngleDegrees(P->ViewYaw,Yaw)*FMath::Clamp(Dt*Speed*.6f,0.f,1.f));
        P->CameraBoom->TargetArmLength=FMath::FInterpTo(P->CameraBoom->TargetArmLength,Arm,Dt,Speed);
        P->Orbit(0);
        // Decorative building shells may have no query collision: cut away only the visual blocker.
        for(auto C:CameraHidden)if(C.IsValid())C->SetVisibility(true);
        CameraHidden.Reset();
        const FVector Focus=P->GetActorLocation()+P->CameraBoom->TargetOffset;
        const FVector Eye=Focus-P->CameraBoom->GetForwardVector()*P->CameraBoom->TargetArmLength;
        for(auto C:CameraObstacles)if(C.IsValid() && C->IsVisible())
        {
            const FBox Bounds=C->Bounds.GetBox();
            if(Bounds.Max.Z>Focus.Z+40 && FMath::LineBoxIntersection(Bounds,Focus,Eye,Eye-Focus))
            {C->SetVisibility(false);CameraHidden.Add(C);}
        }
    };
    auto SetGoal=[&](const FVector& Target)
    {
        const bool Found=FindRoutePath(P,P->GetActorLocation(),Target,Waypoints);
        if(!Found)BuildReviewWaypoints(P,Target,Waypoints);
        UE_LOG(LogTemp,Display,TEXT("DEMO_PLAN clear=%d points=%d from=%s to=%s"),Found,Waypoints.Num(),*P->GetActorLocation().ToString(),*Target.ToString());
        Best=MAX_flt;LastProgress=Clock;Replans=0;
    };
    // 실제 충돌 이동으로 목표까지. true = 도착(2D 110cm 이내).
    auto Travel=[&](bool bSprint)->bool
    {
        // Consume reached points without inserting an idle-animation frame between movement segments.
        while(!Waypoints.IsEmpty())
        {
            const float Distance=FVector::Dist2D(P->GetActorLocation(),Waypoints[0]);
            const bool Reached=Waypoints.Num()==1 ? Distance<110.f : Distance<90.f && (Distance<1.f || ReviewSegmentClear(P,P->GetActorLocation(),Waypoints[1]));
            if(!Reached)break;
            Waypoints.RemoveAt(0);Best=MAX_flt;LastProgress=Clock;
        }
        if(Waypoints.IsEmpty())return true;
        const FVector Target=Waypoints[0];const float Gap=FVector::Dist2D(P->GetActorLocation(),Target);
        if(Frame%120==0)UE_LOG(LogTemp,Display,TEXT("DEMO_NAV goal=%d gap=%.0f at=%s next=%s"),Goal,Gap,*P->GetActorLocation().ToString(),*Target.ToString());
        if(Gap+10<Best){Best=Gap;LastProgress=Clock;}
        if(Clock-LastProgress>4 && Replans<3)
        {
            ++Replans;TArray<FVector> Path;
            if(FindRoutePath(P,P->GetActorLocation(),Waypoints.Last(),Path))Waypoints=Path;
            Best=MAX_flt;LastProgress=Clock;
            return false; // A replan may invalidate the old target reference.
        }
        const FVector Dir=(Target-P->GetActorLocation()).GetSafeNormal2D();
        FCollisionQueryParams Q;Q.AddIgnoredActor(P);FHitResult Hit;FVector Move=Dir;
        for(float Angle:{0.f,40.f,-40.f,80.f,-80.f,120.f,-120.f})
        {
            const FVector C=FRotator(0,Angle,0).RotateVector(Dir);
            if(!GetWorld()->SweepSingleByChannel(Hit,P->GetActorLocation(),P->GetActorLocation()+C*100,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(36),Q)){Move=C;break;}
        }
        // 키 입력과 같은 경로: 이동·회전·수영/질주 애니메이션은 잠수부 Tick이 처리한다.
        P->DemoMove=Move*Gap;P->bDemoSprint=bSprint;
        return false;
    };
    // [AI] 끝
    auto Heading=[&](){return Waypoints.IsEmpty()?P->ViewYaw:(Waypoints[0]-P->GetActorLocation()).Rotation().Yaw;};
    auto Nearest=[&](TFunctionRef<bool(const FAbyssSite&)> Match)
    {
        int32 Pick=INDEX_NONE;float D=MAX_flt;
        for(int32 I=0;I<Sites.Num();++I)if(!Sites[I].bUsed && Match(Sites[I])){const float S=FVector::DistSquared2D(Sites[I].Position,P->GetActorLocation());if(S<D){D=S;Pick=I;}}
        return Pick;
    };
    auto Finish=[&]()
    {
        for(auto C:CameraHidden)if(C.IsValid())C->SetVisibility(true);
        CameraHidden.Reset();
        Enter(S_Done,TEXT("end"));
        FFileHelper::SaveStringToFile(TEXT("[")+FString::Join(Marks,TEXT(","))+TEXT("]"),*(Folder/TEXT("marks.json")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        FFileHelper::SaveStringToFile(TEXT("[")+FString::Join(Positions,TEXT(","))+TEXT("]"),*(Folder/TEXT("positions.json")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        UE_LOG(LogTemp,Display,TEXT("DEMO_REEL %s frames=%d seconds=%.1f stage0=%d"),Repaired[0]?TEXT("PASS"):TEXT("INCOMPLETE"),Frame,Clock,Repaired[0]);
        FPlatformMisc::RequestExitWithStatus(false,Repaired[0]?0:1);
    };
    if(Clock>420){UE_LOG(LogTemp,Warning,TEXT("DEMO_REEL time limit at stage %d"),Stage);Finish();return;}

    switch(Stage)
    {
    case S_Menu:
        if(StageClock<3.f)return;
        if(P->bAngledView)P->ToggleView();
        bLight=false;
        if(PC->GameUI)PC->GameUI->HandleAction(TEXT("new"));else{bMenu=false;bHasStarted=true;}
        Experience->SetTutorial(true,true);
        Enter(S_Tutorial,TEXT("tutorial"));break;
    case S_Tutorial:
        if(StageClock>2.f){Experience->SetTutorial(false);Enter(S_TopView,TEXT("topview"));}
        break;
    case S_TopView:
        if(StageClock>1.5f){P->ToggleView();P->ViewPitch=-70;Enter(S_Orbiting,TEXT("orbit"));}
        break;
    case S_Orbiting:
        P->ViewPitch=FMath::FInterpTo(P->ViewPitch,-40.f,Dt,1.2f);
        P->ViewYaw=FRotator::NormalizeAxis(P->ViewYaw+Dt*36.f);P->Orbit(0);
        if(StageClock>10.f){Goal=Nearest([](const FAbyssSite& S){return S.Kind==FAbyssSite::Fins;});if(Goal!=INDEX_NONE)SetGoal(Sites[Goal].Position);Enter(S_Gear,TEXT("gear"));}
        break;
    case S_Gear:
        Camera(-45,Heading(),1800);
        if(Goal==INDEX_NONE||Travel(false)||StageClock>20){if(Goal!=INDEX_NONE)Interact();Enter(S_Inventory,TEXT("inventory"));}
        break;
    case S_Inventory:
        if(StageClock>.8f && StageClock<2.6f)bInventory=true;
        if(StageClock>2.6f){bInventory=false;Goal=Nearest([](const FAbyssSite& S){return S.Kind==FAbyssSite::Welder;});if(Goal!=INDEX_NONE)SetGoal(Sites[Goal].Position);Enter(S_Welder,TEXT("welder"));}
        break;
    case S_Welder:
        Camera(-45,Heading(),1800);
        if(Goal==INDEX_NONE||Travel(false)||StageClock>25)
        {
            if(Goal!=INDEX_NONE)Interact();
            float D=MAX_flt;
            if(Solids.IsEmpty())for(TActorIterator<AActor> It(GetWorld());It;++It)
            {
                TArray<UStaticMeshComponent*> Meshes;It->GetComponents(Meshes);
                for(const auto* C:Meshes)if(C->IsVisible() && !It->IsHidden() && C->Bounds.SphereRadius<20000)Solids.Add(C->Bounds.GetBox());
            }
            for(int32 R=0;R<CityInteriors.Num();++R)
            {
                const auto& Rm=CityInteriors[R];const float S=FVector::DistSquared2D(Rm.Entrance,P->GetActorLocation());
                if(Rm.bRefuge || S>=D || S<FMath::Square(1500.f))continue;
                // 조우 장면 카메라(입구 바깥 7m에서 외벽을 따라 12m, 높이 14.5m)가 어떤 건물 경계에도 들어가지 않는 쪽을 고른다.
                const FVector Out=(Rm.Entrance-Rm.Center).GetSafeNormal2D(),Side(-Out.Y,Out.X,0);
                for(const float Sign:{1.f,-1.f})
                {
                    const FVector Cam=Rm.Entrance+Out*700-Side*Sign*1220+FVector(0,0,1455);
                    if(!Solids.ContainsByPredicate([&](const FBox& B){return B.IsInside(Cam);})){D=S;Room=R;EncounterSide=Sign;break;}
                }
            }
            UE_LOG(LogTemp,Display,TEXT("DEMO_ROOM %d side=%.0f"),Room,EncounterSide);
            if(Room!=INDEX_NONE)
            {
                const auto& Rm=CityInteriors[Room];const FVector Out=(Rm.Entrance-Rm.Center).GetSafeNormal2D();
                SetGoal(Rm.Entrance+Out*250);Waypoints.Add(Rm.Entrance-Out*200);Waypoints.Add(FVector(Rm.Center.X,Rm.Center.Y,P->GetActorLocation().Z));
            }
            Enter(S_City,TEXT("city"));
        }
        break;
    case S_City:
        Camera(-28,Heading(),1500,1.2f);
        if(StageClock>1.f && !bLight)ToggleFlashlight();
        if(Room==INDEX_NONE||Travel(true)||StageClock>40){Enter(S_Lobby,TEXT("lobby"));}
        break;
    case S_Lobby:
        Camera(-35,P->ViewYaw+20,1500,1.f);
        if(StageClock>3.f)
        {
            // 조우 연출: 가장 가까운 몬스터를 실내 입구 바깥 18m 지점으로 옮긴다.
            AActor* Enemy=Hunter;float D=MAX_flt;
            for(const auto& H:ExtraHunters)if(H.Actor){const float S=FVector::DistSquared2D(H.Actor->GetActorLocation(),P->GetActorLocation());if(S<D){D=S;Enemy=H.Actor;}}
            if(Room!=INDEX_NONE)
            {
                const auto& Rm=CityInteriors[Room];const FVector Out=(Rm.Entrance-Rm.Center).GetSafeNormal2D();
                SetGoal(Rm.Entrance-Out*150);Waypoints.Add(Rm.Entrance+Out*700);
                // 카메라가 외벽을 따라 바라보는 방향(Along)으로 잠수부 도착점에서 9m 앞에 둔다 → 잠수부·몬스터가 한 화면에 들어온다.
                const FVector Along=FRotator(0,90*EncounterSide,0).RotateVector(Out);
                if(Enemy){const FVector At=Rm.Entrance+Out*700+Along*900;Enemy->SetActorLocation(FVector(At.X,At.Y,Enemy->GetActorLocation().Z));EncounterEnemy=Enemy;}
                UE_LOG(LogTemp,Display,TEXT("DEMO_ENEMY %s at=%s"),*GetNameSafe(Enemy),Enemy?*Enemy->GetActorLocation().ToString():TEXT("-"));
            }
            Enter(S_Monster,TEXT("monster"));
        }
        break;
    case S_Monster:
        // 피격 장면: 입구 밖에 도착하면 피해를 허용해 몬스터의 실제 공격을 받는다. 5초 안에 안 맞으면 한 번 연출로 맞힌다.
        if(Waypoints.IsEmpty() && HitAt<0)
        {
            bAllowHit=true;if(StageClock>.1f && DamageCooldown>2.f)DamageCooldown=0;
            static float Wait=0;Wait+=Dt;
            const float H0=Health;
            if(Wait>5.f){DamageDiver(15.f);}
            if(HurtFeedbackRemaining>0 || Health<H0)
            {HitAt=StageClock;bAllowHit=false;Marks.Add(FString::Printf(TEXT("{\"name\":\"hit\",\"frame\":%d}"),Frame));UE_LOG(LogTemp,Display,TEXT("DEMO_HIT health=%.0f natural=%d"),Health,Wait<=5.f);}
        }
        if(HitAt>=0 && StageClock-HitAt>.6f)
        {
            bAllowHit=false;
            if(Room!=INDEX_NONE){const auto& Rm=CityInteriors[Room];const FVector Out=(Rm.Entrance-Rm.Center).GetSafeNormal2D();SetGoal(Rm.Entrance-Out*200);Waypoints.Add(FVector(Rm.Center.X,Rm.Center.Y,P->GetActorLocation().Z));}
            Enter(S_Flee,TEXT("flee"));break;
        }
        Camera(-50,Room!=INDEX_NONE?FRotator(0,(CityInteriors[Room].Entrance-CityInteriors[Room].Center).Rotation().Yaw+90*EncounterSide,0).Yaw:Heading(),1900,1.4f);
        if(HitAt<0)Travel(false);
        if(StageClock>16.f)
        {
            bAllowHit=false;UE_LOG(LogTemp,Warning,TEXT("DEMO_HIT missing"));
            if(Room!=INDEX_NONE){const auto& Rm=CityInteriors[Room];const FVector Out=(Rm.Entrance-Rm.Center).GetSafeNormal2D();SetGoal(Rm.Entrance-Out*200);Waypoints.Add(FVector(Rm.Center.X,Rm.Center.Y,P->GetActorLocation().Z));}
            Enter(S_Flee,TEXT("flee"));
        }
        break;
    case S_Flee:
        Camera(-50,Room!=INDEX_NONE?FRotator(0,(CityInteriors[Room].Entrance-CityInteriors[Room].Center).Rotation().Yaw+90*EncounterSide,0).Yaw:Heading(),1900,1.4f);
        if((Travel(true)&&StageClock>5.f)||StageClock>12.f)
        {
            Goal=INDEX_NONE;Enter(S_Salvage,TEXT("salvage"));
        }
        break;
    case S_Salvage:
        if(SalvageSite!=INDEX_NONE)
        {
            Camera(-45,P->ViewYaw,1500);
            if(SalvageTime/SalvageDuration>=SalvageTarget+SalvageWindow*.4f){SubmitSalvage();Marks.Add(FString::Printf(TEXT("{\"name\":\"qte\",\"frame\":%d}"),Frame));}
            break;
        }
        if(Inventory[0]>=2)
        {
            Goal=Nearest([](const FAbyssSite& S){return S.Kind==5;});
            if(Goal!=INDEX_NONE)
            {
                SetGoal(Sites[Goal].Position);
            }
            Enter(S_Return,TEXT("return"));break;
        }
        if(Goal==INDEX_NONE || Sites[Goal].bUsed)
        {
            // 높은 부두처럼 다른 층(1.5m 이상 차이)에 있는 목표는 수평 거리로만 '도착'해 상호작용이 안 되므로 제외한다.
            const float Z=P->GetActorLocation().Z;
            Goal=Nearest([Z](const FAbyssSite& S){return (S.Kind==0||(S.Kind==FAbyssSite::LootCache&&S.CacheReward==0)) && FMath::Abs(S.Position.Z+70-Z)<150;});
            if(Goal==INDEX_NONE){Finish();return;}
            SetGoal(Sites[Goal].Position);StageClock=0;InteractFail=0;
        }
        Camera(-40,Heading(),1800,1.f);
        if(Travel(true))
        {
            Interact();
            // 도착했는데 회수가 시작되지 않으면(높이·벽 너머 등) 3초 뒤 다음 목표로.
            if(SalvageSite==INDEX_NONE && !Sites[Goal].bUsed && (InteractFail+=Dt)>3.f){UE_LOG(LogTemp,Warning,TEXT("DEMO_SKIP goal=%d interact_failed"),Goal);Sites[Goal].bUsed=true;Goal=INDEX_NONE;}
        }
        else if(Clock-LastProgress>25||StageClock>120){UE_LOG(LogTemp,Warning,TEXT("DEMO_SKIP goal=%d"),Goal);Sites[Goal].bUsed=true;Goal=INDEX_NONE;} // 25초 진척 없으면 다음 목표
        break;
    case S_Return:
        Camera(-40,Heading(),1800,1.f);
        if(Goal==INDEX_NONE){Finish();return;}
        if(Travel(true)||StageClock>150){Interact();Enter(S_Repair,TEXT("repair"));}
        break;
    case S_Repair:
        Camera(-38,P->ViewYaw+12,2000,.8f);
        if(RepairSite==INDEX_NONE && !Repaired[0] && StageClock<1.f)Interact();
        if(Repaired[0]&&Done0<0)Done0=StageClock;if((Done0>=0&&StageClock-Done0>3.f)||StageClock>14.f)Finish();
        break;
    default:break;
    }
}
