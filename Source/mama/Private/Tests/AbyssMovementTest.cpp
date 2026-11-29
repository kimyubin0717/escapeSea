#include "Game/AbyssGameMode.h"
#include "Characters/AbyssDiver.h"
#include "Components/BoxComponent.h"
#include "Components/SphereComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "AbyssReviewNavigation.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

void AAbyssGameMode::RunMovementCheck()
{
    if (SmokeStage!=-3 || Elapsed<1.f) return;
    auto* Player=Cast<AAbyssDiver>(UGameplayStatics::GetPlayerPawn(this,0));
    if (!Player) return;
    bool Passed=true;
    auto Check=[&](bool OK,const TCHAR* Name)
    {
        UE_LOG(LogTemp,Display,TEXT("MOVEMENT_TEST %s: %s"),OK ? TEXT("PASS") : TEXT("FAIL"),Name);
        Passed&=OK;
    };
    const FVector Base(0,0,4500);
    TArray<AActor*> Fixtures;
    auto Box=[&](FVector Offset,FVector Extent)
    {
        auto* Actor=GetWorld()->SpawnActor<AActor>();
        auto* Shape=NewObject<UBoxComponent>(Actor);
        Actor->SetRootComponent(Shape);
        Shape->SetBoxExtent(Extent);
        Shape->SetCollisionProfileName(TEXT("BlockAll"));
        Shape->RegisterComponent();
        Actor->SetActorLocation(Base+Offset);
        Fixtures.Add(Actor);
        return Actor;
    };
    Box(FVector(0,0,-25),FVector(1800,1800,25));
    AActor* Wall=Box(FVector(300,0,200),FVector(20,600,200));
    Player->SetActorLocation(Base+FVector(0,0,70));
    for (int32 I=0;I<90;++I) Player->MoveDiver(FVector(8,4,0));
    FVector Local=Player->GetActorLocation()-Base;
    Check(Local.X<246 && Local.Y>250,TEXT("Diagonal movement slides along a solid wall without crossing it"));
    for (int32 I=0;I<100;++I) Player->MoveDiver(FVector(8,0,0));
    Check(Player->GetActorLocation().Z<Base.Z+71,TEXT("Holding against a tall wall cannot climb it"));
    for (int32 I=0;I<60;++I) Player->MoveDiver(FVector(-8,0,0));
    Check(Player->GetActorLocation().X<Base.X+20,TEXT("Backing away releases contact without sticking"));
    Player->SetActorLocation(Base+FVector(0,0,70));
    Player->MoveDiver(FVector(2000,0,0));
    Check(Player->GetActorLocation().X<Base.X+246,TEXT("Large frame displacement cannot tunnel through a thin wall"));
    Player->SetActorLocation(Base+FVector(270,0,70));
    Player->MoveDiver(FVector(-50,0,0));
    FCollisionQueryParams Query;
    Query.AddIgnoredActor(Player);
    Check(!GetWorld()->OverlapBlockingTestByChannel(Player->GetActorLocation(),FQuat::Identity,ECC_Pawn,
        FCollisionShape::MakeSphere(35),Query),TEXT("An initial shallow overlap can resolve without remaining trapped"));
    Wall->SetActorEnableCollision(false);
    Box(FVector(250,0,15),FVector(120,200,15));
    Player->SetActorLocation(Base+FVector(0,0,70));
    for (int32 I=0;I<30;++I) Player->MoveDiver(FVector(8,0,0));
    Local=Player->GetActorLocation()-Base;
    Check(Local.X>200 && FMath::Abs(Local.Z-100)<1,TEXT("A supported low step remains traversable"));
    Player->SetActorLocation(Base+FVector(0,-400,70));
    AActor* Corner=Box(FVector(200,-250,200),FVector(20,180,200));
    Box(FVector(0,-80,200),FVector(220,20,200));
    for (int32 I=0;I<60;++I) Player->MoveDiver(FVector(8,8,0));
    for (int32 I=0;I<40;++I) Player->MoveDiver(FVector(-8,-8,0));
    Local=Player->GetActorLocation()-Base;
    Check(Local.X<30 && Local.Y<-330,TEXT("Two-wall contact permits a diagonal escape"));
    Corner->SetActorEnableCollision(false);
    for (AActor* Actor:Fixtures) Actor->Destroy();
    Fixtures.Reset();
    auto FloorPosition=[&](FVector Position,const FAbyssCityInterior& Room)
    {
        FCollisionQueryParams GroundQuery;
        GroundQuery.AddIgnoredActor(Player);
        GroundQuery.AddIgnoredActor(Room.Roof);
        GroundQuery.AddIgnoredActor(Room.UpperStorey);
        FHitResult Floor;
        // Probe the ground route, rather than spawning on a lobby canopy above its door.
        if (GetWorld()->LineTraceSingleByChannel(Floor,FVector(Position.X,Position.Y,150),
            FVector(Position.X,Position.Y,-500),ECC_WorldStatic,GroundQuery) && Floor.ImpactNormal.Z>.65f)
            Position.Z=Floor.ImpactPoint.Z+70;
        return Position;
    };
    auto MoveTo=[&](const FVector& Destination)
    {
        const int32 Limit=FMath::CeilToInt(FVector::Dist2D(Player->GetActorLocation(),Destination)/8)+80;
        for (int32 I=0;I<Limit && FVector::Dist2D(Player->GetActorLocation(),Destination)>9;++I)
            Player->MoveDiver((Destination-Player->GetActorLocation()).GetSafeNormal2D()*8.f);
        return FVector::Dist2D(Player->GetActorLocation(),Destination)<15;
    };
    int32 Rooms=0;
    for (const auto& Room:CityInteriors)
    {
        if (Room.Roof->ActorHasTag(TEXT("AbyssInterior_SeaCave"))) continue;
        const auto* Cache=Sites.FindByPredicate([&](const FAbyssSite& Site){return Site.InteriorRoof==Room.Roof;});
        if (!Cache)
        {
            UE_LOG(LogTemp,Display,TEXT("MOVEMENT_ROOM_NO_CACHE %s"),*Room.Roof->GetName());
            continue;
        }
// [AI: ChatGPT] 시작 - 종합 검수 입구·기존 검사 호환 수정
        const FVector Forward=(Room.Center-Room.Entrance).GetSafeNormal2D();
// [AI] 끝
        const FVector Right(-Forward.Y,Forward.X,0);
        const float Reach=FMath::Abs(Forward.X)*Room.Extent.X+FMath::Abs(Forward.Y)*Room.Extent.Y;
        const float Width=FMath::Abs(Right.X)*Room.Extent.X+FMath::Abs(Right.Y)*Room.Extent.Y;
        const FVector Outside=FloorPosition(Room.Center-Forward*(Reach+180),Room);
        const FVector Inside=FloorPosition(Room.Center,Room);
        Player->SetActorLocation(Outside);
        const bool Entered=MoveTo(Inside);
        UE_LOG(LogTemp,Display,TEXT("MOVEMENT_ROOM %s center=%s extent=%s forward=%s outside=%s inside=%s reached=%s"),
            *Room.Roof->GetName(),*Room.Center.ToString(),*Room.Extent.ToString(),*Forward.ToString(),
            *Outside.ToString(),*Inside.ToString(),*Player->GetActorLocation().ToString());
        UpdateBuilding();
        Check(Entered && Room.bInside,*FString::Printf(TEXT("%s: actual movement enters through the doorway"),*Room.Roof->GetName()));
        const bool Left=MoveTo(Outside);
        UpdateBuilding();
        Check(Left && !Room.bInside,*FString::Printf(TEXT("%s: movement exits and restores its exterior"),*Room.Roof->GetName()));
        for (float Side:{-1.f,1.f})
        {
            Player->SetActorLocation(FloorPosition(Room.Center-Forward*(Reach+90)+Right*(Width*.7f*Side),Room));
            const FVector RubStart=Player->GetActorLocation();
            FHitResult Surface;
            FCollisionQueryParams RubQuery;RubQuery.AddIgnoredActor(Player);
            GetWorld()->SweepSingleByChannel(Surface,RubStart,RubStart+Forward*500,FQuat::Identity,ECC_Pawn,
                FCollisionShape::MakeSphere(36),RubQuery);
            for (int32 I=0;I<40;++I) Player->MoveDiver(Forward*8+Right*(FMath::Min(2.f,Width*.002f)*Side));
            const float Contact=FVector::DotProduct(Player->GetActorLocation()-Room.Center,Forward);
            UE_LOG(LogTemp,Display,TEXT("MOVEMENT_WALL %s side=%.0f start=%s obstacle=%s point=%s normal=%s end=%s"),
                *Room.Roof->GetName(),Side,*RubStart.ToString(),*GetNameSafe(Surface.GetActor()),*Surface.ImpactPoint.ToString(),
                *Surface.ImpactNormal.ToString(),*Player->GetActorLocation().ToString());
            const float WallPlane=FVector::DotProduct(Surface.ImpactPoint-Room.Center,Forward);
            // Bevelled facade details can end before the straight sweep's impact plane.
            const bool Clear=!GetWorld()->OverlapBlockingTestByChannel(Player->GetActorLocation(),FQuat::Identity,
                ECC_Pawn,FCollisionShape::MakeSphere(35),RubQuery);
            Check(Surface.bBlockingHit && Contact<=WallPlane-24 && Clear,
                *FString::Printf(TEXT("%s: diagonal wall rubbing stays outside"),*Room.Roof->GetName()));
            for (int32 I=0;I<30;++I) Player->MoveDiver(-Forward*8);
            Check(FVector::DotProduct(Player->GetActorLocation()-Room.Center,Forward)<Contact-150,
                *FString::Printf(TEXT("%s: reversing releases wall contact"),*Room.Roof->GetName()));
        }
        ++Rooms;
    }
    UE_LOG(LogTemp,Display,TEXT("MOVEMENT_ROOMS_CHECKED %d"),Rooms);
    Check(Rooms>=20,TEXT("All authored bank, market, warehouse and lobby interiors exercised"));
    TArray<TSharedPtr<FJsonValue>> AccessChanges;
    for(int32 Index:{69,70,71})if(Sites.IsValidIndex(Index))
    {
        const FVector Start(-560,19100,74);Player->SetActorLocation(Start);TArray<FVector> Path;
        const bool Found=FindRoutePath(Player,Start,Sites[Index].Position,Path);
        UE_LOG(LogTemp,Display,TEXT("ACCESS_PROBE site=%d at=%s actor=%s path=%d points=%d"),Index,*Sites[Index].Position.ToString(),*GetNameSafe(Sites[Index].Visual),Found,Path.Num());
        if(Index==71)continue;
        auto& Site=Sites[Index];FCollisionQueryParams Q;Q.AddIgnoredActor(Player);Q.AddIgnoredActor(Site.Visual);Q.AddIgnoredActor(Site.OpenedVisual);
        if(Found)
        {
            bool Walked=true;for(const FVector& Stop:Path)if(!MoveTo(Stop)){Walked=false;break;}
            UpdateBuilding();
            Check(Walked&&InteractionTarget()==Index,*FString::Printf(TEXT("Wreck cache %d is reached by actual movement and can be interacted with"),Index));
        }
        bool Reachable=Found;FVector Destination=Site.CacheAnchor;
        if(!Found)for(float Radius:{250.f,400.f,550.f,700.f})
        {
            for(int32 I=0;I<16;++I)
            {
                FVector At=Site.CacheAnchor+FRotator(0,I*22.5f,0).Vector()*Radius;FHitResult Floor;
                if(!GetWorld()->LineTraceSingleByChannel(Floor,FVector(At.X,At.Y,160),FVector(At.X,At.Y,-100),ECC_WorldStatic,Q)||Floor.ImpactNormal.Z<.9f)continue;
                At.Z=Floor.ImpactPoint.Z;
                if(GetWorld()->OverlapBlockingTestByChannel(At+FVector(0,0,45),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeBox(FVector(70,70,40)),Q))continue;
                if(!FindRoutePath(Player,Start,At+FVector(0,0,70),Path))continue;
                Destination=At;Reachable=true;break;
            }
            if(Reachable)break;
        }
        Check(Reachable,*FString::Printf(TEXT("Wreck cache %d has a reachable floor or relocation candidate"),Index));
        if(Reachable)
        {
            auto XYZ=[](FVector V){TArray<TSharedPtr<FJsonValue>> A;for(double N:{V.X,V.Y,V.Z})A.Add(MakeShared<FJsonValueNumber>(N));return A;};
            auto Row=MakeShared<FJsonObject>();Row->SetNumberField(TEXT("site"),Index);Row->SetStringField(TEXT("actor"),GetNameSafe(Site.Visual));Row->SetStringField(TEXT("opened"),GetNameSafe(Site.OpenedVisual));
            Row->SetArrayField(TEXT("before"),XYZ(Site.CacheAnchor));Row->SetArrayField(TEXT("after"),XYZ(Destination));Row->SetBoolField(TEXT("already_reachable"),Found);AccessChanges.Add(MakeShared<FJsonValueObject>(Row));
        }
    }
    auto Access=MakeShared<FJsonObject>();Access->SetArrayField(TEXT("changes"),AccessChanges);FString AccessJson;FJsonSerializer::Serialize(Access,TJsonWriterFactory<>::Create(&AccessJson));
    const FString AccessFolder=FPaths::ProjectSavedDir()/TEXT("Automation/Review/CacheAccess");IFileManager::Get().MakeDirectory(*AccessFolder,true);
    FFileHelper::SaveStringToFile(AccessJson,*(AccessFolder/TEXT("plan.json")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    FAbyssHunter* Swimmer=ExtraHunters.FindByPredicate([](const FAbyssHunter& Entry)
    {
        return Entry.Actor->ActorHasTag(TEXT("AbyssWreckResident"));
    });
    Check(Swimmer!=nullptr,TEXT("A shipwreck swimmer is available for pursuit verification"));
    if (Swimmer)
    {
        const FVector Original=Swimmer->Actor->GetActorLocation();
        const FVector OriginalHome=ExplorationHomes.FindChecked(Swimmer->Actor);
        Swimmer->Actor->SetActorLocation(Base);
        ExplorationHomes[Swimmer->Actor]=Base;
        Box(FVector(300,0,0),FVector(20,500,300));
        Player->SetActorLocation(Base+FVector(600,0,0));
        FCollisionQueryParams EnemyQuery;
        EnemyQuery.AddIgnoredActor(Player);EnemyQuery.AddIgnoredActor(Swimmer->Actor);
        float Recall=3;FVector Known=Player->GetActorLocation();int32 Route=0;
        bool Clear=true;DamageCooldown=100.f;bHidden=false;bLight=true;
        for (int32 I=0;I<300;++I)
        {
            TickHunter(Swimmer->Actor,Swimmer->Light,Recall,Known,Route,.05f,true);
            Clear&=!GetWorld()->OverlapBlockingTestByChannel(Swimmer->Actor->GetActorLocation(),FQuat::Identity,ECC_Pawn,
                FCollisionShape::MakeSphere(59),EnemyQuery);
        }
        Check(Clear,TEXT("Pursuit never places the swimmer inside a blocking wall"));
        Check(FVector::Dist2D(Swimmer->Actor->GetActorLocation(),Player->GetActorLocation())<200,
            TEXT("The swimmer navigates around a blocking wall to reach its target"));
        Check(FVector::Dist2D(Swimmer->Actor->GetActorLocation(),Base)<=1001,
            TEXT("Wall avoidance stays within the swimmer habitat"));
        Swimmer->Actor->SetActorLocation(Original);
        ExplorationHomes[Swimmer->Actor]=OriginalHome;
        for (AActor* Actor:Fixtures) Actor->Destroy();
        Fixtures.Reset();
    }
    // Opposing large swimmers must pass each other instead of stopping forever at their body clearance.
    TArray<AActor*> Pair;
    for(const auto& H:ExtraHunters)if(H.Actor&&H.Actor->ActorHasTag(TEXT("EscapeSeaAdditionalHunter"))&&Pair.Num()<2)Pair.Add(H.Actor);
    Check(Pair.Num()==2,TEXT("Two added swimmers are available for reciprocal avoidance"));
    if(Pair.Num()==2)
    {
        const auto HomesBefore=ExplorationHomes;
        const FVector BeforeA=Pair[0]->GetActorLocation(),BeforeB=Pair[1]->GetActorLocation();
        const bool HiddenBefore=bHidden;const bool LightBefore=bLight;
        bHidden=true;bLight=false;Player->bSprinting=false;DamageCooldown=1000;
        Player->SetActorLocation(Base+FVector(0,3000,0));
        for(int32 I=0;I<2;++I){const FVector At=Base+FVector(I?700:-700,0,0);Pair[I]->SetActorLocationAndRotation(At,FRotator(0,I?90.f:-90.f,0));ExplorationHomes.Add(Pair[I],At);}
        float Minimum=MAX_flt,HeadAlignment=1;
        for(int32 Step=0;Step<600;++Step)for(int32 I=0;I<2;++I)
        {
            auto* H=ExtraHunters.FindByPredicate([&](const FAbyssHunter& Item){return Item.Actor==Pair[I];});
            float Recall=3;FVector Known=Base+FVector(I?-700:700,0,0);int32 Route=0;
            const FVector Before=Pair[I]->GetActorLocation();
            TickHunter(Pair[I],H->Light,Recall,Known,Route,.05f,false);
            const FVector Delta=Pair[I]->GetActorLocation()-Before;
            if(Step>=20&&Step<=40&&Delta.Size2D()>1)HeadAlignment=FMath::Min(HeadAlignment,float(FVector::DotProduct(Pair[I]->GetActorRightVector(),Delta.GetSafeNormal2D())));
            Minimum=FMath::Min(Minimum,float(FVector::Dist2D(Pair[0]->GetActorLocation(),Pair[1]->GetActorLocation())));
        }
        Check(Pair[0]->GetActorLocation().X>Base.X&&Pair[1]->GetActorLocation().X<Base.X,TEXT("Opposing swimmers make forward progress past one another"));
        Check(Minimum>=300,TEXT("Opposing swimmers retain separated bodies throughout the crossing"));
        float BodyClearance=35;
        for(AActor* Actor:Pair){auto* Mesh=Actor->FindComponentByClass<USkeletalMeshComponent>();const auto E=Mesh->GetSkeletalMeshAsset()->GetBounds().BoxExtent,Scale=Mesh->GetComponentScale().GetAbs();BodyClearance+=FVector2D(E.X*Scale.X,E.Y*Scale.Y).Size();}
        Check(Minimum>=BodyClearance-.5f,TEXT("Opposing swimmers retain clearance for their complete rotated body bounds"));
        Check(HeadAlignment>.5f,TEXT("Imported swimmers face along travel instead of sliding sideways"));
        Pair[0]->SetActorLocation(BeforeA);Pair[1]->SetActorLocation(BeforeB);ExplorationHomes=HomesBefore;
        bHidden=HiddenBefore;bLight=LightBefore;
    }
    auto* Cave=ExtraHunters.FindByPredicate([](const FAbyssHunter& H){return H.Actor&&H.Actor->ActorHasTag(TEXT("AbyssCaveResident"));});
    Check(Cave!=nullptr,TEXT("A real cave resident is available for return verification"));
    if(Cave)
    {
        const FTransform Original=Cave->Actor->GetActorTransform();const FVector OldHome=ExplorationHomes.FindChecked(Cave->Actor);
        const auto OldPatrols=CavePatrols;const bool OldHidden=bHidden,OldSprint=Player->bSprinting;
        auto* Skin=Cave->Actor->FindComponentByClass<USkeletalMeshComponent>();
        const auto Bounds=Skin->GetSkeletalMeshAsset()->GetBounds();const FVector Scale=Skin->GetComponentScale().GetAbs();
        const float Lift=5.f-(Bounds.Origin.Z-Bounds.BoxExtent.Z)*Scale.Z;
        const FVector CaveBase=Base+FVector(8000,0,0),Home=CaveBase+FVector(0,0,Lift);
        Box(FVector(8000,0,-25),FVector(1600,1600,25));
        Cave->Actor->SetActorLocation(Home+FVector(1200,0,0));ExplorationHomes[Cave->Actor]=Home;CavePatrols.Remove(Cave->Actor);
        bHidden=true;Player->bSprinting=false;Player->SetActorLocation(Home+FVector(0,-2200,70));
        float Recall=.01f,MaximumStep=0;FVector Known=Home;int32 Route=0;bool Clear=true;
        FCollisionQueryParams CaveQuery;CaveQuery.AddIgnoredActor(Player);CaveQuery.AddIgnoredActor(Cave->Actor);
        for(int32 Step=0;Step<20;++Step)
        {
            const FVector Before=Cave->Actor->GetActorLocation();TickHunter(Cave->Actor,Cave->Light,Recall,Known,Route,.05f,false);
            MaximumStep=FMath::Max(MaximumStep,float(FVector::Dist2D(Before,Cave->Actor->GetActorLocation())));
            const FVector Center=Cave->Actor->GetActorLocation()+Skin->GetComponentQuat().RotateVector(Bounds.Origin*Scale);
            Clear&=!GetWorld()->OverlapBlockingTestByChannel(Center,Skin->GetComponentQuat(),ECC_Pawn,FCollisionShape::MakeBox(Bounds.BoxExtent*Scale),CaveQuery);
        }
        Check(FVector::Dist2D(Cave->Actor->GetActorLocation(),Home)<1180,TEXT("Cave resident beyond all local patrol candidates still returns toward home"));
        Check(MaximumStep<=7.1f&&Clear,TEXT("Cave return keeps patrol speed and full body collision clearance"));
        Cave->Actor->SetActorTransform(Original);ExplorationHomes[Cave->Actor]=OldHome;CavePatrols=OldPatrols;bHidden=OldHidden;Player->bSprinting=OldSprint;
    }
    // [AI: ChatGPT] 시작 - 격자와 어긋난 좁은 문 회귀 검사
    const FVector NavBase=Base+FVector(0,5000,0);
    Box(FVector(0,5000,-25),FVector(1500,1500,25));
    Box(FVector(0,4740,150),FVector(20,200,300));
    Box(FVector(0,5360,150),FVector(20,250,300));
    FAbyssCityInterior NavRoom;NavRoom.Center=NavBase+FVector(500,50,200);NavRoom.Extent=FVector(500,1000,200);NavRoom.Entrance=NavBase+FVector(0,50,70);
    CityInteriors.Add(NavRoom);Player->SetActorLocation(NavBase+FVector(-550,-40,70));
    TArray<FVector> DoorPath;
    const bool FoundDoor=FindRoutePath(Player,Player->GetActorLocation(),NavBase+FVector(550,50,70),DoorPath);
    Check(FoundDoor && DoorPath.Num()>=3,TEXT("Review route crosses a narrow doorway between grid rows"));
    bool ClearDoor=FoundDoor;FVector Prev=Player->GetActorLocation();FCollisionQueryParams NavQuery;NavQuery.AddIgnoredActor(Player);
    for(const FVector& Stop:DoorPath){FHitResult H;ClearDoor&=!GetWorld()->SweepSingleByChannel(H,Prev,Stop,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(40),NavQuery);Prev=Stop;}
    Check(ClearDoor,TEXT("Every generated doorway segment is collision clear"));
    Check(!ReviewSegmentClear(Player,NavBase+FVector(-60,-75,70),NavBase+FVector(180,50,70)),TEXT("Do not cut a doorway corner before reaching its waypoint"));
    Check(ReviewSegmentClear(Player,NavBase+FVector(-180,50,70),NavBase+FVector(180,50,70)),TEXT("Advance doorway waypoint after the next segment clears"));
    TArray<FVector> LowAnchorPath;
    const bool FoundLowAnchor=FindRoutePath(Player,Player->GetActorLocation(),NavBase+FVector(550,50,4),LowAnchorPath);
    Check(FoundLowAnchor && !LowAnchorPath.IsEmpty() && FMath::IsNearlyEqual(LowAnchorPath.Last().Z,NavBase.Z+70.,1.),TEXT("Below-floor interaction anchors project onto the walkable floor"));
    auto* Crate=Box(FVector(500,5500,150),FVector(45,45,150));
    FAbyssSite FixtureCache;FixtureCache.Kind=FAbyssSite::LootCache;FixtureCache.Position=NavBase+FVector(500,500,70);FixtureCache.Visual=Crate;
    const int32 CacheIndex=Sites.Add(FixtureCache);TArray<FVector> BesidePath;
    const bool FoundBeside=FindRoutePath(Player,Player->GetActorLocation(),FixtureCache.Position,BesidePath);
    Check(FoundBeside&&!BesidePath.IsEmpty()&&FVector::Dist(BesidePath.Last(),FixtureCache.Position)<125&&FVector::Dist2D(BesidePath.Last(),FixtureCache.Position)>90,TEXT("A blocked crate center routes to a visible interaction point beside it"));
    bool WalkedBeside=FoundBeside;for(const FVector& Stop:BesidePath)if(!MoveTo(Stop)){WalkedBeside=false;break;}
    Check(WalkedBeside&&InteractionTarget()==CacheIndex,TEXT("Actual collision movement reaches the beside-crate interaction point"));
    Sites.Pop();
    CityInteriors.Pop();for(AActor* Actor:Fixtures)Actor->Destroy();Fixtures.Reset();
    // [AI] 끝
    bSmokeTest=false;
    UE_LOG(LogTemp,Display,TEXT("MOVEMENT_TEST %s"),Passed ? TEXT("ALL PASSED") : TEXT("FAILED"));
    FPlatformMisc::RequestExitWithStatus(false,Passed ? 0 : 1);
}
