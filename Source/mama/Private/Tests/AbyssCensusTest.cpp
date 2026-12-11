// [AI: ChatGPT] 시작 - 분류별 전수 검수 기록
#include "Game/AbyssGameMode.h"
#include "Characters/AbyssDiver.h"
#include "Drone/AbyssDroneComponent.h"
#include "World/AbyssExplorationComponent.h"
#include "Player/AbyssController.h"
#include "UI/AbyssUIComponent.h"
#include "Framework/Application/SlateApplication.h"
#include "Animation/AnimSequence.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "UObject/UObjectIterator.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "UnrealClient.h"
#include "ShaderCompiler.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

// This is an isolated visual fixture tour, not a no-cheat player completion or difficulty trial.
void AAbyssGameMode::RunCensusCheck(float Dt)
{
    struct FShot { FString Name; FVector Position; float Distance; float Yaw; FName Action; TWeakObjectPtr<USkeletalMeshComponent> Subject; float Pitch=-45.f; };
    static TArray<FShot> Shots;
    static TWeakObjectPtr<ACameraActor> Camera;
    static TWeakObjectPtr<AActor> StunTarget;
    static int32 Index=0,Failures=0;
    static int32 EscapeStep=0;
    static float Clock=0;
    static float Warmup=0;
    static bool Started=false,Captured=false;
    auto* P=Cast<AAbyssDiver>(UGameplayStatics::GetPlayerPawn(this,0));
    auto* PC=UGameplayStatics::GetPlayerController(this,0);
    if(!P||!PC)return;
    if(FParse::Param(FCommandLine::Get(),TEXT("AbyssFPFilm")))
    {
        // 마지막 FP_Pickup은 정비소 문 열기(게임과 같이 ToggleBayDoor 뒤 재생).
        static const FName Clips[]={TEXT("FP_Pickup"),TEXT("FP_Pickup"),TEXT("FP_LightToggle"),TEXT("FP_OpenChest"),TEXT("FP_OpenSafe"),TEXT("FP_Repair"),TEXT("FP_Pickup")};
        static float LampForwardMin=1.f;
        static TArray<TSharedPtr<FJsonValue>> Frames;
        static float Time=0.f,NextFrame=0.f,Duration=0.f;
        static int32 Phase=0,Gear=INDEX_NONE,Pickups=0,HeldGear=0;
        const FString Folder=FPaths::ProjectSavedDir()/TEXT("Automation/Review/FirstPersonFilm");
        DamageCooldown=10000;
        Oxygen=OxygenCapacity;
        if(!Started)
        {
            Started=true;
            bSmokeTest=false;bMenu=false;bHasStarted=true;bLight=true;BatteryRemaining=FlashlightDuration;
            PC->SetViewTarget(P);
            IFileManager::Get().MakeDirectory(*Folder,true);
            Failures+=P->FPArms->GetBoneIndex(TEXT("index_03_l"))==INDEX_NONE;
        }
        if(Warmup<2.f || (Warmup<120.f && GShaderCompilingManager && GShaderCompilingManager->GetNumRemainingJobs()>0)){Warmup+=Dt;return;}
        if(Phase==UE_ARRAY_COUNT(Clips))
        {
            Failures+=HeldGear!=3;
            // 상호작용 물건 위 막대(눕힌 이름표·바닥 원판)는 그리지 않는다.
            int32 Bars=0;
            for(const FAbyssSite& S:Sites)
                for(const AActor* Marker:{S.LabelVisual.Get(),S.GroundFX.Get()})
                    if(Marker&&Marker->GetRootComponent()&&Marker->GetRootComponent()->ShouldRender())++Bars;
            UE_LOG(LogTemp,Display,TEXT("FP_SITE_BARS rendered=%d"),Bars);
            Failures+=Bars;
            auto Result=MakeShared<FJsonObject>();
            Result->SetNumberField(TEXT("site_bars"),Bars);
            Result->SetNumberField(TEXT("failures"),Failures);
            Result->SetNumberField(TEXT("gear_pickups"),Pickups);
            Result->SetNumberField(TEXT("clips"),Phase);
            Result->SetNumberField(TEXT("lamp_forward_min"),LampForwardMin);
            Result->SetArrayField(TEXT("film_frames"),Frames);
            FString Json;
            FJsonSerializer::Serialize(Result,TJsonWriterFactory<TCHAR,TCondensedJsonPrintPolicy<TCHAR>>::Create(&Json));
            const bool Saved=FFileHelper::SaveStringToFile(Json,*(Folder/TEXT("runtime.json")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
            UE_LOG(LogTemp,Display,TEXT("FP_FILM_CHECK %s pickups=%d clips=%d frames=%d"),Saved&&!Failures?TEXT("PASS"):TEXT("FAIL"),Pickups,Phase,Frames.Num());
            FPlatformMisc::RequestExitWithStatus(false,Saved&&!Failures?0:1);
            return;
        }
        if(Clock==0.f)
        {
            UAnimSequence* Clip=P->FPClips.FindRef(Clips[Phase]);
            Duration=Clip?Clip->GetPlayLength():0.f;
            Failures+=!Clip;
            if(Phase<2)
            {
                const int32 Kind=Phase==0?FAbyssSite::Fins:FAbyssSite::Welder;
                Gear=Sites.IndexOfByPredicate([Kind](const FAbyssSite& S){return S.Kind==Kind&&!S.bUsed;});
                if(Sites.IsValidIndex(Gear))
                {
                    const FVector At=Sites[Gear].Position;
                    P->SetActorLocation(At+FVector(171,-17,38));
                    Failures+=InteractionTarget()==Gear;
                    P->SetActorLocation(At+FVector(145,-17,38));
                    const FRotator View=(At-(P->GetActorLocation()+FVector(0,0,70))).Rotation();
                    P->ViewYaw=View.Yaw;P->EyePitch=View.Pitch;P->Orbit(0);
                    if(InteractionTarget()==Gear)
                    {
                        Interact();
                        Pickups+=Sites[Gear].bUsed;
                        Failures+=!Sites[Gear].bUsed;
                    }
                    else ++Failures;
                }
                else ++Failures;
            }
            else
            {
                P->ViewYaw=180.f;P->EyePitch=-12.f;P->Orbit(0);
                if(Phase==6)ToggleBayDoor(0);
                P->PlayFirstPerson(Clips[Phase]);
            }
            Failures+=P->FPAction!=Clips[Phase];
            NextFrame=0.f;
        }
        if(Clock>=.05f && Clock<Duration && Clock>=NextFrame)
        {
            Failures+=!P->FPArms->IsVisible()||!P->bFPLampGripped;
            // 손전등 헤드(+X)는 플레이어 반대쪽, 즉 카메라 앞을 향해야 한다.
            const float LampForward=P->Camera->GetComponentTransform().InverseTransformVectorNoScale(P->FPLamp->GetForwardVector()).X;
            LampForwardMin=FMath::Min(LampForwardMin,LampForward);
            if(LampForward<.3f){UE_LOG(LogTemp,Error,TEXT("FP_LAMP_BACKWARD %s forward=%.2f"),*Clips[Phase].ToString(),LampForward);++Failures;}
            if(Phase<2 && P->FPPickup->IsVisible() && Sites.IsValidIndex(Gear) && Sites[Gear].Visual && Sites[Gear].Visual->IsHidden())
                HeldGear|=1<<Phase;
            const FString File=FString::Printf(TEXT("%02d_%03d_%s.png"),Phase+1,Frames.Num(),*Clips[Phase].ToString());
            FScreenshotRequest::RequestScreenshot(Folder/File,true,false);
            auto Row=MakeShared<FJsonObject>();
            Row->SetStringField(TEXT("file"),File);
            Row->SetNumberField(TEXT("phase"),Phase+1);
            Row->SetNumberField(TEXT("time"),Time);
            Row->SetNumberField(TEXT("lamp_forward"),LampForward);
            Frames.Add(MakeShared<FJsonValueObject>(Row));
            NextFrame=Clock+.075f;
        }
        Clock+=Dt;Time+=Dt;
        if(Clock>Duration+.20f){++Phase;Clock=0.f;}
        return;
    }
    static const bool LayoutOnly=FParse::Param(FCommandLine::Get(),TEXT("AbyssStreetLayoutReview"));
    static const bool BayOnly=FParse::Param(FCommandLine::Get(),TEXT("AbyssBayLightReview"));
    static const bool PropsOnly=FParse::Param(FCommandLine::Get(),TEXT("AbyssPropsReview"));
    const FString Folder=FPaths::ProjectSavedDir()/(PropsOnly?TEXT("Automation/Review/Props20261209/Views"):BayOnly?TEXT("Automation/Review/BayLighting/Views"):LayoutOnly?TEXT("Automation/Review/StreetLayout/Views"):TEXT("Automation/Review/Census"));
    if(!Started)
    {
        Started=true;bSmokeTest=false;bMenu=false;bHasStarted=true;
        DamageCooldown=10000;Oxygen=OxygenCapacity;BatteryRemaining=FlashlightDuration;
        IFileManager::Get().MakeDirectory(*Folder,true);
        TArray<TSharedPtr<FJsonValue>> Objects,Rooms,SiteRows;
        TSet<USkeletalMesh*> Kinds;
        int32 StaticCount=0,SkeletalCount=0,MissingMaterials=0;
        for(TActorIterator<AActor> It(GetWorld());It;++It)
        {
            TArray<UMeshComponent*> Meshes;It->GetComponents(Meshes);
            for(auto* Mesh:Meshes)
            {
                FString Asset;
                if(auto* S=Cast<UStaticMeshComponent>(Mesh);S && S->GetStaticMesh()){Asset=S->GetStaticMesh()->GetPathName();++StaticCount;}
                if(auto* S=Cast<USkeletalMeshComponent>(Mesh);S && S->GetSkeletalMeshAsset())
                {
                    auto* Skin=S->GetSkeletalMeshAsset();Asset=Skin->GetPathName();++SkeletalCount;
                    if(!Kinds.Contains(Skin))
                    {
                        Kinds.Add(Skin);
                        for(float Yaw:{0.f,120.f})Shots.Add({TEXT("creature_")+Skin->GetName(),S->Bounds.Origin,FMath::Clamp(float(S->Bounds.SphereRadius)*3,600.f,4000.f),Yaw,NAME_None,S});
                    }
                    if(!Skin->GetSkeleton())++Failures;
                }
                if(Asset.IsEmpty())continue;
                auto O=MakeShared<FJsonObject>();O->SetStringField(TEXT("actor"),It->GetActorNameOrLabel());
                O->SetStringField(TEXT("component"),Mesh->GetName());O->SetStringField(TEXT("asset"),Asset);
                O->SetStringField(TEXT("position"),Mesh->GetComponentLocation().ToString());
                O->SetStringField(TEXT("scale"),Mesh->GetComponentScale().ToString());
                O->SetBoolField(TEXT("hidden"),It->IsHidden()||!Mesh->IsVisible());
                O->SetNumberField(TEXT("collision"),int32(Mesh->GetCollisionEnabled()));
                TArray<TSharedPtr<FJsonValue>> Materials;
                for(int32 I=0;I<Mesh->GetNumMaterials();++I)
                {
                    auto* Mat=Mesh->GetMaterial(I);MissingMaterials+=!Mat;
                    Materials.Add(MakeShared<FJsonValueString>(Mat?Mat->GetPathName():TEXT("MISSING")));
                }
                O->SetArrayField(TEXT("materials"),Materials);Objects.Add(MakeShared<FJsonValueObject>(O));
                if(Mesh->GetComponentTransform().ContainsNaN() || Mesh->Bounds.Origin.ContainsNaN())++Failures;
            }
        }
        Failures+=MissingMaterials;
        if(LayoutOnly)Shots.Reset();
        // ST-063 정비소 둘레의 열린 곳(정문·옆 통로)을 실제 충돌로 측정해 기록한다.
        if(BayOnly)for(TActorIterator<AActor> It(GetWorld());It;++It)if(It->ActorHasTag(TEXT("AbyssInterior_RepairBay"))&&It->ActorHasTag(TEXT("AbyssInteriorWall"))&&!It->ActorHasTag(TEXT("EscapeSeaBayDoor")))
        {
            FVector C,E;It->GetActorBounds(false,C,E);FCollisionQueryParams Q;Q.AddIgnoredActor(P);
            const struct{const TCHAR* Name;FVector Along,Out;}Sides[]={{TEXT("south"),FVector(1,0,0),FVector(0,-1,0)},{TEXT("north"),FVector(1,0,0),FVector(0,1,0)},{TEXT("west"),FVector(0,1,0),FVector(-1,0,0)},{TEXT("east"),FVector(0,1,0),FVector(1,0,0)}};
            for(int32 Pass=0;Pass<2;++Pass)
            {
            // 0: 시작 상태(문 닫힘) · 1: 문을 모두 연 상태. 측정 뒤 다시 닫는다.
            for(int32 D=0;D<BayDoors.Num();++D){BayDoors[D].bClosed=Pass==0;BayDoors[D].Alpha=Pass==0?1.f:0.f;PoseBayDoor(D);}
            int32 OpenRuns=0;
            for(const auto& S:Sides)for(float Z:{90.f,250.f})
            {
                const float Len=S.Along.X?E.X:E.Y,Depth=S.Out.Y?E.Y:E.X;FString Runs;float Start=-1e9,Last=-1e9;
                for(float K=-Len+40;K<=Len-40+1;K+=40)
                {
                    const FVector Base=FVector(C.X,C.Y,C.Z-E.Z+Z)+S.Along*K;
                    const bool Open=!GetWorld()->SweepTestByChannel(Base+S.Out*(Depth+300),Base+S.Out*(Depth-300),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(30),Q);
                    if(Open){if(Start<-1e8)Start=K;Last=K;}
                    if((!Open||K+40>Len-40+1)&&Start>-1e8){const FVector A=FVector(C.X,C.Y,0)+S.Along*Start+S.Out*Depth,B=FVector(C.X,C.Y,0)+S.Along*Last+S.Out*Depth;Runs+=FString::Printf(TEXT(" (%.0f,%.0f)->(%.0f,%.0f) w%.0f"),A.X,A.Y,B.X,B.Y,Last-Start+40);Start=-1e9;}
                }
                OpenRuns+=!Runs.IsEmpty();
                UE_LOG(LogTemp,Display,TEXT("BAY_GAP %s %s z%.0f:%s"),Pass?TEXT("open"):TEXT("closed"),S.Name,Z,*Runs);
            }
            if(Pass==0&&(BayDoors.Num()!=2||OpenRuns)){++Failures;UE_LOG(LogTemp,Error,TEXT("BAY_DOOR_CHECK FAIL closed doors leave %d open runs (doors=%d)"),OpenRuns,BayDoors.Num());}
            if(Pass==1&&OpenRuns<4){++Failures;UE_LOG(LogTemp,Error,TEXT("BAY_DOOR_CHECK FAIL opened doors leave only %d open runs"),OpenRuns);}
            }
            for(int32 D=0;D<BayDoors.Num();++D){BayDoors[D].bClosed=true;BayDoors[D].Alpha=1.f;PoseBayDoor(D);}
        }
        for(int32 R=0;R<CityInteriors.Num();++R)
        {
            const auto& Room=CityInteriors[R];int32 Contents=0;
            for(const auto& Site:Sites)
                Contents+=FMath::Abs(Site.Position.X-Room.Center.X)<Room.Extent.X && FMath::Abs(Site.Position.Y-Room.Center.Y)<Room.Extent.Y;
            auto O=MakeShared<FJsonObject>();O->SetNumberField(TEXT("index"),R);O->SetStringField(TEXT("roof"),GetNameSafe(Room.Roof));
            O->SetStringField(TEXT("center"),Room.Center.ToString());O->SetStringField(TEXT("extent"),Room.Extent.ToString());
            O->SetStringField(TEXT("entrance"),Room.Entrance.ToString());O->SetNumberField(TEXT("interaction_count_2d"),Contents);
            O->SetBoolField(TEXT("refuge"),Room.bRefuge);Rooms.Add(MakeShared<FJsonValueObject>(O));
            if(LayoutOnly)
            {
                if(BayOnly&&!Room.Roof->ActorHasTag(TEXT("AbyssInterior_RepairBay")))continue;
                const FVector Out=(Room.Entrance-Room.Center).GetSafeNormal2D();
                for(float Side:{-35.f,35.f})Shots.Add({FString::Printf(TEXT("entry_%02d"),R),FVector(Room.Entrance.X,Room.Entrance.Y,260),1800,float(Out.Rotation().Yaw)+180+Side,NAME_None,nullptr,-12});
                // ST-054: 실내 바닥·소품 확인용(입구 쪽 위에서 안을 내려다봄).
                if(!BayOnly)Shots.Add({FString::Printf(TEXT("inside_%02d"),R),FVector(Room.Center.X,Room.Center.Y,Room.Center.Z-250),FMath::Clamp(float(Room.Extent.Size2D())*1.3f,900.f,3200.f),float(Out.Rotation().Yaw)+25,NAME_None,nullptr,-50});
                if(BayOnly)for(float Yaw:{45.f,135.f})Shots.Add({TEXT("bay_interior"),CheckpointPosition+FVector(0,0,70),1200,Yaw,NAME_None,nullptr,-65});
                // ST-052: exterior orbit, overhead and street-level views of the whole bay block for the layout cleanup.
                if(BayOnly)
                {
                    const FVector Mid(Room.Center.X,Room.Center.Y,200);
                    for(float Yaw:{0.f,60.f,120.f,180.f,240.f,300.f})Shots.Add({FString::Printf(TEXT("bay_orbit_%03.0f"),Yaw),Mid,5200,Yaw,NAME_None,nullptr,-28});
                    Shots.Add({TEXT("bay_overhead"),Mid,7000,90,NAME_None,nullptr,-88});
                    for(float Side:{-20.f,20.f})Shots.Add({TEXT("bay_street"),FVector(Room.Entrance.X,Room.Entrance.Y,60),2600,float(Out.Rotation().Yaw)+180+Side,NAME_None,nullptr,-4});
                    for(float Yaw:{0.f,180.f})Shots.Add({TEXT("bay_deck_edge"),FVector(Room.Center.X,Room.Center.Y,30),900,Yaw,NAME_None,nullptr,-15});
                }
            }
            else for(float Yaw:{0.f,100.f})Shots.Add({FString::Printf(TEXT("room_%02d"),R),FVector(Room.Center.X,Room.Center.Y,Room.Center.Z-100),FMath::Clamp(float(Room.Extent.Size2D())*2,1000.f,5000.f),Yaw,NAME_None});
        }
        for(int32 I=0;I<Sites.Num();++I)
        {
            const auto& Site=Sites[I];auto O=MakeShared<FJsonObject>();O->SetNumberField(TEXT("index"),I);
            O->SetNumberField(TEXT("kind"),Site.Kind);O->SetStringField(TEXT("name"),Site.Name);
            O->SetStringField(TEXT("position"),Site.Position.ToString());O->SetNumberField(TEXT("reward"),Site.CacheReward);
            O->SetNumberField(TEXT("supply"),int32(Site.ResourceDrop));O->SetBoolField(TEXT("used"),Site.bUsed);
            SiteRows.Add(MakeShared<FJsonValueObject>(O));
        }
        // ST-056 소품 검수: 해초 은신(다이버가 가운데 숨은 자세), 시작 장비 책상, 멀리서 본 드랍 빛기둥.
        if(PropsOnly)
        {
            Shots.Reset();int32 Kelp=0,Drops=0,Hides=0;
            for(const auto& Site:Sites)Hides+=Site.Kind==4;
            Failures+=Hides<ExtraHideCount+3; // 맵 은신처 + 도로 추가 은신처
            UE_LOG(LogTemp,Display,TEXT("PROPS_CHECK hides=%d"),Hides);
            for(int32 I=Sites.Num()-1;I>=0;--I)  // 뒤에 붙은(새로 심은) 은신처부터
            {
                const auto& Site=Sites[I];
                if(Site.Kind==4&&Kelp<3){++Kelp;for(float Yaw:{30.f,210.f})Shots.Add({TEXT("kelp_hide"),Site.Position,650,Yaw,TEXT("Hide_Idle"),nullptr,-22});if(Kelp==1)Shots.Add({TEXT("kelp_wide"),Site.Position,2200,120,NAME_None,nullptr,-25});}
                const bool Outdoor=!CityInteriors.ContainsByPredicate([&](const FAbyssCityInterior& R){return FMath::Abs(Site.Position.X-R.Center.X)<R.Extent.X&&FMath::Abs(Site.Position.Y-R.Center.Y)<R.Extent.Y;});
                if(Site.Kind==3&&Site.bRoadSupply&&Outdoor&&Drops<2)
                {
                    ++Drops;const float Yaw=float(Drops*95);
                    Shots.Add({TEXT("drop_near"),Site.Position,1100,Yaw,NAME_None,nullptr,-24}); // 평소: 바닥 밝힘만
                    Shots.Add({TEXT("drop_far"),Site.Position,4500,Yaw,NAME_None,nullptr,-14});  // 평소: 멀리선 빛기둥 없음
                    Shots.Add({TEXT("drop_scan"),Site.Position,4500,Yaw,NAME_None,nullptr,-14}); // 드론 보급 탐색: 빛기둥
                }
            }
            if(GearTable)for(float Yaw:{180.f,215.f})Shots.Add({TEXT("gear_table"),GearTable->GetActorLocation()+FVector(0,0,20),360,Yaw,NAME_None,nullptr,-32});
            StunTarget=Hunter;for(const auto& E:ExtraHunters)if(E.Actor&&!E.Actor->IsHidden()&&!ExplorationHomes.Contains(E.Actor)&&!E.Actor->ActorHasTag(TEXT("AbyssBobbitWorm"))){StunTarget=E.Actor;break;}
            if(StunTarget.IsValid())if(auto* Body=StunTarget->FindComponentByClass<USkeletalMeshComponent>())Shots.Add({TEXT("stun_blind"),FVector::ZeroVector,900,40,NAME_None,Body,-15});
            // ST-059 배경 건물 시드 배치·안개 지도 검사.
            if(Exploration&&Exploration->GridSize>0)
            {
                auto Signature=[&](){FString S;for(const auto& L:Exploration->Lots)S+=FString::Printf(TEXT("%s%d|"),L.Mesh.IsValid()?*GetNameSafe(L.Mesh->GetStaticMesh()):TEXT("-"),L.Actor.IsValid()&&L.Actor->IsHidden()?1:0);return S;};
                const int32 Keep=Exploration->LayoutSeed;
                Exploration->ApplyBuildingLayout(123);const FString A=Signature();const int32 Vac=Exploration->VacantLots,Chg=Exploration->RandomizedLots;
                int32 RoadHits=0,Outside=0,MinDistrict=100;
                {
                    int32 Total[16]={},Kept[16]={};
                    for(const auto& L:Exploration->Lots)
                    {
                        if(!L.Mesh.IsValid())continue;
                        const bool Visible=!L.Actor->IsHidden();
                        if(L.Original&&L.Original->GetName()!=TEXT("SM_Block_01")){++Total[L.District];Kept[L.District]+=Visible;}
                        if(!Visible||!L.bChanged)continue;
                        const FBox Box=L.Mesh->GetStaticMesh()->GetBoundingBox();const FTransform T=L.Mesh->GetComponentTransform();
                        const FVector C=T.TransformPosition(Box.GetCenter());const FVector E=Box.GetExtent()*T.GetScale3D().GetAbs();
                        RoadHits+=UAbyssExplorationComponent::FootprintHitsRoad(C,FVector2D(E.X,E.Y),T.Rotator().Yaw,0.f);
                        // 바뀐 건물은 원래 부지 사각형 안에 있어야 한다(겹침·도로 침범 방지).
                        const FTransform LotFrame(FRotator(0,L.Yaw,0),L.Center);
                        for(float SX:{-1.f,1.f})for(float SY:{-1.f,1.f})
                        {
                            const FVector Corner=LotFrame.InverseTransformPosition(T.TransformPosition(Box.GetCenter()+FVector(Box.GetExtent().X*SX,Box.GetExtent().Y*SY,0)));
                            Outside+=FMath::Abs(Corner.X)>L.LocalExtent.X+15||FMath::Abs(Corner.Y)>L.LocalExtent.Y+15;
                        }
                    }
                    for(int32 D=0;D<16;++D)if(Total[D]>=4)MinDistrict=FMath::Min(MinDistrict,100*Kept[D]/Total[D]);
                }
                Exploration->ApplyBuildingLayout(456);const FString B=Signature();
                Exploration->ApplyBuildingLayout(123);const FString C=Signature();
                const bool LayoutOk=A==C&&A!=B&&Chg>0&&Vac>0&&RoadHits==0&&Outside==0&&MinDistrict>=70;
                UE_LOG(LogTemp,Display,TEXT("EXPLORE_CHECK %s layout lots=%d changed=%d vacant=%d sameSeed=%d diffSeed=%d roadHits=%d outside=%d minDistrictKept=%d%%"),LayoutOk?TEXT("PASS"):TEXT("FAIL"),Exploration->Lots.Num(),Chg,Vac,A==C,A!=B,RoadHits,Outside,MinDistrict);
                const auto Json=Exploration->ToJson();const int32 Count=Exploration->RevealedCount;
                Exploration->ApplyBuildingLayout(Keep);const bool Round=Exploration->Restore(Json)&&Exploration->RevealedCount==Count&&Exploration->LayoutSeed==123;
                const bool Hidden=!Exploration->IsRevealed(FVector(-MapHalfExtent+100,-MapHalfExtent+100,0))||Count>Exploration->GridSize*Exploration->GridSize/2;
                const float Base=Exploration->RevealRadius();const int32 OldSel=DroneSupport->State.Selected;const bool OldRec=DroneSupport->State.bRecovered;
                DroneSupport->State.bRecovered=true;DroneSupport->State.Selected=5;const float Boost=Exploration->RevealRadius();
                DroneSupport->State.bRecovered=OldRec;DroneSupport->State.Selected=OldSel;
                const bool FogOk=Round&&Hidden&&Base==UAbyssExplorationComponent::BaseRadius&&Boost==UAbyssExplorationComponent::DroneRadius&&UAbyssDroneComponent::FeatureName(5)==TEXT("레이더 확장");
                UE_LOG(LogTemp,Display,TEXT("EXPLORE_CHECK %s fog revealed=%d grid=%d saveRoundTrip=%d cornerHidden=%d radius=%.0f drone=%.0f"),FogOk?TEXT("PASS"):TEXT("FAIL"),Count,Exploration->GridSize,Round,Hidden,Base,Boost);
                Failures+=!LayoutOk+!FogOk;
                int32 Shown=0;
                for(const auto& L:Exploration->Lots)if(L.bChanged&&Shown<2&&L.Actor.IsValid()){++Shown;Shots.Add({TEXT("lots_overhead"),L.Center,4200,float(Shown*70),NAME_None,nullptr,-62});}
                Shots.Add({TEXT("map_world"),CheckpointPosition,900,30,NAME_None,nullptr,-30});
                Shots.Add({TEXT("waypoint_hud"),CheckpointPosition+FVector(2500,0,0),700,0,NAME_None,nullptr,-20});
                // ST-062 잠수함 주변 공중에 떠 있는 물체 확인.
                if(Sites.IsValidIndex(HarborHatchIndex))for(int32 K=0;K<4;++K)
                    Shots.Add({TEXT("sub_area"),Sites[HarborHatchIndex].Position,2400,float(K*90+20),NAME_None,nullptr,-35});
                // 저장 단말기 → 잠수함 이동 경로를 쿼터뷰로 연속 촬영(FFmpeg 영상 확인용).
                if(SubmarineHull)for(int32 K=0;K<=20;++K)
                {
                    const FVector From=CheckpointPosition+FVector(250,0,0),To=FVector(SubmarineHull->Bounds.Origin.X-250,SubmarineHull->Bounds.Origin.Y,CheckpointPosition.Z);
                    Shots.Add({TEXT("sub_walk"),FMath::Lerp(From,To,K/20.f),1300,-60,NAME_None,nullptr,-50});
                }
                if(SubmarineHull)for(int32 K=0;K<3;++K)Shots.Add({TEXT("sub_close"),SubmarineHull->Bounds.Origin-FVector(0,0,80),float(K==2?700:1100),float(K*120+30),NAME_None,nullptr,K==2?-45.f:-12.f});
                // ST-061 맵 가장자리에서 바깥을 본 장면(초록 안개 대신 검게)과 넓어진 손전등 부채꼴.
                Shots.Add({TEXT("edge_dark"),FVector(MapHalfExtent-2500,0,0),2600,0,NAME_None,nullptr,-22});
                Shots.Add({TEXT("edge_dark"),FVector(0,MapHalfExtent-2500,0),2600,90,NAME_None,nullptr,-22});
                Shots.Add({TEXT("flash_cone"),CheckpointPosition+FVector(2500,0,0),1500,180,NAME_None,nullptr,-58});
                // ST-063/064 1인칭 팔 동작: 플레이어 눈 카메라로 동작 핵심 순간을 찍는다(Distance=촬영 시각 초, Blender 확인 프레임/30).
                for(const auto& [Clip,At]:TArray<TPair<const TCHAR*,float>>{{TEXT("FP_Idle"),.5f},{TEXT("FP_Swim"),.67f},{TEXT("FP_LightToggle"),.35f},{TEXT("FP_OpenChest"),.5f},{TEXT("FP_OpenChest"),1.1f},{TEXT("FP_OpenSafe"),.63f},{TEXT("FP_OpenSafe"),1.6f},{TEXT("FP_Pickup"),.53f},{TEXT("FP_Pickup"),.87f},{TEXT("FP_Repair"),.33f}})
                    Shots.Add({FString(TEXT("fp_"))+Clip,CheckpointPosition+FVector(2500,0,0),At,0,FName(Clip),nullptr,-12});
                for(const TCHAR* Name:{TEXT("ui_key_inventory_tab"),TEXT("ui_key_inventory_esc"),TEXT("ui_key_menu_esc")})
                    Shots.Add({Name,CheckpointPosition+FVector(2500,0,0),700,0,NAME_None,nullptr,-20});
            }
        }
        if(!LayoutOnly)for(const TCHAR* Action:{TEXT("Pickup"),TEXT("Install"),TEXT("Hit"),TEXT("Death"),TEXT("Hide_Enter"),TEXT("Hide_Idle"),TEXT("Hide_Exit"),TEXT("Repair_Start"),TEXT("Repair_LoopA"),TEXT("Repair_LoopB"),TEXT("Repair_LoopC"),TEXT("Repair_End")})
        {
            const UAnimSequence* Clip=P->ActionClips.FindRef(FName(Action));
            if(!Clip || Clip->GetSkeleton()!=P->DiverMesh->GetSkeletalMeshAsset()->GetSkeleton())++Failures;
            Shots.Add({FString(TEXT("diver_"))+Action,P->GetActorLocation(),700.f,60.f,FName(Action)});
        }
        auto Report=MakeShared<FJsonObject>();Report->SetStringField(TEXT("map"),GetWorld()->GetMapName());
        Report->SetBoolField(TEXT("fixture_tour_not_player_completion"),true);
        Report->SetNumberField(TEXT("static_components"),StaticCount);Report->SetNumberField(TEXT("skeletal_components"),SkeletalCount);
        Report->SetNumberField(TEXT("missing_material_slots"),MissingMaterials);Report->SetNumberField(TEXT("failures"),Failures);
        Report->SetArrayField(TEXT("objects"),Objects);Report->SetArrayField(TEXT("rooms"),Rooms);Report->SetArrayField(TEXT("sites"),SiteRows);
        FString Json;FJsonSerializer::Serialize(Report,TJsonWriterFactory<TCHAR,TCondensedJsonPrintPolicy<TCHAR>>::Create(&Json));
        FFileHelper::SaveStringToFile(Json,*(Folder/TEXT("inventory.json")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        Camera=GetWorld()->SpawnActor<ACameraActor>();Camera->GetCameraComponent()->FieldOfView=60;PC->SetViewTarget(Camera.Get());
        UE_LOG(LogTemp,Display,TEXT("CENSUS_CHECK %s: static=%d skeletal=%d rooms=%d sites=%d shots=%d missingMaterials=%d"),Failures?TEXT("FAIL"):TEXT("PASS"),StaticCount,SkeletalCount,CityInteriors.Num(),Sites.Num(),Shots.Num(),MissingMaterials);
    }
    // Resources/invulnerability here are fixture-only; record this explicitly rather than calling it normal play.
    DamageCooldown=10000;Oxygen=OxygenCapacity;bLight=Shots.IsValidIndex(Index)&&Shots[Index].Name.StartsWith(TEXT("fp_"));
    // Wait for shader/texture preparation (cap 120s) so first shots show real materials, not the compile placeholder.
    if(Warmup<2.f || (Warmup<120.f && GShaderCompilingManager && GShaderCompilingManager->GetNumRemainingJobs()>0)){Warmup+=Dt;return;}
    if(Index>=Shots.Num())
    {
        if(LayoutOnly){UE_LOG(LogTemp,Display,TEXT("LAYOUT_CHECK %s exterior entry views=%d"),Failures?TEXT("FAIL"):TEXT("PASS"),Index);FPlatformMisc::RequestExitWithStatus(false,Failures?1:0);return;}
        auto CaptureEscape=[&](const TCHAR* Name)
        {
            FScreenshotRequest::RequestScreenshot(Folder/FString::Printf(TEXT("%03d_%s.png"),Shots.Num()+EscapeStep-1,Name),true,false);
            UE_LOG(LogTemp,Display,TEXT("CENSUS_ESCAPE_SHOT %s phase=%d"),Name,EscapePhase);
        };
        if(EscapeStep==0)
        {
            if(Camera.IsValid())Camera->Destroy();P->SetActorHiddenInGame(false);PC->SetViewTarget(P);
            if(!BeginEscapeEncounter()){UE_LOG(LogTemp,Error,TEXT("CENSUS_CHECK FAIL: escape fixture could not start"));FPlatformMisc::RequestExitWithStatus(false,1);return;}
            EscapeStep=1;return;
        }
        if(EscapeStep==1 && EscapePhase==1 && EscapeClock>EscapeGrabStart+1.f){CaptureEscape(TEXT("escape_capture"));EscapeStep=2;}
        else if(EscapeStep==2 && EscapePhase==2 && EscapeClock>1){CaptureEscape(TEXT("escape_cabin"));EscapeStep=3;}
        else if(EscapeStep==3 && EscapePhase==5 && EscapeClock>1.9f){CaptureEscape(TEXT("escape_fail"));EscapeStep=4;}
        else if(EscapeStep==4 && bEnded){bEnded=false;EscapePhase=2;EscapeClock=0;EscapeProgress=0;EscapeTimeLeft=18;EscapeLastSide=0;EscapeStep=5;}  // crush death, then a fresh attempt for the release shots
        else if(EscapeStep==5 && EscapePhase==2 && EscapeClock>.75f){CaptureEscape(TEXT("escape_retry"));EscapeStep=6;}
        else if(EscapeStep==6)
        {
            if(EscapePhase==2 && EscapeInputClock>.12f)SteerEscape(EscapeLastSide==1?-1:1);
            if(EscapePhase==3 && EscapeClock>2){CaptureEscape(TEXT("escape_release"));EscapeStep=7;Clock=0;}
        }
        else if(EscapeStep==7 && bEnded)
        {
            Clock+=Dt;if(Clock>.75f){CaptureEscape(TEXT("escape_victory"));EscapeStep=8;Clock=0;}
        }
        else if(EscapeStep==8)
        {
            Clock+=Dt;if(Clock>.5f)
            {
                UE_LOG(LogTemp,Display,TEXT("CENSUS_CHECK %s: completed %d model/room/action fixtures and six escape views"),Failures?TEXT("FAIL"):TEXT("PASS"),Index);
                FPlatformMisc::RequestExitWithStatus(false,Failures?1:0);
            }
        }
        return;
    }
    const auto& Shot=Shots[Index];
    const FVector At=Shot.Subject.IsValid()?Shot.Subject->Bounds.Origin:Shot.Position;
    if(Clock==0)
    {
        P->SetActorHiddenInGame((LayoutOnly&&!PropsOnly)||Shot.Name.StartsWith(TEXT("drop_"))||Shot.Name.StartsWith(TEXT("gear_"))||(Shot.Subject.IsValid()&&Shot.Subject.Get()!=P->DiverMesh));
        if(Shot.Subject.Get()!=P->DiverMesh)P->SetActorLocation(At);
        UpdateBuilding();
        bHidden=PropsOnly&&Shot.Action==TEXT("Hide_Idle");HideAnchor=At; // 해초 가운데 숨은 자세
        if(!Shot.Action.IsNone()&&!bHidden)P->PlayAction(Shot.Action);
        if(Shot.Name.StartsWith(TEXT("fp_"))){UE_LOG(LogTemp,Display,TEXT("FP_REST %s visible=%d action=%s"),*Shot.Name,P->FPArms->IsVisible(),*P->FPAction.ToString());PC->SetViewTarget(P);bLight=true;BatteryRemaining=FMath::Max(BatteryRemaining,10.f);P->ViewYaw=Shot.Yaw;P->EyePitch=Shot.Pitch;P->Orbit(0);P->PlayFirstPerson(Shot.Action);}
        if(PropsOnly&&DroneSupport&&Shot.Name.StartsWith(TEXT("drop_"))){DroneSupport->State.bRecovered=Shot.Name==TEXT("drop_scan");DroneSupport->State.Selected=DroneSupport->State.bRecovered?0:INDEX_NONE;}
        // 손전등 기절: 10초 비춤이 찬 상태를 넣으면 다음 틱에 실제 규칙대로 기절·배터리 10% 소모가 일어나야 한다.
        if(Exploration&&Shot.Name==TEXT("map_world"))
        {
            // 지금까지 촬영하며 지나간 곳만 밝혀져 있다. 정비소가 아닌 가장 가까운 발견 건물을 웨이포인트로.
            Exploration->bMapOpen=false;Exploration->ToggleMap();
            for(int32 I:Exploration->KnownBuildings())if(Exploration->Buildings[I].Icon!=EAbyssMapIcon::RepairBay){Exploration->Selected=I;break;}
            Exploration->Waypoint=Exploration->Selected;
            UE_LOG(LogTemp,Display,TEXT("EXPLORE_SHOT known=%d waypoint=%s explored=%.2f%%"),Exploration->KnownBuildings().Num(),Exploration->Buildings.IsValidIndex(Exploration->Waypoint)?*Exploration->Buildings[Exploration->Waypoint].Name:TEXT("-"),Exploration->ExploredRatio()*100);
        }
        if(Exploration&&Shot.Name==TEXT("waypoint_hud"))Exploration->bMapOpen=false;
        if(Shot.Name==TEXT("stun_blind")){BatteryRemaining=FlashlightDuration;FlashStuns.FindOrAdd(StunTarget.Get()).Lit=FlashStunTime+1;}
    }
    // ST-062 잠수함 주변 반경 25m에서 바닥(아래 6m 이내)에 닿지 않고 떠 있는 보이는 메시를 기록한다.
    if(Shot.Name==TEXT("sub_area")&&Clock==0&&Index>0&&Shots[Index-1].Name!=TEXT("sub_area"))
    {
        const FVector C=Shots[Index].Position;int32 Floating=0;
        for(TActorIterator<AActor> It(GetWorld());It;++It)
        {
            if(It->IsHidden()||*It==P)continue;
            for(UActorComponent* Comp:It->GetComponents())
            {
                auto* M=Cast<UPrimitiveComponent>(Comp);
                if(!M||!M->IsVisible()||!M->IsRegistered()||Cast<USkeletalMeshComponent>(M)==nullptr&&Cast<UStaticMeshComponent>(M)==nullptr)continue;
                const FBox B=M->Bounds.GetBox();
                if(FVector::Dist2D(B.GetCenter(),C)>2500||B.GetSize().GetMax()>1500)continue;
                FHitResult Hit;FCollisionQueryParams Q;Q.AddIgnoredActor(*It);Q.AddIgnoredActor(P);
                const bool Ground=GetWorld()->LineTraceSingleByChannel(Hit,B.GetCenter(),B.GetCenter()-FVector(0,0,3000),ECC_Visibility,Q);
                const float Gap=Ground?B.Min.Z-Hit.ImpactPoint.Z:9999;
                if(Gap<40)continue;
                const auto* SM=Cast<UStaticMeshComponent>(M);
                UE_LOG(LogTemp,Display,TEXT("SUB_FLOAT actor=%s label=%s comp=%s mesh=%s gap=%.0f at=%s size=%s tags=%s"),*It->GetName(),*It->GetActorNameOrLabel(),*M->GetName(),SM&&SM->GetStaticMesh()?*SM->GetStaticMesh()->GetName():TEXT("-"),Gap,*B.GetCenter().ToString(),*B.GetSize().ToString(),It->Tags.Num()?*It->Tags[0].ToString():TEXT("-"));
                ++Floating;
            }
        }
        UE_LOG(LogTemp,Display,TEXT("SUB_FLOAT_COUNT %d"),Floating);
        // 저장 단말기와 선체 사이(선분에서 4m 이내)의 보이는 작은 메시.
        if(SubmarineHull)
        {
            const FVector A=CheckpointPosition,B2=SubmarineHull->Bounds.Origin;
            UE_LOG(LogTemp,Display,TEXT("SUB_BETWEEN checkpoint=%s hull=%s"),*A.ToString(),*B2.ToString());
            for(TActorIterator<AActor> It(GetWorld());It;++It)
            {
                if(It->IsHidden()||*It==P)continue;
                for(UActorComponent* Comp:It->GetComponents())
                {
                    auto* M=Cast<UStaticMeshComponent>(Comp);if(!M||!M->IsVisible()||!M->GetStaticMesh()||Cast<UInstancedStaticMeshComponent>(M))continue;
                    const FBox Bx=M->Bounds.GetBox();if(Bx.GetSize().GetMax()>600)continue;
                    const FVector Pt=FMath::ClosestPointOnSegment(Bx.GetCenter(),A,B2);if(FVector::Dist2D(Pt,Bx.GetCenter())>400)continue;
                    UE_LOG(LogTemp,Display,TEXT("SUB_BETWEEN actor=%s label=%s comp=%s mesh=%s mat=%s at=%s size=%s tags=%s"),*It->GetName(),*It->GetActorNameOrLabel(),*M->GetName(),*M->GetStaticMesh()->GetName(),*GetNameSafe(M->GetMaterial(0)),*Bx.GetCenter().ToCompactString(),*Bx.GetSize().ToCompactString(),It->Tags.Num()?*It->Tags[0].ToString():TEXT("-"));
                }
            }
        }
        // 인스턴스 메시는 컴포넌트 범위가 커서 위에서 빠지므로 인스턴스별로 본다.
        for(TObjectIterator<UInstancedStaticMeshComponent> It;It;++It)
        {
            if(It->GetWorld()!=GetWorld()||!It->IsVisible()||!It->GetStaticMesh())continue;
            const FBox MB=It->GetStaticMesh()->GetBoundingBox();int32 Near=0,Float=0;FString Sample;
            for(int32 K=0;K<It->GetInstanceCount();++K)
            {
                FTransform T;It->GetInstanceTransform(K,T,true);
                const FBox B=MB.TransformBy(T);if(FVector::Dist2D(B.GetCenter(),C)>2500)continue;++Near;
                FHitResult Hit;FCollisionQueryParams Q;Q.AddIgnoredActor(It->GetOwner());Q.AddIgnoredActor(P);
                const bool Ground=GetWorld()->LineTraceSingleByChannel(Hit,B.GetCenter(),B.GetCenter()-FVector(0,0,3000),ECC_Visibility,Q);
                const float Gap=Ground?B.Min.Z-Hit.ImpactPoint.Z:9999;
                if(Gap>=40){++Float;if(Sample.Len()<300)Sample+=FString::Printf(TEXT(" [%s gap=%.0f size=%s]"),*B.GetCenter().ToCompactString(),Gap,*B.GetSize().ToCompactString());}
            }
            if(Near)UE_LOG(LogTemp,Display,TEXT("SUB_ISM owner=%s comp=%s mesh=%s near=%d floating=%d%s"),*GetNameSafe(It->GetOwner()),*It->GetName(),*It->GetStaticMesh()->GetName(),Near,Float,*Sample);
        }
        for(int32 I=0;I<Sites.Num();++I)if(FVector::Dist2D(Sites[I].Position,C)<2500)
            UE_LOG(LogTemp,Display,TEXT("SUB_SITE %d kind=%d used=%d floating=%d visual=%s mesh=%s hidden=%d pos=%s"),I,Sites[I].Kind,Sites[I].bUsed,Sites[I].bFloating,*GetNameSafe(Sites[I].Visual),Sites[I].Visual&&Sites[I].Visual->FindComponentByClass<UStaticMeshComponent>()?*GetNameSafe(Sites[I].Visual->FindComponentByClass<UStaticMeshComponent>()->GetStaticMesh()):TEXT("-"),Sites[I].Visual?Sites[I].Visual->IsHidden():-1,*Sites[I].Position.ToString());
    }
    // ST-060 인벤토리·일시정지 메뉴가 열린 뒤 포커스가 게임 화면에 남아 있어도 TAB·ESC 한 번에 바로 닫혀야 한다.
    if(Shot.Name.StartsWith(TEXT("ui_key_")))
    {
        static int32 UiKeyStep=0;static bool UiKeyOpen=false; // 0 대기·1 키 보냄·2 판정 끝
        auto* UiPC=Cast<AAbyssController>(GetWorld()->GetFirstPlayerController());
        const bool Menu=Shot.Name==TEXT("ui_key_menu_esc");
        const FKey Key=Shot.Name==TEXT("ui_key_inventory_tab")?EKeys::Tab:EKeys::Escape;
        if(Clock==0)
        {
            if(Menu&&UiPC&&UiPC->GameUI)UiPC->GameUI->HandleAction(TEXT("menu"));else bInventory=true;
            UiKeyStep=0;
        }
        if(Clock>.4f&&UiKeyStep==0&&FSlateApplication::IsInitialized())
        {
            UiKeyStep=1;UiKeyOpen=Menu?bMenu:bInventory;
            FSlateApplication::Get().SetAllUserFocusToGameViewport(); // 클릭 없이 포커스를 놓친 상황 재현
            FSlateApplication::Get().ProcessKeyDownEvent(FKeyEvent(Key,FModifierKeysState(),0,false,0,0));
            FSlateApplication::Get().ProcessKeyUpEvent(FKeyEvent(Key,FModifierKeysState(),0,false,0,0));
        }
        if(Clock>.72f&&UiKeyStep==1)
        {
            UiKeyStep=2;
            const bool Closed=Menu?!bMenu:!bInventory;const bool Connected=UiPC&&UiPC->GameUI&&UiPC->GameUI->IsConnected();
            Failures+=Connected&&!(UiKeyOpen&&Closed);
            UE_LOG(LogTemp,Display,TEXT("UI_KEY_CHECK %s %s opened=%d closed=%d connected=%d"),!Connected?TEXT("SKIP"):UiKeyOpen&&Closed?TEXT("PASS"):TEXT("FAIL"),*Shot.Name,UiKeyOpen,Closed,Connected);
            if(Menu&&bMenu)ResumeFromPause();
            bInventory=false;
        }
    }
    if(Shot.Name==TEXT("stun_blind")&&Clock>.3f&&!Captured)
    {
        const auto* Stun=FlashStuns.Find(StunTarget.Get());
        const bool Ok=Stun&&Stun->Blind>0&&Stun->Blind<=FlashBlindTime&&FMath::IsNearlyEqual(BatteryRemaining,FlashlightDuration*(1-FlashStunBatteryCost),.5f);
        Failures+=!Ok;UE_LOG(LogTemp,Display,TEXT("STUN_CHECK %s blind=%.2f battery=%.1f/%.1f"),Ok?TEXT("PASS"):TEXT("FAIL"),Stun?Stun->Blind:-1.f,BatteryRemaining,FlashlightDuration);
    }
    const bool bEyeShot=Shot.Name.StartsWith(TEXT("fp_"));
    const FVector Offset=FRotator(Shot.Pitch,Shot.Yaw,0).Vector()*-(bEyeShot?300.f:Shot.Distance);
    const FVector Focus=At+FVector(0,0,Shot.Subject.IsValid()?0:80);
    Camera->SetActorLocationAndRotation(Focus+Offset,(-Offset).Rotation());
    Clock+=Dt;
    if(Clock>(bEyeShot?Shot.Distance:.4f) && !Captured)
    {
        FScreenshotRequest::RequestScreenshot(Folder/FString::Printf(TEXT("%03d_%s.png"),Index,*Shot.Name),true,false);
        UE_LOG(LogTemp,Display,TEXT("CENSUS_SHOT %03d %s position=%s yaw=%.0f"),Index,*Shot.Name,*Shot.Position.ToString(),Shot.Yaw);
        if(!Shot.Action.IsNone())UE_LOG(LogTemp,Display,TEXT("CENSUS_POSE %s clip=%s visible=%d bounds=%s head=%s pelvis=%s"),*Shot.Name,*GetNameSafe(P->CurrentClip),P->DiverMesh->IsVisible(),*P->DiverMesh->Bounds.Origin.ToString(),*P->DiverMesh->GetBoneLocation(TEXT("head")).ToString(),*P->DiverMesh->GetBoneLocation(TEXT("pelvis")).ToString());
        if(bEyeShot)
        {
            const FTransform Eye=P->Camera->GetComponentTransform();
            UE_LOG(LogTemp,Display,TEXT("FP_EYE %s view=%s visible=%d hidden=%d anim=%s handR=%s handL=%s lamp=%s lampDir=%s gripped=%d light=%d"),*Shot.Name,*GetNameSafe(PC->GetViewTarget()),P->FPArms->IsVisible(),P->IsHidden(),
                *GetNameSafe(P->FPArms->GetAnimInstance()),*Eye.InverseTransformPosition(P->FPArms->GetBoneLocation(TEXT("hand_r"))).ToString(),*Eye.InverseTransformPosition(P->FPArms->GetBoneLocation(TEXT("hand_l"))).ToString(),
                *Eye.InverseTransformPosition(P->FPLamp->GetComponentLocation()).ToString(),*Eye.InverseTransformVector(P->FPLamp->GetForwardVector()).ToString(),P->bFPLampGripped,bLight);
            if(!P->bFPLampGripped){UE_LOG(LogTemp,Error,TEXT("FP_LAMP not gripped %s"),*Shot.Name);++Failures;}
        }
        Captured=true;
    }
    if(Clock>(bEyeShot?Shot.Distance+.35f:.75f)){++Index;Clock=0;Captured=false;if(bEyeShot)PC->SetViewTarget(Camera.Get());}
}
// [AI] 끝
