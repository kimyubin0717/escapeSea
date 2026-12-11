// [AI: ChatGPT] 시작 - 탐사 보조 드론 기능 구현
#include "Drone/AbyssDroneComponent.h"
// [AI] 끝
#include "Characters/AbyssDiver.h"
#include "Characters/AbyssBlendAnimInstance.h"
#include "Game/AbyssGameMode.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/SkinnedAssetCommon.h"
#include "Camera/CameraComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "InputCoreTypes.h"
#include "TimerManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "GameFramework/PlayerInput.h"
#include "UnrealClient.h"
#include "InputKeyEventArgs.h"
#include "Engine/Texture.h"

#include "Common/AbyssShared.h"

void AAbyssGameMode::BindCreatureAnimation(AActor* Creature)
{
    if (!Creature) return;
    if (Creature->ActorHasTag(TEXT("AbyssExplorationHunter")))
        ExplorationHomes.Add(Creature,Creature->GetActorLocation());
    auto* Mesh = Creature->FindComponentByClass<USkeletalMeshComponent>();
    if (!Mesh || !Mesh->GetSkeletalMeshAsset()) return;
    auto* Movement = Cast<UAnimSequence>(Mesh->AnimationData.AnimToPlay);
    if (!Movement) return;

    FString Prefix = Movement->GetOutermost()->GetName();
    const int32 Suffix = Prefix.Find(TEXT("_"), ESearchCase::CaseSensitive, ESearchDir::FromEnd);
    if (Suffix == INDEX_NONE) return;
    Prefix.LeftInline(Suffix + 1);

    FAbyssCreatureAnimation& Animation = CreatureAnimations.Add(Creature);
    Animation.Movement = Movement;
    Animation.Idle = LoadObject<UAnimSequence>(nullptr, *(Prefix + TEXT("Idle")));
    Animation.Search = LoadObject<UAnimSequence>(nullptr, *(Prefix + TEXT("Search")));
    const bool bBites = Movement->GetName().Contains(TEXT("_EEL_")) || Movement->GetName().Contains(TEXT("_GT_"));
    Animation.Attack = LoadObject<UAnimSequence>(nullptr, *(Prefix + (bBites ? TEXT("Bite") : TEXT("Attack"))));

    Mesh->SkinCacheUsage.Init(ESkinCacheUsage::Disabled, Mesh->GetSkeletalMeshAsset()->GetLODNum());
    Mesh->SetMobility(EComponentMobility::Movable);
    if (auto* Blend = UAbyssBlendAnimInstance::Ensure(Mesh)) Blend->Play(Movement, true, 0);
}

void AAbyssGameMode::UpdateCreatureAnimation(AActor* Creature, bool bMoving, bool bSearching, bool bAttacking)
{
    FAbyssCreatureAnimation* Animation = CreatureAnimations.Find(Creature);
    if (!Animation) return;
    // [AI: ChatGPT] 시작 - 종료된 게임의 지연 공격 전환 차단
    if(bEnded){bAttacking=false;Animation->AttackEnds=0;}
    // [AI] 끝
    auto* Mesh = Creature->FindComponentByClass<USkeletalMeshComponent>();
    if (!Mesh) return;

    if (bAttacking && Animation->Attack && Elapsed >= Animation->AttackEnds)
    {
        Animation->AttackEnds = Elapsed + Animation->Attack->GetPlayLength();
        if (auto* Blend = UAbyssBlendAnimInstance::Ensure(Mesh)) Blend->Play(Animation->Attack, false, .15f);
        return;
    }
    if (Elapsed < Animation->AttackEnds) return;

    UAnimSequence* Loop = Animation->Movement;
    // [AI: ChatGPT] 시작 - 움직이는 몬스터의 고정 자세 미끄러짐 방지
    if (!bMoving)
    {
        if (bSearching && Animation->Search) Loop = Animation->Search;
        else if (Animation->Idle) Loop = Animation->Idle;
    }
    // [AI] 끝

    // 대기·수색·이동 전환을 섞어 자세가 끊기지 않게 한다. 공격이 끝나면 Current가 공격이라 다시 반복 클립으로 섞인다.
    auto* Blend = UAbyssBlendAnimInstance::Ensure(Mesh);
    if (Loop && Blend && Blend->Current() != Loop)
        Blend->Play(Loop, true, .35f);
}
void AAbyssGameMode::SpawnCityHunters()
{
    TArray<AActor*> Lamps;
    UGameplayStatics::GetAllActorsWithTag(this,TEXT("EscapeSeaRoadLight"),Lamps);
    for(AActor* Lamp:Lamps)if(auto* Light=Lamp->FindComponentByClass<ULightComponent>())StreetLights.Add(Light);
    Patrol={FVector(0,-11000,100),FVector(12000,-11000,100),FVector(12000,0,100),FVector(12000,11000,100),FVector(0,11000,100),FVector(-12000,11000,100),FVector(-12000,0,100),FVector(-12000,-11000,100)};
    for (FVector& Point:Patrol) { Point.X*=CityScale; Point.Y*=CityScale; }
    TArray<FVector> Starts={FVector(-12000,0,100),FVector(12000,-11000,100),FVector(0,11000,100)};
    for (FVector& Point:Starts) { Point.X*=CityScale; Point.Y*=CityScale; }

    TArray<AActor*> AuthoredHunters;
    UGameplayStatics::GetAllActorsWithTag(this, TEXT("AbyssPatrolCreature"), AuthoredHunters);
    AuthoredHunters.Sort([](const AActor& A, const AActor& B){ return A.GetName()<B.GetName(); });
    const bool bUseAuthoredStarts=GetWorld()->GetMapName().EndsWith(TEXT("_Mk2")) && !AuthoredHunters.IsEmpty();
    if (bUseAuthoredStarts)
    {
        Starts.Reset(AuthoredHunters.Num());
        for (const AActor* Enemy : AuthoredHunters) Starts.Add(Enemy->GetActorLocation());
        TArray<FVector> Occupied;
        for(int32 I=0;I<AuthoredHunters.Num();++I)
            if(AuthoredHunters[I]->ActorHasTag(TEXT("AbyssExplorationHunter"))||AuthoredHunters[I]->ActorHasTag(TEXT("AbyssBobbitWorm")))Occupied.Add(Starts[I]);
        const APawn* Player=UGameplayStatics::GetPlayerPawn(this,0);
        FCollisionQueryParams Query;Query.AddIgnoredActor(Player);
        for(int32 I=0;I<AuthoredHunters.Num();++I)
        {
            AActor* Enemy=AuthoredHunters[I];
            if(Enemy->ActorHasTag(TEXT("AbyssExplorationHunter"))||Enemy->ActorHasTag(TEXT("AbyssBobbitWorm")))continue;
            if(Occupied.ContainsByPredicate([&](const FVector& At){return FVector::DistSquared2D(At,Starts[I])<FMath::Square(2500.f);}))
            {
                float Best=0;FVector Chosen=Starts[I];
                for(float X:{-18000.f,-12000.f,0.f,12000.f,18000.f})for(float Y:{-21000.f,-14500.f,-8500.f,-4500.f,4500.f,8500.f,14500.f,21000.f})
                {
                    FVector Spot(X*CityScale,Y*CityScale,95);float Gap=MAX_flt;
                    for(const FVector& At:Occupied)Gap=FMath::Min(Gap,float(FVector::DistSquared2D(At,Spot)));
                    if(Gap<=FMath::Max(Best,FMath::Square(2500.f)))continue;
                    if(Player&&FVector::DistSquared2D(Spot,Player->GetActorLocation())<FMath::Square(4000.f))continue;
                    if(Sites.ContainsByPredicate([&](const FAbyssSite& S){return FVector::DistSquared2D(S.Position,Spot)<FMath::Square(900.f);}))continue;
                    if(CityInteriors.ContainsByPredicate([&](const FAbyssCityInterior& R){const FVector D=Spot-R.Center;return (FMath::Abs(D.X)<R.Extent.X+200&&FMath::Abs(D.Y)<R.Extent.Y+200)||FVector::DistSquared2D(Spot,R.Entrance)<FMath::Square(900.f);}))continue;
                    FHitResult Floor;Query.AddIgnoredActor(Enemy);
                    if(!GetWorld()->LineTraceSingleByChannel(Floor,Spot+FVector(0,0,100),Spot-FVector(0,0,300),ECC_WorldStatic,Query)||Floor.ImpactNormal.Z<.65f||Floor.ImpactPoint.Z>25)continue;
                    if(GetWorld()->OverlapBlockingTestByChannel(Spot,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(80),Query))continue;
                    Spot.Z=Floor.ImpactPoint.Z+(Enemy->ActorHasTag(TEXT("AbyssBenthicHunter"))?5:95);
                    Best=Gap;Chosen=Spot;
                }
                Starts[I]=Chosen;
                UE_LOG(LogTemp,Display,TEXT("HUNTER_SPAWN_DISTRIBUTED %s %s"),*Enemy->GetName(),*Chosen.ToString());
            }
            Occupied.Add(Starts[I]);
        }
    }
    const bool bRandomSpawns=!bUseAuthoredStarts && GetWorld()->GetMapName().Contains(TEXT("Streetscape"));
    if (bRandomSpawns)
    {
        FVector PlayerStart(6000,3500,74);
        TArray<AActor*> StartMarkers;
        UGameplayStatics::GetAllActorsWithTag(this,TEXT("AbyssPlayerSpawn"),StartMarkers);
        if (!StartMarkers.IsEmpty()) PlayerStart=StartMarkers[0]->GetActorLocation();

        TArray<FVector> Candidates;
        const int32 Avenues[]={-18000,-12000,0,12000,18000};
        const int32 Along[]={-22000,-14500,-8500,-4500,4500,8500,14500,22000};
        const int32 CrossStreets[]={-17000,-11000,0,11000,17000};
        for (int32 X:Avenues) for (int32 Y:Along) Candidates.Emplace(X,Y,95);
        for (int32 Y:CrossStreets) for (int32 X:Along) Candidates.Emplace(X,Y,95);

        TArray<FVector> Chosen;
        int32 DistrictCounts[4]={};
        FCollisionQueryParams Query;
        if (const APawn* Player=UGameplayStatics::GetPlayerPawn(this,0)) Query.AddIgnoredActor(Player);
        const FCollisionShape Clearance=FCollisionShape::MakeSphere(60);
        const int32 HunterCount=RoamingKraken ? 9 : 6;
        while (!Candidates.IsEmpty() && Chosen.Num()<HunterCount)
        {
            const int32 Pick=FMath::RandRange(0,Candidates.Num()-1);
            const FVector Spot=Candidates[Pick];
            Candidates.RemoveAtSwap(Pick);
            const int32 District = (Spot.X >= 0 ? 1 : 0) + (Spot.Y >= 0 ? 2 : 0);
            if (DistrictCounts[District] >= (HunterCount+3)/4 ||
                FVector::DistSquared2D(Spot,PlayerStart)<FMath::Square(3000.f)) continue;
            const bool bNearEntrance = CityInteriors.ContainsByPredicate([&](const FAbyssCityInterior& Room)
            {
                if (!Room.UpperStorey) return false;
                const FVector Forward = Room.Roof->GetActorForwardVector();
                const float Reach = FMath::Abs(Forward.X)*Room.Extent.X + FMath::Abs(Forward.Y)*Room.Extent.Y;
                return FVector::DistSquared2D(Spot, Room.Center - Forward*(Reach+120.f)) < FMath::Square(750.f);
            });
            if (bNearEntrance) continue;
            if (Chosen.ContainsByPredicate([&](const FVector& Other){return FVector::DistSquared2D(Spot,Other)<FMath::Square(2000.f);})) continue;
            if (Sites.ContainsByPredicate([&](const FAbyssSite& Site){return FVector::DistSquared2D(Spot,Site.Position)<FMath::Square(900.f);})) continue;
            FHitResult Floor;
            if (!GetWorld()->LineTraceSingleByChannel(Floor,Spot,Spot-FVector(0,0,145),ECC_WorldStatic,Query) ||
                Floor.ImpactNormal.Z<.65f || Floor.ImpactPoint.Z>25) continue;
            if (GetWorld()->OverlapBlockingTestByChannel(Spot,FQuat::Identity,ECC_Visibility,Clearance,Query) ||
                GetWorld()->OverlapBlockingTestByChannel(Spot,FQuat::Identity,ECC_Pawn,Clearance,Query)) continue;
            Chosen.Add(Spot);
            ++DistrictCounts[District];
        }
        if (!Chosen.IsEmpty()) Starts=MoveTemp(Chosen);
        if (Starts.Num()!=HunterCount) UE_LOG(LogTemp,Warning,TEXT("Only %d usable hunter starts found"),Starts.Num());
    }


    // [AI: ChatGPT] 시작 - 기존 수영 몬스터 두 마리의 안전한 추가 배치
    if(bUseAuthoredStarts)
    {
        AActor* Template=nullptr;
        for(AActor* A:AuthoredHunters)if(!A->ActorHasTag(TEXT("AbyssBenthicHunter"))&&!A->ActorHasTag(TEXT("AbyssBobbitWorm"))&&!A->ActorHasTag(TEXT("AbyssExplorationHunter"))){Template=A;break;}
        const APawn* Player=UGameplayStatics::GetPlayerPawn(this,0);FCollisionQueryParams Query;Query.AddIgnoredActor(Player);
        for(FVector Spot:{FVector(-12000,4500,95),FVector(12000,-4500,95),FVector(-12000,-4500,95),FVector(12000,4500,95),FVector(-18000,14500,95),FVector(18000,-14500,95),FVector(-12000,19500,95),FVector(12000,17500,95),FVector(-18000,-19500,95),FVector(18000,19500,95),FVector(0,-21500,95),FVector(0,20500,95)})
        {
            if(!Template||AdditionalPatrols>=6)break;Spot.X*=CityScale;Spot.Y*=CityScale;
            if(Player&&FVector::DistSquared2D(Spot,Player->GetActorLocation())<FMath::Square(4000.f))continue;
            if(Starts.ContainsByPredicate([&](const FVector& At){return FVector::DistSquared2D(At,Spot)<FMath::Square(2500.f);}))continue;
            if(Sites.ContainsByPredicate([&](const FAbyssSite& S){return FVector::DistSquared2D(S.Position,Spot)<FMath::Square(900.f);}))continue;
            if(CityInteriors.ContainsByPredicate([&](const FAbyssCityInterior& R){const FVector D=Spot-R.Center;return (FMath::Abs(D.X)<R.Extent.X+200&&FMath::Abs(D.Y)<R.Extent.Y+200)||FVector::DistSquared2D(Spot,R.Entrance)<FMath::Square(900.f);}))continue;
            FHitResult Floor;if(!GetWorld()->LineTraceSingleByChannel(Floor,Spot+FVector(0,0,100),Spot-FVector(0,0,300),ECC_WorldStatic,Query)||Floor.ImpactNormal.Z<.65f)continue;
            Spot.Z=Floor.ImpactPoint.Z+95;
            if(GetWorld()->OverlapBlockingTestByChannel(Spot,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(80),Query))continue;
            FActorSpawnParameters Params;Params.Template=Template;
            if(AActor* Extra=GetWorld()->SpawnActor<AActor>(Template->GetClass(),Spot,Template->GetActorRotation(),Params))
            {Extra->SetActorScale3D(Template->GetActorScale3D());Extra->Tags.Add(TEXT("EscapeSeaAdditionalHunter"));AuthoredHunters.Add(Extra);Starts.Add(Spot);++AdditionalPatrols;}
        }
        UE_LOG(LogTemp,Display,TEXT("ADDITIONAL_PATROLS %d safe extra swimmers"),AdditionalPatrols);
    }
    // [AI] 끝
    for (int32 I=0; I<Starts.Num(); ++I)
    {
        const FVector P=Starts[I];
        int32 FirstPatrol=I%Patrol.Num();
        if (bRandomSpawns || bUseAuthoredStarts)
        {
            FirstPatrol=0;
            for (int32 J=1;J<Patrol.Num();++J)
                if (FVector::DistSquared2D(P,Patrol[J])<FVector::DistSquared2D(P,Patrol[FirstPatrol])) FirstPatrol=J;
            UE_LOG(LogTemp,Display,TEXT("ABYSS_HUNTER_SPAWN %d: %s"),I,*P.ToString());
        }
        AActor* Enemy=nullptr;
        if (AuthoredHunters.IsValidIndex(I))
        {
            Enemy=AuthoredHunters[I];
            Enemy->SetActorLocation(P);
        }
        else
        {
            Enemy=Shape(FVector(P.X/Abyss::MapScale,P.Y/Abyss::MapScale,P.Z),FVector(1.6,0.8,0.65),FLinearColor(1,0.005,0.008),false,TEXT("Sphere"))->GetOwner();
        }
        UPointLightComponent* Light=NewObject<UPointLightComponent>(Enemy);
        Light->SetupAttachment(Enemy->GetRootComponent());
        Light->SetIntensity(4500); Light->SetAttenuationRadius(650);
        Light->SetLightColor(FLinearColor(1,0.015,0.03)); Light->RegisterComponent();
        if (Enemy->ActorHasTag(TEXT("AbyssExplorationHunter")))
        {
            Light->SetCastShadows(false);
            Light->SetIntensity(350);
            Light->SetAttenuationRadius(300);
        }
        if (I==0) { Hunter=Enemy; HunterLight=Light; PatrolIndex=FirstPatrol; }
        else { FAbyssHunter H; H.Actor=Enemy; H.Light=Light; H.PatrolIndex=FirstPatrol; ExtraHunters.Add(H); }
    }
    BindCreatureAnimation(Hunter);
    for (const FAbyssHunter& Enemy : ExtraHunters) BindCreatureAnimation(Enemy.Actor);
    BindCreatureAnimation(RoamingKraken);
    auto KeepOutside=[&](AActor* A){if(!A)return;FVector Center,Extent;A->GetActorBounds(false,Center,Extent);const FVector At=RepairBayOutside(A->GetActorLocation(),FMath::Max(Extent.X,Extent.Y)+100.f);A->SetActorLocation(At);if(ExplorationHomes.Contains(A))ExplorationHomes[A]=At;};
    KeepOutside(Hunter);KeepOutside(RoamingKraken);for(auto& E:ExtraHunters)KeepOutside(E.Actor);
    for (int32 I=Starts.Num(); I<AuthoredHunters.Num(); ++I) AuthoredHunters[I]->Destroy();
    BuildKrakenRoute();
    UE_LOG(LogTemp,Display,TEXT("ABYSS_CITY_READY: %.0fm city, %d interaction sites, %d authored hunters active."),500*CityScale,Sites.Num(),FMath::Min(Starts.Num(),AuthoredHunters.Num()));
}

// Lit street lamps draw a brief investigation, without revealing the player's position.
bool AAbyssGameMode::StreetLightTarget(AActor* Enemy,FVector& Target)
{
    if(!Enemy||Enemy->ActorHasTag(TEXT("AbyssBobbitWorm"))||ExplorationHomes.Contains(Enemy))return false;
    auto& Interest=StreetLightInterests.FindOrAdd(Enemy);
    auto Active=[](ULightComponent* L){return L&&L->IsVisible()&&L->Intensity>0&&!L->GetOwner()->IsHidden();};
    if(Interest.Light.IsValid()&&(!Active(Interest.Light.Get())||Elapsed>=Interest.Until))
    {Interest.Light.Reset();Interest.NextCheck=Elapsed+12.f+(GetTypeHash(Enemy->GetFName())%7);}
    if(!Interest.Light.IsValid()&&Elapsed>=Interest.NextCheck)
    {
        Interest.NextCheck=Elapsed+.75f;
        float Nearest=FMath::Square(1800.f);
        FCollisionQueryParams Q;Q.AddIgnoredActor(Enemy);
        for(auto Candidate:StreetLights)
        {
            auto* L=Candidate.Get();if(!Active(L))continue;
            const float Distance=FVector::DistSquared2D(Enemy->GetActorLocation(),L->GetComponentLocation());
            if(Distance>=Nearest)continue;
            int32 Occupied=0;for(const auto& Pair:StreetLightInterests)
                Occupied+=Pair.Key!=Enemy&&Pair.Value.Light==Candidate&&Pair.Value.Until>Elapsed;
            if(Occupied>=2)continue;
            Q.AddIgnoredActor(L->GetOwner());
            if(GetWorld()->LineTraceTestByChannel(Enemy->GetActorLocation()+FVector(0,0,65),L->GetComponentLocation(),ECC_Visibility,Q))continue;
            Interest.Light=L;Nearest=Distance;
        }
        if(Interest.Light.IsValid())Interest.Until=Elapsed+12.f;
    }
    auto* L=Interest.Light.Get();if(!L)return false;
    const FVector Direction=L->GetForwardVector(),Position=L->GetComponentLocation();
    Target=Position;
    if(Direction.Z<-.1f)Target+=Direction*((Position.Z-Enemy->GetActorLocation().Z)/-Direction.Z);
    Target.Z=Enemy->GetActorLocation().Z;
    return true;
}

bool AAbyssGameMode::PlayerLightVisible(AActor* Observer,const FVector& Eye,float Range) const
{
    const auto* P=Cast<AAbyssDiver>(UGameplayStatics::GetPlayerPawn(this,0));
    if(!P||!bLight||BatteryRemaining<=0||bHidden||!P->Flashlight||!P->Flashlight->IsVisible())return false;
    const FVector Source=P->Flashlight->GetComponentLocation();
    if(FVector::DistSquared(Eye,Source)>FMath::Square(Range))return false;
    FCollisionQueryParams Q;Q.AddIgnoredActor(P);Q.AddIgnoredActor(Observer);
    return !GetWorld()->LineTraceTestByChannel(Eye,Source,ECC_Visibility,Q);
}

bool AAbyssGameMode::FlashlightOnEnemy(AActor* Enemy,const FVector& Eye) const
{
    // 손전등 원뿔 가운데(±26°)에 들어오고 가려지지 않은 괴물만 '비추는 중'으로 본다.
    const auto* P=Cast<AAbyssDiver>(UGameplayStatics::GetPlayerPawn(this,0));
    if(!P||!PlayerLightVisible(Enemy,Eye,FlashStunRange))return false;
    const FVector Source=P->Flashlight->GetComponentLocation();
    return FVector::DotProduct(P->Flashlight->GetForwardVector(),(Eye-Source).GetSafeNormal())>FMath::Cos(FMath::DegreesToRadians(FlashStunCone));
}

void AAbyssGameMode::TickHunter(AActor* Enemy,UPointLightComponent* Light,float& EnemyMemory,FVector& Known,int32& Route,float Dt,bool bRepairing)
{
    APawn* P=UGameplayStatics::GetPlayerPawn(this,0);
    if (!P || !Enemy || !Light || bEnded || Patrol.IsEmpty()) return;
    AAbyssDiver* Diver=Cast<AAbyssDiver>(P);
    FVector HP=Enemy->GetActorLocation(), DP=P->GetActorLocation();
    float Distance=FVector::Dist2D(HP,DP);
    const FVector* Home = ExplorationHomes.Find(Enemy);
    if (Home && Distance>6000.f) { Light->SetVisibility(false); EnemyMemory=0; return; }
    FCollisionQueryParams Query;
    Query.AddIgnoredActor(P);
    Query.AddIgnoredActor(Enemy);
    const bool bBenthic = Enemy->ActorHasTag(TEXT("AbyssBenthicHunter"));
    const FVector Eye = HP + FVector(0,0,bBenthic ? 55.f : 0.f);
    // ST-057 손전등 기절: 10초 비추면 5초 눈 멂(멈춤·플레이어 인식 불가), 배터리 10% 소모.
    FAbyssStun& Stun=FlashStuns.FindOrAdd(Enemy);
    if(Stun.Blind>0)
    {
        Stun.Blind=FMath::Max(0.f,Stun.Blind-Dt);EnemyMemory=0;
        if(DroneSupport)DroneSupport->NoiseInvestigators.Remove(Enemy);
        Light->SetIntensity(Home?120.f:900.f);
        UpdateCreatureAnimation(Enemy,false,true,false);
        return;
    }
    if(EscapePhase==0&&FlashlightOnEnemy(Enemy,Eye))Stun.Lit+=Dt;else Stun.Lit=FMath::Max(0.f,Stun.Lit-Dt*2.f);
    if(Stun.Lit>=FlashStunTime)
    {
        Stun.Lit=0;Stun.Blind=FlashBlindTime;EnemyMemory=0;
        BatteryRemaining=FMath::Max(0.f,BatteryRemaining-FlashlightDuration*FlashStunBatteryCost);
        Notify(TEXT("손전등 빛에 괴물이 눈이 멀었습니다 · 5초간 인식 불가 · 배터리 -10%"));
        UE_LOG(LogTemp,Display,TEXT("FLASH_STUN %s battery=%.1f"),*Enemy->GetName(),BatteryRemaining);
        return;
    }
// [AI: ChatGPT] 시작 - 탐사 보조 드론 기능 구현
    const bool bDroneLight=DroneSupport && DroneSupport->PlayerLightExposed();
    const bool bPlayerLight=PlayerLightVisible(Enemy,Eye);
    const float Vision=bPlayerLight?4800.f:bDroneLight?3000.f:1800.f;
// [AI] 끝
    const float HabitatRadius=Enemy->ActorHasTag(TEXT("AbyssCaveResident")) ? 600.f : 1000.f;
    const bool bProtected=CityInteriors.ContainsByPredicate([&](const FAbyssCityInterior& Room)
    {
        const FVector D=DP-Room.Center;
        return Room.bRefuge && FMath::Abs(D.X)<Room.Extent.X-20 && FMath::Abs(D.Y)<Room.Extent.Y-20 && D.Z<0 && D.Z>-1200;
    });
    // ST-062 사용자 요청: 손전등을 끄거나(드론 조명도 꺼진 상태) 해초에 숨으면 눈으로 찾지 못하고, 추적(어그로)이 바로 풀려 순찰로 돌아간다.
    // 소리(전력 질주·용접)와 드론 소음 유인은 그대로 듣는다.
    const bool bDark=(!bLight||BatteryRemaining<=0)&&!bDroneLight;
    const bool bConcealed=bHidden||bDark;
    const bool bSees=!bProtected && !bConcealed && Distance<Vision &&
        !GetWorld()->LineTraceTestByChannel(Eye,DP,ECC_Visibility,Query);
    if (Enemy->ActorHasTag(TEXT("AbyssBobbitWorm")))
    {
        // The worm stays rooted in the seabed while its upper body attacks.
        const bool bAttack = bSees && Distance < 180.f && FMath::Abs(HP.Z-DP.Z)<180.f && DamageCooldown <= 0.f;
        Alert = FMath::Max(Alert, bSees ? 0.7f : 0.f);
        UpdateCreatureAnimation(Enemy, false, bSees, bAttack);
        if (bAttack) DamageDiver(35);
        return;
    }
    bool bHears=!bProtected && ((Diver && Diver->bSprinting && Distance<3500.f) || (bRepairing && Distance<4500.f));
    const bool bNearEntry=!Home && CityInteriors.ContainsByPredicate([&](const FAbyssCityInterior& Room)
        { return !Room.bRefuge && FVector::DistSquared2D(DP,Room.Entrance)<FMath::Square(800.f); });
    if (bProtected) EnemyMemory=0.f;
// [AI: ChatGPT] 시작 - 탐사 보조 드론 기능 구현
    FVector DroneNoise=FVector::ZeroVector;
    const bool bDroneNoise=!bProtected && !bSees && !bHears && DroneSupport && DroneSupport->NoiseFor(Enemy,DroneNoise) &&
        (!Home || FVector::DistSquared2D(DroneNoise,*Home)<FMath::Square(HabitatRadius));
    if (bSees || bHears) { EnemyMemory=FMath::Max(EnemyMemory,bNearEntry ? 9.f : 3.f); Known=DP; DroneSupport->NoiseInvestigators.Remove(Enemy); }
    else if(bDroneNoise){EnemyMemory=3.f;Known=DroneNoise;DroneSupport->NoiseInvestigators.Add(Enemy);}
    else if(bConcealed&&!DroneSupport->NoiseInvestigators.Contains(Enemy))EnemyMemory=0.f; // 어둠·은신: 추적 즉시 해제
    else EnemyMemory=FMath::Max(0.f,EnemyMemory-Dt);
    if(EnemyMemory<=0)DroneSupport->NoiseInvestigators.Remove(Enemy);
// [AI] 끝
    bool bPursuing=EnemyMemory>0;
    const float PursuitRadius=bPursuing&&!DroneSupport->NoiseInvestigators.Contains(Enemy)?6000.f:HabitatRadius;
// [AI: ChatGPT] 시작 - 탐사 보조 드론 기능 구현
    bChasing|=bPursuing && !DroneSupport->NoiseInvestigators.Contains(Enemy);
// [AI] 끝
    Alert=FMath::Max(Alert,bPursuing ? 1.f : FMath::Clamp(1-Distance/(1700*Abyss::MapScale),0.f,0.7f));
    Route=FMath::Clamp(Route,0,Patrol.Num()-1);
    // A seabed hunter's origin is at its feet. Probe above the floor, along its body.
    const auto* BodyMesh=Enemy->FindComponentByClass<USkeletalMeshComponent>();
    const bool bCaveBody=Enemy->ActorHasTag(TEXT("AbyssCaveResident"))&&BodyMesh&&BodyMesh->GetSkeletalMeshAsset();
    FVector ProbeOffset(0,0,bBenthic?65.f:0.f),BodyLocalCenter=FVector::ZeroVector;
    FCollisionShape Probe=FCollisionShape::MakeSphere(60);FQuat ProbeRotation=FQuat::Identity;
    if(bCaveBody)
    {
        const auto B=BodyMesh->GetSkeletalMeshAsset()->GetBounds();const FVector Scale=BodyMesh->GetComponentScale().GetAbs();
        BodyLocalCenter=B.Origin*Scale;ProbeRotation=BodyMesh->GetComponentQuat();
        ProbeOffset=ProbeRotation.RotateVector(BodyLocalCenter);
        Probe=FCollisionShape::MakeBox(B.BoxExtent*Scale);
    }
    FVector Target = bPursuing ? Known : Patrol[Route];
    const bool bLampInterest=!bPursuing&&StreetLightTarget(Enemy,Target);
    if (Home)
    {
        const float Angle=(Route%4)*HALF_PI;
        const FVector LocalPatrol=*Home+FVector(FMath::Cos(Angle)*300.f,FMath::Sin(Angle)*300.f,0);
        Target=bPursuing ? *Home+(Known-*Home).GetClampedToMaxSize2D(PursuitRadius*.95f) : LocalPatrol;
        if(bCaveBody&&!bPursuing)
        {
            auto& PatrolState=CavePatrols.FindOrAdd(Enemy);
            if(Elapsed>=PatrolState.Refresh||FVector::DistSquared2D(HP,PatrolState.Goal)<FMath::Square(60.f))
            {
                PatrolState.Refresh=Elapsed+1.f;float Best=0;
                PatrolState.Goal=FVector::DistSquared2D(HP,*Home)>FMath::Square(HabitatRadius*.9f)?*Home:HP;
                const auto B=BodyMesh->GetSkeletalMeshAsset()->GetBounds();
                const float Lift=5.f-(B.Origin.Z-B.BoxExtent.Z)*BodyMesh->GetComponentScale().Z;
                for(int32 I=0;I<16;++I)
                {
                    FVector Candidate=HP+FRotator(0,(I+Route)*45.f,0).Vector()*(I<8?300.f:160.f);
                    if(FVector::DistSquared2D(Candidate,*Home)>FMath::Square(HabitatRadius*.9f))continue;
                    FHitResult Floor;
                    if(!GetWorld()->LineTraceSingleByChannel(Floor,Candidate+FVector(0,0,120),Candidate-FVector(0,0,500),ECC_WorldStatic,Query)||Floor.ImpactNormal.Z<.65f||FMath::Abs(Floor.ImpactPoint.Z+Lift-HP.Z)>45.f)continue;
                    Candidate.Z=Floor.ImpactPoint.Z+Lift;
                    if(GetWorld()->SweepTestByChannel(HP+ProbeOffset,Candidate+ProbeOffset,ProbeRotation,ECC_Pawn,Probe,Query)||GetWorld()->OverlapBlockingTestByChannel(Candidate+ProbeOffset,ProbeRotation,ECC_Pawn,Probe,Query))continue;
                    bool Occupied=false;for(const auto& Other:ExtraHunters)if(Other.Actor&&Other.Actor!=Enemy&&FVector::DistSquared2D(Candidate,Other.Actor->GetActorLocation())<FMath::Square(320.f)){Occupied=true;break;}
                    if(Occupied)continue;
                    const float Score=FVector::DistSquared2D(HP,Candidate);
                    if(Score>Best){Best=Score;PatrolState.Goal=Candidate;}
                }
            }
            Target=PatrolState.Goal;
        }
    }
    // Search a doorway near the last observed position, never follow an unseen player's live coordinates.
    if (!Home && bPursuing && !bSees)
        for (const FAbyssCityInterior& Room:CityInteriors)
        {
            if (Room.bRefuge || FVector::DistSquared2D(Known,Room.Entrance)>FMath::Square(800.f)) continue;
            const FVector D=HP-Room.Center;
            const bool Inside=FMath::Abs(D.X)<Room.Extent.X-20 && FMath::Abs(D.Y)<Room.Extent.Y-20;
            Target=Inside || FVector::DistSquared2D(HP,Room.Entrance)<FMath::Square(150.f) ? Room.Center : Room.Entrance;
            break;
        }
    Target.Z=HP.Z;
    if (FVector::Dist2D(HP,Target)<70 && !bPursuing) Route=(Route+1)%Patrol.Num();
    FVector Direction = (Target-HP).GetSafeNormal2D();
    if(bLampInterest&&FVector::DistSquared2D(HP,Target)<FMath::Square(180.f))Direction=FVector::ZeroVector;
    auto Radius=[](AActor* Actor)
    {
        auto* Mesh=Actor?Actor->FindComponentByClass<USkeletalMeshComponent>():nullptr;
        if(!Mesh||!Mesh->GetSkeletalMeshAsset())return 80.f;
        const FVector E=Mesh->GetSkeletalMeshAsset()->GetBounds().BoxExtent,Scale=Mesh->GetComponentScale().GetAbs();
        return float(FVector2D(E.X*Scale.X,E.Y*Scale.Y).Size());
    };
    const float BodyRadius=Radius(Enemy);
    // Separate bodies locally instead of sending every patrol to the same waypoint.
    if(!Direction.IsNearlyZero())
    {
        FVector Separation=FVector::ZeroVector;
        auto Separate=[&](AActor* Other)
        {
            if(!Other||Other==Enemy)return;
            const FVector Away=HP-Other->GetActorLocation();const float Gap=Away.Size2D();
            const float Space=BodyRadius+Radius(Other)+35.f;
            if(Gap>1&&Gap<Space+250)
            {
                const FVector Normal=Away.GetSafeNormal2D();
                const float Weight=FMath::Clamp((Space+250-Gap)/250.f,0.f,1.f);
                Separation+=(Normal+FVector(-Normal.Y,Normal.X,0)*.75f)*Weight;
            }
        };
        Separate(Hunter);for(const auto& Other:ExtraHunters)Separate(Other.Actor);
        Direction=(Direction+Separation*1.5f).GetSafeNormal2D();
    }
    const FVector ProbeStart=HP+ProbeOffset;
    const float LookAhead=Enemy->ActorHasTag(TEXT("AbyssCaveResident"))?80.f:230.f;
    auto Clear = [&](const FVector& Heading)
    {
        FVector End=HP+Heading*LookAhead;
        if(bCaveBody)
        {
            FHitResult Floor;
            const auto B=BodyMesh->GetSkeletalMeshAsset()->GetBounds();
            const float Lift=5.f-(B.Origin.Z-B.BoxExtent.Z)*BodyMesh->GetComponentScale().Z;
            if(!GetWorld()->LineTraceSingleByChannel(Floor,End+FVector(0,0,120),End-FVector(0,0,500),ECC_WorldStatic,Query)||Floor.ImpactNormal.Z<.65f||FMath::Abs(Floor.ImpactPoint.Z+Lift-HP.Z)>45.f)return false;
            End.Z=Floor.ImpactPoint.Z+Lift;
        }
        return !GetWorld()->SweepTestByChannel(ProbeStart,End+ProbeOffset,ProbeRotation,ECC_Pawn,Probe,Query);
    };
    if (!Direction.IsNearlyZero() && !Clear(Direction))
    {
        const FVector Desired=Direction;
        Direction=FVector::ZeroVector;
        const float Side=(GetTypeHash(Enemy->GetFName())&1) ? 1.f : -1.f;
        for (float Angle:{45.f,90.f,135.f,-45.f,-90.f,-135.f,180.f})
        {
            const FVector Candidate=Desired.RotateAngleAxis(Angle*Side,FVector::UpVector);
            if (Clear(Candidate)) { Direction=Candidate; break; }
        }
    }

    FVector Destination=HP+Direction*(bPursuing ? HunterPursuitSpeed : HunterPatrolSpeed)*Dt;
    if (Home)
    {
        // A returning resident may already be outside its patrol radius; never snap it home.
        const float LimitRadius=FMath::Max(PursuitRadius,float(FVector::Dist2D(HP,*Home)));
        const FVector Limit=*Home+(Destination-*Home).GetClampedToMaxSize2D(LimitRadius);
        Destination.X=Limit.X; Destination.Y=Limit.Y;
    }
    Destination.X=FMath::Clamp(Destination.X,-MapHalfExtent,MapHalfExtent);
    Destination.Y=FMath::Clamp(Destination.Y,-MapHalfExtent,MapHalfExtent);
    Destination=AvoidRepairBay(HP,Destination,BodyRadius);
    if (bBenthic)
    {
        FHitResult Floor;
        float Lift=5.f;
        const auto* Mesh=Enemy->FindComponentByClass<USkeletalMeshComponent>();
        if (Mesh && Mesh->GetSkeletalMeshAsset())
        {
            const auto Bounds=Mesh->GetSkeletalMeshAsset()->GetBounds();
            Lift-=(Bounds.Origin.Z-Bounds.BoxExtent.Z)*Mesh->GetComponentScale().Z;
        }
        if (GetWorld()->LineTraceSingleByChannel(Floor,Destination+FVector(0,0,120),Destination-FVector(0,0,500),ECC_WorldStatic,Query) &&
            Floor.ImpactNormal.Z>.65f && FMath::Abs(Floor.ImpactPoint.Z+Lift-HP.Z)<=45.f)
            Destination.Z=Floor.ImpactPoint.Z+Lift;
        else Destination=HP;
    }
    else Destination.Z=(Home ? Home->Z : 95.f)+FMath::Sin(Elapsed*2)*12.f;
    FHitResult Barrier;
    if (GetWorld()->SweepSingleByChannel(Barrier,ProbeStart,Destination+ProbeOffset,
        ProbeRotation,ECC_Pawn,Probe,Query))
        Destination=HP+(Destination-HP)*FMath::Max(0.f,Barrier.Time-.01f);
    if(bCaveBody&&GetWorld()->OverlapBlockingTestByChannel(Destination+ProbeOffset,ProbeRotation,ECC_Pawn,Probe,Query))Destination=HP;
    auto AvoidBody=[&](AActor* Other)
    {
        if(!Other||Other==Enemy)return;
        const float Gap=BodyRadius+Radius(Other)+35.f;
        const FVector At=Other->GetActorLocation();
        if(FVector::DistSquared2D(Destination,At)<FMath::Square(Gap)&&
            FVector::DistSquared2D(Destination,At)<FVector::DistSquared2D(HP,At))Destination=HP;
    };
    AvoidBody(Hunter);for(const auto& Other:ExtraHunters)AvoidBody(Other.Actor);
    // [AI: ChatGPT] 시작 - 프레임 속도에 독립적인 이동 동작 판정
    const bool bMoved=FVector::DistSquared(HP,Destination)>FMath::Square(5.f*Dt);
    // [AI] 끝
    HP=Destination;
    Enemy->SetActorLocation(HP);
    const bool bAttack = !bProtected && DamageCooldown <= 0.f && FVector::Dist2D(HP,DP)<110 && FMath::Abs(HP.Z-DP.Z)<180.f && (!bConcealed || EnemyMemory > 0) &&
        !GetWorld()->LineTraceTestByChannel(HP+FVector(0,0,bBenthic ? 55.f : 0.f), DP, ECC_Visibility, Query);
    const FVector Facing = bAttack ? (DP-HP).GetSafeNormal2D() : Direction;
    if (!Facing.IsNearlyZero())
    {
        const FString Model=BodyMesh&&BodyMesh->GetSkeletalMeshAsset()?BodyMesh->GetSkeletalMeshAsset()->GetName():FString();
        const bool ForwardY=Model==TEXT("SK_GiantIsopod")||Model==TEXT("SK_DeepSeaEel")||Model==TEXT("SK_Gigantura")||Model==TEXT("SK_GiantStarfish")||Model==TEXT("SK_SeaSpider");
        // These imported rigs face local +Y; keep their heads aligned with actual travel.
        const FRotator Rotation=FMath::RInterpTo(Enemy->GetActorRotation(),Facing.Rotation()+FRotator(0,ForwardY?-90.f:0.f,0),Dt,7.f);
        if(!bCaveBody||!GetWorld()->OverlapBlockingTestByChannel(HP+Rotation.Quaternion().RotateVector(BodyLocalCenter),Rotation.Quaternion(),ECC_Pawn,Probe,Query))
            Enemy->SetActorRotation(Rotation);
    }
    Light->SetIntensity(Home ? 350.f : 4500+FMath::Sin(Elapsed*5)*1800);
    if (Home) Light->SetVisibility(Distance<2500.f);
    UpdateCreatureAnimation(Enemy, bMoved, (bPursuing && !bSees)||bLampInterest, bAttack);
    if (bAttack) DamageDiver(35);
}

