// [AI: ChatGPT] 시작 - 줍기 소실·몬스터 실제 동작 재검수
#include "Game/AbyssGameMode.h"
#include "Characters/AbyssDiver.h"
#include "Characters/AbyssBlendAnimInstance.h"
#include "Animation/AnimSequence.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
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

void AAbyssGameMode::RunRigRecheck(float Dt)
{
    static bool Started=false,Near=false;
    static int32 Stage=-1,Shot=0,Failures=0,Picked=0;
    static float Clock=0,NextSample=0;
    static TArray<USkeletalMeshComponent*> Subjects;
    static TArray<TSharedPtr<FJsonValue>> Samples;
    static ACameraActor* Camera=nullptr;
    static AActor* WalkFixture=nullptr;
    static FTransform WalkOriginal;
    static FVector WalkHome;
    static bool HadWalkHome=false;
    static const bool PickupOnly=FParse::Param(FCommandLine::Get(),TEXT("AbyssPickupReview"));
    static const bool PatrolOnly=FParse::Param(FCommandLine::Get(),TEXT("AbyssPatrolReview"));
    static const bool CaveOnly=FParse::Param(FCommandLine::Get(),TEXT("AbyssPatrolCaveOnly"));
    static const bool ProbeOnly=FParse::Param(FCommandLine::Get(),TEXT("AbyssCaveProbeOnly"));
    static const bool V4Only=FParse::Param(FCommandLine::Get(),TEXT("AbyssDiverV4Review"));
    static const bool MotionOnly=V4Only||FParse::Param(FCommandLine::Get(),TEXT("AbyssDiverMotionReview"));
    static bool Salvaged=false;
    auto* P=Cast<AAbyssDiver>(UGameplayStatics::GetPlayerPawn(this,0));
    auto* PC=UGameplayStatics::GetPlayerController(this,0);
    if(!P||!PC)return;
    static float Warmup=0;
    if(!Started&&GShaderCompilingManager&&GShaderCompilingManager->GetNumRemainingJobs()>0&&Warmup<90){Warmup+=Dt;return;}
    const FString Folder=FPaths::ProjectSavedDir()/(CaveOnly?TEXT("Automation/Review/PatrolCaveReview"):PatrolOnly?TEXT("Automation/Review/PatrolReview"):V4Only?TEXT("Automation/Review/DiverV4/Runtime"):MotionOnly?TEXT("Automation/Review/DiverMotionReview"):PickupOnly?TEXT("Automation/Review/PickupQTEReview"):TEXT("Automation/Review/RigRecheck"));
    auto Vector=[](FVector V){TArray<TSharedPtr<FJsonValue>> A;for(double N:{V.X,V.Y,V.Z})A.Add(MakeShared<FJsonValueNumber>(N));return A;};
    auto Begin=[&]()
    {
        if(WalkFixture)
        {
            WalkFixture->SetActorTransform(WalkOriginal);
            if(HadWalkHome)ExplorationHomes.Add(WalkFixture,WalkHome);else ExplorationHomes.Remove(WalkFixture);
            WalkFixture=nullptr;
        }
        ++Stage;Clock=0;NextSample=.1f;Shot=0;Near=false;
        if(CaveOnly&&Subjects.IsValidIndex(Stage))
        {
            auto* Subject=Subjects[Stage];auto* Actor=Subject->GetOwner();const FVector HP=Actor->GetActorLocation();
            FCollisionQueryParams Q;Q.AddIgnoredActor(Actor);Q.AddIgnoredActor(P);
            const auto Bounds=Subject->GetSkeletalMeshAsset()->GetBounds();
            const float Lift=5-(Bounds.Origin.Z-Bounds.BoxExtent.Z)*Subject->GetComponentScale().Z;
            const FVector BodyCenter=Subject->GetComponentTransform().TransformPosition(Bounds.Origin);
            const FVector BodyExtent=Bounds.BoxExtent*Subject->GetComponentScale().GetAbs();
            UE_LOG(LogTemp,Display,TEXT("CAVE_BODY %s offset=%s extent=%s scale=%s"),*Actor->GetName(),*(BodyCenter-HP).ToString(),*BodyExtent.ToString(),*Subject->GetComponentScale().ToString());
            for(float Yaw:{0.f,45.f,90.f,135.f,180.f,225.f,270.f,315.f})
            {
                const FVector D=FRotator(0,Yaw,0).Vector();FHitResult Wall,Floor,Body;
                GetWorld()->SweepSingleByChannel(Wall,HP+FVector(0,0,65),HP+D*80+FVector(0,0,65),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(60),Q);
                GetWorld()->SweepSingleByChannel(Body,BodyCenter,BodyCenter+D*80,Subject->GetComponentQuat(),ECC_Pawn,FCollisionShape::MakeBox(BodyExtent),Q);
                GetWorld()->LineTraceSingleByChannel(Floor,HP+D*5+FVector(0,0,120),HP+D*5-FVector(0,0,500),ECC_WorldStatic,Q);
                UE_LOG(LogTemp,Display,TEXT("CAVE_PROBE %s yaw=%.0f wall=%s penetrate=%d time=%.3f floor=%s normal=%.3f delta=%.1f"),*Actor->GetName(),Yaw,*GetNameSafe(Wall.GetActor()),Wall.bStartPenetrating,Wall.Time,*GetNameSafe(Floor.GetActor()),Floor.ImpactNormal.Z,Floor.ImpactPoint.Z+Lift-HP.Z);
                UE_LOG(LogTemp,Display,TEXT("CAVE_BODY_PROBE %s yaw=%.0f wall=%s penetrate=%d time=%.3f"),*Actor->GetName(),Yaw,*GetNameSafe(Body.GetActor()),Body.bStartPenetrating,Body.Time);
            }
        }
        if(MotionOnly&&Stage==0)
        {
            bool Clear=false;
            for(FVector At:{FVector(-1200,-6000,0),FVector(1200,-6000,0),FVector(-1200,6000,0)})
            {
                FHitResult Floor;FCollisionQueryParams Q;Q.AddIgnoredActor(P);
                if(!GetWorld()->LineTraceSingleByChannel(Floor,At+FVector(0,0,500),At-FVector(0,0,500),ECC_WorldStatic,Q))continue;
                At.Z=Floor.ImpactPoint.Z+70;
                if(GetWorld()->SweepTestByChannel(At,At+FVector(1000,0,0),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(60),Q))continue;
                P->SetActorLocation(At);Clear=true;break;
            }
            if(!Clear)++Failures;
        }
        if(MotionOnly&&Stage==4)P->SetActorLocation(P->GetActorLocation()+FVector(0,0,180));
        if(V4Only&&(Stage==5||Stage==6))P->ViewYaw=P->GetActorRotation().Yaw+(Stage==5?-90:90);
        if(V4Only&&Stage==7)P->PlayAction(TEXT("Pickup"));
        if(!MotionOnly&&!PatrolOnly&&Stage<2)
        {
            const int32 Kind=Stage==0?FAbyssSite::Fins:FAbyssSite::Welder;
            const int32 Site=Sites.IndexOfByPredicate([&](const FAbyssSite& S){return S.Kind==Kind&&!S.bUsed;});
            bool Recovered=false;
            if(Sites.IsValidIndex(Site))for(float Yaw:{0.f,90.f,180.f,270.f})
            {
                FVector At=Sites[Site].Position+FRotator(0,Yaw,0).Vector()*75;
                FHitResult Floor;FCollisionQueryParams Q;Q.AddIgnoredActor(P);if(Sites[Site].Visual)Q.AddIgnoredActor(Sites[Site].Visual);
                if(GetWorld()->LineTraceSingleByChannel(Floor,At+FVector(0,0,180),At-FVector(0,0,300),ECC_Pawn,Q))At.Z=Floor.ImpactPoint.Z+70;
                P->SetActorLocation(At);UpdateBuilding();
                if(InteractionTarget()==Site){Interact();Recovered=Sites[Site].bUsed;break;}
            }
            if(Recovered)++Picked;else ++Failures;
            UE_LOG(LogTemp,Display,TEXT("RIG_RECHECK pickup=%d interacted=%d clip=%s"),Stage,Recovered,*GetNameSafe(P->CurrentClip));
        }
        if(PickupOnly&&Stage==2)
        {
            bool Began=false;
            for(int32 I=0;I<Sites.Num()&&!Began;++I)
            {
                if(Sites[I].bUsed||!(Sites[I].Kind<3||Sites[I].Kind==FAbyssSite::LootCache))continue;
                for(float Yaw:{0.f,90.f,180.f,270.f})
                {
                    FVector At=Sites[I].Position+FRotator(0,Yaw,0).Vector()*75;
                    FHitResult Floor;FCollisionQueryParams Q;Q.AddIgnoredActor(P);if(Sites[I].Visual)Q.AddIgnoredActor(Sites[I].Visual);
                    if(!GetWorld()->LineTraceSingleByChannel(Floor,At+FVector(0,0,180),At-FVector(0,0,300),ECC_Pawn,Q))continue;
                    At.Z=Floor.ImpactPoint.Z+70;P->SetActorLocation(At);UpdateBuilding();
                    if(InteractionTarget()==I){Interact();Began=SalvageSite==I;break;}
                }
            }
            if(!Began)++Failures;
        }
        // The cave specimen may stay stationary against its terrain. Test its normal AI walk on a clear road too.
        if(!MotionOnly&&!PatrolOnly&&Stage>=2&&Subjects.IsValidIndex(Stage-2)&&Subjects[Stage-2]->GetSkeletalMeshAsset()->GetName().Contains(TEXT("GiantIsopod")))
        {
            auto* Mesh=Subjects[Stage-2];AActor* Actor=Mesh->GetOwner();
            const auto Bounds=Mesh->GetSkeletalMeshAsset()->GetBounds();
            const float Lift=5.f-(Bounds.Origin.Z-Bounds.BoxExtent.Z)*Mesh->GetComponentScale().Z;
            for(FVector At:{FVector(-1200,-6000,0),FVector(1200,-6000,0),FVector(-1200,6000,0)})
            {
                FHitResult Floor;FCollisionQueryParams Q;Q.AddIgnoredActor(Actor);Q.AddIgnoredActor(P);
                if(!GetWorld()->LineTraceSingleByChannel(Floor,At+FVector(0,0,500),At-FVector(0,0,500),ECC_Pawn,Q))continue;
                At.Z=Floor.ImpactPoint.Z+Lift;
                if(GetWorld()->SweepTestByChannel(At+FVector(0,0,65),At+FVector(350,0,65),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(60),Q))continue;
                WalkFixture=Actor;WalkOriginal=Actor->GetActorTransform();HadWalkHome=ExplorationHomes.Contains(Actor);
                if(HadWalkHome)WalkHome=ExplorationHomes[Actor];
                Actor->SetActorLocation(At);ExplorationHomes.Add(Actor,At);CreatureAnimations.FindChecked(Actor).AttackEnds=0;
                if(Actor==Hunter){Memory=0;PatrolIndex=0;}else for(auto& H:ExtraHunters)if(H.Actor==Actor){H.Memory=0;H.PatrolIndex=0;}
                UE_LOG(LogTemp,Display,TEXT("RIG_RECHECK temporary road walk fixture %s at=%s"),*Actor->GetName(),*At.ToString());break;
            }
            if(!WalkFixture)++Failures;
        }
    };
    if(!Started)
    {
        Started=true;bSmokeTest=false;bMenu=false;bHasStarted=true;
        IFileManager::Get().MakeDirectory(*Folder,true);
        TSet<USkeletalMesh*> Seen;
        auto Add=[&](AActor* A){if(A&&(!CaveOnly||A->ActorHasTag(TEXT("AbyssCaveResident"))))if(auto* M=A->FindComponentByClass<USkeletalMeshComponent>();M&&M->GetSkeletalMeshAsset()&&(PatrolOnly||!Seen.Contains(M->GetSkeletalMeshAsset()))){Seen.Add(M->GetSkeletalMeshAsset());Subjects.Add(M);}};
        if(!PickupOnly&&!MotionOnly){Add(Hunter);for(auto& H:ExtraHunters)Add(H.Actor);Add(RoamingKraken);if(Subjects.Num()<(CaveOnly?2:3))++Failures;}
        if(ProbeOnly)
        {
            for(int32 I=0;I<Subjects.Num();++I)Begin();
            TArray<TSharedPtr<FJsonValue>> Surveys;
            const auto* Room=CityInteriors.FindByPredicate([](const FAbyssCityInterior& R){return R.Roof&&R.Roof->ActorHasTag(TEXT("AbyssInterior_SeaCave"));});
            if(Room)for(auto* Subject:Subjects)
            {
                AActor* Actor=Subject->GetOwner();const FVector Original=Actor->GetActorLocation();
                const auto B=Subject->GetSkeletalMeshAsset()->GetBounds();const FVector Scale=Subject->GetComponentScale().GetAbs();
                const FVector Extent=B.BoxExtent*Scale;const float Lift=5-(B.Origin.Z-B.BoxExtent.Z)*Scale.Z;
                FCollisionQueryParams Q;Q.AddIgnoredActor(P);for(auto* Other:Subjects)Q.AddIgnoredActor(Other->GetOwner());
                struct FCandidate{FVector Position;float Yaw;int32 Free;float Distance;bool Interior;};TArray<FCandidate> Candidates;
                int32 Floors=0,UnderRoof=0,ClearBodies=0;
                const float BaseZ=Room->Center.Z-Room->Extent.Z;
                for(float X=Room->Center.X-Room->Extent.X+150;X<Room->Center.X+Room->Extent.X-150;X+=75)
                for(float Y=Room->Center.Y-Room->Extent.Y+150;Y<Room->Center.Y+Room->Extent.Y-150;Y+=75)
                {
                    FHitResult Floor,Ceiling;
                    if(!GetWorld()->LineTraceSingleByChannel(Floor,FVector(X,Y,BaseZ+140),FVector(X,Y,BaseZ-100),ECC_WorldStatic,Q)||Floor.ImpactNormal.Z<.9f)continue;
                    ++Floors;const FVector At(X,Y,Floor.ImpactPoint.Z+Lift);
                    const bool Interior=GetWorld()->LineTraceSingleByChannel(Ceiling,At+FVector(0,0,60),At+FVector(0,0,1200),ECC_WorldStatic,Q)&&Ceiling.GetActor()==Room->Roof;
                    if(Interior)++UnderRoof;
                    for(float Yaw:{0.f,90.f})
                    {
                        const FQuat Rotation=FRotator(0,Yaw,0).Quaternion();const FVector Center=At+Rotation.RotateVector(B.Origin*Scale);
                        const auto Shape=FCollisionShape::MakeBox(Extent);
                        if(GetWorld()->OverlapBlockingTestByChannel(Center,Rotation,ECC_Pawn,Shape,Q))continue;
                        ++ClearBodies;int32 Free=0;
                        for(int32 I=0;I<8;++I)if(!GetWorld()->SweepTestByChannel(Center,Center+FRotator(0,I*45,0).Vector()*80,Rotation,ECC_Pawn,Shape,Q))++Free;
                        if(Free>=6)Candidates.Add({At,Yaw,Free,float(FVector::Dist2D(At,Original)),Interior});
                    }
                }
                Candidates.Sort([](const FCandidate& A,const FCandidate& B){return A.Distance<B.Distance;});
                TArray<TSharedPtr<FJsonValue>> Choices;
                for(int32 I=0;I<Candidates.Num();++I)
                {
                    const auto& C=Candidates[I];auto Row=MakeShared<FJsonObject>();Row->SetArrayField(TEXT("position"),Vector(C.Position));
                    Row->SetNumberField(TEXT("yaw"),C.Yaw);Row->SetNumberField(TEXT("free_directions"),C.Free);Row->SetNumberField(TEXT("distance_cm"),C.Distance);
                    Row->SetBoolField(TEXT("interior"),C.Interior);
                    Choices.Add(MakeShared<FJsonValueObject>(Row));
                }
                auto Survey=MakeShared<FJsonObject>();Survey->SetStringField(TEXT("actor"),Actor->GetName());
                Survey->SetArrayField(TEXT("original"),Vector(Original));Survey->SetArrayField(TEXT("body_extent"),Vector(Extent));
                Survey->SetNumberField(TEXT("floor_candidates"),Floors);Survey->SetNumberField(TEXT("under_roof"),UnderRoof);Survey->SetNumberField(TEXT("clear_bodies"),ClearBodies);
                Survey->SetArrayField(TEXT("choices"),Choices);Surveys.Add(MakeShared<FJsonValueObject>(Survey));
                UE_LOG(LogTemp,Display,TEXT("CAVE_SURVEY %s floors=%d underRoof=%d clearBodies=%d choices=%d"),*Actor->GetName(),Floors,UnderRoof,ClearBodies,Candidates.Num());
            }
            auto Report=MakeShared<FJsonObject>();Report->SetArrayField(TEXT("surveys"),Surveys);FString Json;
            FJsonSerializer::Serialize(Report,TJsonWriterFactory<TCHAR,TCondensedJsonPrintPolicy<TCHAR>>::Create(&Json));
            const FString SurveyFolder=FPaths::ProjectSavedDir()/TEXT("Automation/Review/CaveGeometry");IFileManager::Get().MakeDirectory(*SurveyFolder,true);
            FFileHelper::SaveStringToFile(Json,*(SurveyFolder/TEXT("survey.json")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
            UE_LOG(LogTemp,Display,TEXT("CAVE_GEOMETRY_CHECK %s subjects=%d"),Failures?TEXT("FAIL"):TEXT("PASS"),Subjects.Num());
            FPlatformMisc::RequestExitWithStatus(false,Failures?1:0);return;
        }
        Camera=GetWorld()->SpawnActor<ACameraActor>();Camera->GetCameraComponent()->FieldOfView=60;
        PC->SetViewTarget(Camera);Begin();
    }
    Health=100;Oxygen=OxygenCapacity;P->DemoMove=FVector::ZeroVector;
    P->bDemoSprint=MotionOnly&&Stage==2;
    if(MotionOnly&&(Stage==1||Stage==2))P->DemoMove=FVector(Clock<1.5f?5000:-5000,0,0);
    if(V4Only&&(Stage==1||Stage==2))P->DemoMove=Clock<1?FVector(5000,0,0):Clock<2?FVector(0,5000,0):Clock<3?FVector(5000,0,0):FVector(-5000,0,0);
    const bool Diver=!PatrolOnly&&(MotionOnly?Stage<(V4Only?8:5):Stage<2||(PickupOnly&&Stage==2));
    P->SetActorHiddenInGame(!Diver);
    const int32 SubjectIndex=PatrolOnly?Stage:Stage-2;
    USkeletalMeshComponent* Mesh=Diver?P->DiverMesh.Get():Subjects.IsValidIndex(SubjectIndex)?Subjects[SubjectIndex]:nullptr;
    if(Diver||Clock>5)DamageCooldown=10000;
    if(!Mesh)
    {
        P->SetActorHiddenInGame(false);
        const int32 Expected=MotionOnly||PatrolOnly?0:PickupOnly?3:2;
        auto Report=MakeShared<FJsonObject>();Report->SetNumberField(TEXT("failures"),Failures);Report->SetNumberField(TEXT("pickups"),Picked);Report->SetNumberField(TEXT("expected_pickups"),Expected);Report->SetNumberField(TEXT("monster_meshes"),Subjects.Num());Report->SetArrayField(TEXT("samples"),Samples);
        FString Json;FJsonSerializer::Serialize(Report,TJsonWriterFactory<TCHAR,TCondensedJsonPrintPolicy<TCHAR>>::Create(&Json));
        FFileHelper::SaveStringToFile(Json,*(Folder/TEXT("runtime.json")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        UE_LOG(LogTemp,Display,TEXT("RIG_CHECK %s pickups=%d monsters=%d samples=%d"),Failures||Picked!=Expected?TEXT("FAIL"):TEXT("PASS"),Picked,Subjects.Num(),Samples.Num());
        FPlatformMisc::RequestExitWithStatus(false,Failures||Picked!=Expected?1:0);return;
    }
    Clock+=Dt;
    if(PickupOnly&&Stage==2)
    {
        if(SalvageSite!=INDEX_NONE&&SalvageTime/SalvageDuration>=SalvageTarget+SalvageWindow*.4f)
        {const int32 I=SalvageSite;SubmitSalvage();Salvaged=Sites[I].bUsed;if(Salvaged)++Picked;else ++Failures;}
        if(Salvaged&&Clock>2&&Clock<2.25f)P->DemoMove=FVector(50,0,0);
    }
    if(!Diver)
    {
        const FVector Origin=Mesh->GetOwner()->GetActorLocation();
        const float AttackAt=PatrolOnly?3.5f:2.f;
        const float Approach=Mesh->GetOwner()->ActorHasTag(TEXT("AbyssCaveResident"))?1700.f:700.f;
        const float Offset=Clock>5?1700.f:Clock<AttackAt?(PatrolOnly?Approach:1700.f):80.f;
        P->SetActorLocation(Origin+FVector(Offset,0,0));bLight=Clock<=5&&(PatrolOnly||Clock>=2);UpdateBuilding();
        if(Clock>=AttackAt&&!Near){DamageCooldown=0;Near=true;}
    }
    const bool Burrowed=Mesh->GetOwner()->ActorHasTag(TEXT("AbyssBobbitWorm"));
    const FVector Focus=Diver?P->GetActorLocation()+FVector(0,0,80):Burrowed?Mesh->GetOwner()->GetActorLocation()+FVector(0,0,80):Mesh->Bounds.Origin;
    const float Distance=Diver||Burrowed?650.f:FMath::Clamp(float(Mesh->Bounds.SphereRadius)*2.7f,500.f,4500.f);
    const FVector Offset=FRotator(-40,30,0).Vector()*-Distance;
    FVector CameraAt=Focus+Offset;
    if(Mesh->GetOwner()->ActorHasTag(TEXT("AbyssCaveResident")))
    {
        FCollisionQueryParams Q;Q.AddIgnoredActor(Mesh->GetOwner());Q.AddIgnoredActor(P);
        float Best=0;
        for(int32 I=0;I<16;++I)
        {
            const FVector View=FRotator(-10,I*22.5f,0).Vector()*-500;
            FHitResult Hit;GetWorld()->SweepSingleByChannel(Hit,Focus,Focus+View,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(12),Q);
            const float Clear=Hit.bBlockingHit?FMath::Max(0.f,Hit.Distance-15.f):500.f;
            if(Clear>Best){Best=Clear;CameraAt=Focus+View.GetSafeNormal()*Clear;}
        }
    }
    Camera->SetActorLocationAndRotation(CameraAt,(Focus-CameraAt).Rotation());
    if(Clock>=NextSample)
    {
        NextSample=Clock+.1f;
        // GameMode can tick before the mesh: sample transforms for the recorded animation time.
        if(PickupOnly){Mesh->TickAnimation(0.f,false);Mesh->RefreshBoneTransforms();}
        auto Row=MakeShared<FJsonObject>();Row->SetNumberField(TEXT("stage"),Stage);Row->SetNumberField(TEXT("t"),Clock);Row->SetStringField(TEXT("mesh"),Mesh->GetSkeletalMeshAsset()->GetName());
        Row->SetBoolField(TEXT("diver"),Diver);
        Row->SetStringField(TEXT("actor_name"),Mesh->GetOwner()->GetName());
        Row->SetNumberField(TEXT("sample_time"),Clock-Dt);
        const auto* Blend=Cast<UAbyssBlendAnimInstance>(Mesh->GetAnimInstance());
        Row->SetStringField(TEXT("clip"),Blend?GetNameSafe(Blend->Current()):TEXT("NONE"));
        Row->SetNumberField(TEXT("anim_time"),Blend?Blend->ToTime:0);
        const auto* Motion=CreatureAnimations.Find(Mesh->GetOwner());
        Row->SetBoolField(TEXT("locomotion"),MotionOnly?(Stage==1||Stage==2):Motion&&Blend&&Blend->Current()==Motion->Movement);
        if(MotionOnly)
        {
            const UAnimSequence* Expected=Stage==1?P->SwimClip.Get():Stage==2?P->SprintClip.Get():Stage==7?P->ActionClips.FindRef(TEXT("Pickup")).Get():Stage>=4?P->IdleClip.Get():P->StandingClip.Get();
            Row->SetStringField(TEXT("expected_clip"),GetNameSafe(Expected));
            Row->SetBoolField(TEXT("allow_turns"),V4Only);
            Row->SetBoolField(TEXT("rig_matches"),Blend&&Blend->Current()&&Blend->Current()->GetSkeleton()==Mesh->GetSkeletalMeshAsset()->GetSkeleton());
        }
        Row->SetBoolField(TEXT("visible"),Mesh->IsVisible()&&!Mesh->GetOwner()->IsHidden());
        if(CaveOnly)
        {
            FCollisionQueryParams Q;Q.AddIgnoredActor(P);Q.AddIgnoredActor(Mesh->GetOwner());
            const auto B=Mesh->GetSkeletalMeshAsset()->GetBounds();
            const bool Overlap=GetWorld()->OverlapBlockingTestByChannel(Mesh->GetComponentTransform().TransformPosition(B.Origin),Mesh->GetComponentQuat(),ECC_Pawn,FCollisionShape::MakeBox(B.BoxExtent*Mesh->GetComponentScale().GetAbs()),Q);
            Row->SetBoolField(TEXT("body_overlaps_world"),Overlap);
            if(Overlap)++Failures;
        }
        Row->SetArrayField(TEXT("actor"),Vector(Mesh->GetOwner()->GetActorLocation()));
        Row->SetArrayField(TEXT("bounds"),Vector(Mesh->Bounds.Origin));
        TArray<TSharedPtr<FJsonValue>> Bones,Pose,Names,Parents;
        for(int32 B=0;B<Mesh->GetNumBones();++B)
        {
            const FName Name=Mesh->GetBoneName(B);Names.Add(MakeShared<FJsonValueString>(Name.ToString()));Parents.Add(MakeShared<FJsonValueString>(Mesh->GetParentBone(Name).ToString()));
            const FVector World=Mesh->GetBoneLocation(Name);
            Bones.Add(MakeShared<FJsonValueArray>(Vector(World)));
            Pose.Add(MakeShared<FJsonValueArray>(Vector(Mesh->GetOwner()->GetActorTransform().InverseTransformPosition(World))));
        }
        Row->SetArrayField(TEXT("bones"),Bones);Row->SetArrayField(TEXT("pose"),Pose);Row->SetArrayField(TEXT("names"),Names);Row->SetArrayField(TEXT("parents"),Parents);
        if(Diver)
        {
            FHitResult Floor;FCollisionQueryParams Q;Q.AddIgnoredActor(P);
            GetWorld()->LineTraceSingleByChannel(Floor,P->GetActorLocation()+FVector(0,0,20),P->GetActorLocation()-FVector(0,0,MotionOnly?1000:200),ECC_Pawn,Q);
            Row->SetNumberField(TEXT("floor"),Floor.ImpactPoint.Z);
            const float Height=Mesh->GetBoneLocation(TEXT("pelvis")).Z-Floor.ImpactPoint.Z;
            if(Height<-20||Height>(MotionOnly&&Stage>=4?600:300)||!Mesh->IsVisible()||Mesh->GetOwner()->IsHidden())++Failures;
            if(PickupOnly)for(const FName Foot:{FName(TEXT("ball_l")),FName(TEXT("ball_r"))})
                if(Mesh->GetBoneLocation(Foot).Z<Floor.ImpactPoint.Z-1)++Failures;
            if(PickupOnly&&P->ActionRemaining>0)
            {
                const auto* Original=P->ActionClips.FindRef(TEXT("Pickup")).Get();
                const bool Matches=Original&&Blend&&Blend->Current()==Original&&Original->GetSkeleton()==Mesh->GetSkeletalMeshAsset()->GetSkeleton();
                Row->SetStringField(TEXT("pickup_expected_clip"),GetNameSafe(Original));
                Row->SetBoolField(TEXT("pickup_uses_github_original"),Matches);
                if(!Matches)++Failures;
            }
        }
        Samples.Add(MakeShared<FJsonValueObject>(Row));
    }
    const float Times[]={.3f,.8f,1.3f,2.3f,3.3f,5.5f,7.f};
    if(Shot<UE_ARRAY_COUNT(Times)&&Clock>=Times[Shot])
    {
        FScreenshotRequest::RequestScreenshot(Folder/FString::Printf(TEXT("stage%02d_%02d_%s.png"),Stage,Shot,*Mesh->GetSkeletalMeshAsset()->GetName()),true,false);++Shot;
    }
    if(Clock>(PatrolOnly?6.f:MotionOnly?(V4Only?4.f:3.f):PickupOnly&&Stage==2?6.f:Diver?4.f:8.f))Begin();
}
// [AI] 끝
