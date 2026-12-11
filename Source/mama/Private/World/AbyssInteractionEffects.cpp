#include "Game/AbyssGameMode.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Characters/AbyssDiver.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Drone/AbyssDroneComponent.h"

FLinearColor AAbyssGameMode::DropBeaconColor(const FAbyssSite& Site) const
{
    // 부품=호박색, 배터리=하늘색, 산소·예비 산소통=초록
    return Site.Kind<3 ? FLinearColor(1.f,.62f,.18f) : Site.ResourceDrop==EAbyssResourceDrop::Battery ? FLinearColor(.45f,.75f,1.f) : FLinearColor(.2f,1.f,.55f);
}

bool AAbyssGameMode::DropScanActive(const FAbyssSite& Site) const
{
    // 드론 '보급 탐색'(0)은 산소·배터리, '부품 탐색'(1)은 수리 부품을 멀리서 표시한다.
    if(!DroneSupport || !DroneSupport->State.bRecovered)return false;
    const int32 F=DroneSupport->State.Selected;
    return (F==0 && Site.Kind==3) || (F==1 && Site.Kind<3);
}

void AAbyssGameMode::CreateInteractionEffects()
{
    UStaticMesh* Plane=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/IntegratedCity/Effects/SM_FX_GroundHalo"));
    UStaticMesh* Sphere=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/IntegratedCity/Effects/SM_FX_Glint"));
    UMaterialInterface* Ground=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/IntegratedCity/Effects/M_FXHalo"));
    UMaterialInterface* Spark=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/IntegratedCity/Effects/M_FXGlint"));
    if (!Plane || !Sphere || !Ground || !Spark) return;
    BeaconBeamMesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/IntegratedCity/Interior/SM_Int_EntryBeam.SM_Int_EntryBeam"));
    BeaconBeamBase=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/IntegratedCity/Interior/Materials/MI_Int_Beam.MI_Int_Beam"));
    FloorGlowMesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
    FloorGlowBase=FloorGlowMesh?LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/IntegratedCity/Props/M_FloorGlow.M_FloorGlow")):nullptr;
    for (int32 I=0;I<Sites.Num();++I)
    {
        FAbyssSite& Site=Sites[I];
        if (!Site.Visual) continue;
        FCollisionQueryParams Query;
        Query.AddIgnoredActor(Site.Visual);
        Query.AddIgnoredActor(Site.OpenedVisual);
        Query.AddIgnoredActor(UGameplayStatics::GetPlayerPawn(this,0));
        FHitResult Hit;
        FVector Floor=Site.Position;
        // 책상 위 장비(지느러미·용접기)는 상판이 바닥이다. 아래 바닥까지 내려가면 반짝임이 책상 밑에 깔리고
        // 상호작용 시야 검사(NearestSite)가 상판에 막혀 줍지 못한다(ST-061 수정).
        const bool OnTable=GearTable && (Site.Kind==FAbyssSite::Fins || Site.Kind==FAbyssSite::Welder);
        if (!OnTable && GetWorld()->LineTraceSingleByChannel(Hit,Floor+FVector(0,0,100),Floor-FVector(0,0,600),ECC_WorldStatic,Query))
            Floor=Hit.ImpactPoint;
        // 책상 위 시작 장비는 떠다니지 않고 상판에 놓인다.
        Site.bFloating=Site.Kind<4 || ((Site.Kind==FAbyssSite::Fins || Site.Kind==FAbyssSite::Welder) && !GearTable);
        if (Site.bFloating)
        {
            FBox Bounds(ForceInit);
            TInlineComponentArray<UStaticMeshComponent*> Parts(Site.Visual);
            for (UStaticMeshComponent* Part:Parts)
                if (Part->IsVisible() && Part->GetStaticMesh()) Bounds+=Part->Bounds.GetBox();
            FVector At=Site.Visual->GetActorLocation();
            if (Bounds.IsValid) At.Z+=Floor.Z+16.f-Bounds.Min.Z;
            Site.Visual->SetActorLocation(At);
            Site.HoverOrigin=At;
        }
        Site.GroundFX=GetWorld()->SpawnActor<AActor>();
        auto* Disc=NewObject<UStaticMeshComponent>(Site.GroundFX);
        Disc->SetMobility(EComponentMobility::Movable);
        Site.GroundFX->SetRootComponent(Disc);
        Disc->SetStaticMesh(Plane);
        Disc->SetMaterial(0,Ground);
        Disc->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Disc->SetCastShadow(false);
        // 1인칭 눈높이에서 원판과 반짝임이 옆으로 보여 물건 위 파란 막대처럼 떠 보였다. 시야 기준점만 남기고 그리지 않는다.
        Disc->SetHiddenInGame(true,true);
        Disc->RegisterComponent();
        Site.GroundMaterial=Disc->CreateAndSetMaterialInstanceDynamic(0);
        Site.GroundFX->SetActorLocation(Floor+FVector(0,0,3));
        Disc->SetWorldScale3D(FVector(.78f,.78f,1));
        for (int32 K=0;K<3;++K)
        {
            auto* Glint=NewObject<UStaticMeshComponent>(Site.GroundFX);
            Glint->SetMobility(EComponentMobility::Movable);
            Glint->SetupAttachment(Disc);
            Glint->SetStaticMesh(Sphere);
            Glint->SetMaterial(0,Spark);
            Glint->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Glint->SetCastShadow(false);
            Glint->SetUsingAbsoluteScale(true);
            Glint->SetRelativeScale3D(FVector(.035f));
            const float Angle=I*.7f+K*2.094f;
            Glint->SetRelativeLocation(FVector(FMath::Cos(Angle)*22,FMath::Sin(Angle)*22,5+K*3));
            Glint->SetHiddenInGame(true);
            Glint->RegisterComponent();
            Site.Glints.Add(Glint);
        }
        // ST-057 드랍 아이템(부품·산소·배터리): 평소엔 바닥만 은은히 밝히고,
        // 드론 '보급 탐색'/'부품 탐색' 기능이 켜져 있을 때만 멀리서 보이는 빛기둥 + 점광원.
        if (Site.Kind<=3 && BeaconBeamMesh && BeaconBeamBase)
        {
            const FLinearColor Color=DropBeaconColor(Site);
            // 건물 안 아이템은 빛기둥이 지붕을 뚫고 보이지 않게 점광원만 둔다.
            const bool Indoor=CityInteriors.ContainsByPredicate([&](const FAbyssCityInterior& R){return FMath::Abs(Floor.X-R.Center.X)<R.Extent.X&&FMath::Abs(Floor.Y-R.Center.Y)<R.Extent.Y&&Floor.Z<R.Center.Z;});
            Site.BeaconFX=GetWorld()->SpawnActor<AActor>();
            auto* Root=NewObject<USceneComponent>(Site.BeaconFX);Root->SetMobility(EComponentMobility::Movable);
            Site.BeaconFX->SetRootComponent(Root);Root->RegisterComponent();
            if(FloorGlowBase)
            {
                Site.FloorGlow=NewObject<UStaticMeshComponent>(Site.BeaconFX);
                Site.FloorGlow->SetupAttachment(Root);Site.FloorGlow->SetMobility(EComponentMobility::Movable);
                Site.FloorGlow->SetStaticMesh(FloorGlowMesh);Site.FloorGlow->SetCollisionEnabled(ECollisionEnabled::NoCollision);Site.FloorGlow->SetCastShadow(false);
                Site.FloorGlow->SetRelativeLocation(FVector(0,0,2));Site.FloorGlow->SetRelativeScale3D(FVector(3.2f,3.2f,1)); // 지름 3.2m
                auto* Glow=UMaterialInstanceDynamic::Create(FloorGlowBase,Site.BeaconFX);
                Glow->SetVectorParameterValue(TEXT("Color"),Color);Glow->SetScalarParameterValue(TEXT("Strength"),FloorGlowStrength);Site.FloorGlow->SetMaterial(0,Glow);
                Site.FloorGlow->RegisterComponent();
            }
            auto* Beam=NewObject<UStaticMeshComponent>(Site.BeaconFX);Site.BeaconBeam=Beam;
            Beam->SetupAttachment(Root);Beam->SetMobility(EComponentMobility::Movable);
            Beam->SetVisibility(false);if(Indoor)Beam->ComponentTags.Add(TEXT("Indoor"));
            Beam->SetStaticMesh(BeaconBeamMesh);Beam->SetCollisionEnabled(ECollisionEnabled::NoCollision);Beam->SetCastShadow(false);
            Beam->SetWorldScale3D(FVector(.2f,.2f,.75f)); // 지름 36cm, 높이 9m
            auto* Ray=UMaterialInstanceDynamic::Create(BeaconBeamBase,Site.BeaconFX);
            Ray->SetVectorParameterValue(TEXT("Color"),Color);Ray->SetScalarParameterValue(TEXT("Strength"),6.f);Beam->SetMaterial(0,Ray);
            Beam->RegisterComponent();
            Site.BeaconLight=NewObject<UPointLightComponent>(Site.BeaconFX);
            Site.BeaconLight->SetupAttachment(Beam);Site.BeaconLight->SetMobility(EComponentMobility::Movable);
            Site.BeaconLight->SetUsingAbsoluteScale(true);Site.BeaconLight->SetRelativeLocation(FVector(0,0,160));
            Site.BeaconLight->SetIntensity(DropLightIntensity);Site.BeaconLight->SetAttenuationRadius(900);Site.BeaconLight->SetCastShadows(false);
            Site.BeaconLight->SetLightColor(Color);Site.BeaconLight->RegisterComponent();
            Site.BeaconFX->SetActorLocation(Floor);
        }
    }
    FXAnchor=GetWorld()->SpawnActor<AActor>();
    auto* Anchor=NewObject<USceneComponent>(FXAnchor);
    FXAnchor->SetRootComponent(Anchor);Anchor->RegisterComponent();
    // A fixed pool avoids actor spawning or allocations on every pickup and repair.
    for(int32 I=0;I<32;++I)
    {
        auto* Particle=NewObject<UStaticMeshComponent>(FXAnchor);
        Particle->SetupAttachment(Anchor);Particle->SetMobility(EComponentMobility::Movable);
        Particle->SetStaticMesh(Sphere);Particle->SetMaterial(0,Spark);
        Particle->SetCollisionEnabled(ECollisionEnabled::NoCollision);Particle->SetCastShadow(false);
        Particle->RegisterComponent();Particle->SetVisibility(false);
        FXParticles.Add(Particle);FXMaterials.Add(Particle->CreateAndSetMaterialInstanceDynamic(0));
        FXOrigins.Add(FVector::ZeroVector);FXVelocities.Add(FVector::ZeroVector);
        FXAges.Add(-1.f);FXLives.Add(1.f);
    }
    UpdateInteractionEffects();
}

// [AI: ChatGPT] 시작 - 플레이 편의·튜토리얼·일시정지 UI 구현
void AAbyssGameMode::UpdateInteractionEffects(bool bReviewFullRate)
{
    const APawn* Player=UGameplayStatics::GetPlayerPawn(this,0);
    const auto* Diver=Cast<AAbyssDiver>(Player);
    const FVector CameraAt=Diver ? Diver->Camera->GetComponentLocation() : FVector(0,0,2000);
    const FAbyssSite* Goal=FirstDiveTarget();
    const int32 Focus=InteractionTarget();
    for (int32 I=0;I<Sites.Num();++I)
    {
        FAbyssSite& Site=Sites[I];
        bool Available=!Site.bUsed;
        if (Site.Kind>=5 && Site.Kind<=7) Available=!Repaired[Site.Kind-5];
        if (Site.Kind==8) Available=NextRepairStage()==3;
        const bool Highlight=Goal==&Site;
        const int8 Tint=I==Focus ? 2 : Highlight ? 1 : 0;
        if((Highlight!=Site.bGoalHighlighted || Tint!=Site.InteractionTint) && Site.GroundMaterial)
        {
            Site.bGoalHighlighted=Highlight;
            Site.InteractionTint=Tint;
            Site.GroundMaterial->SetVectorParameterValue(TEXT("Tint"),Tint==2 ? FLinearColor(.65f,.95f,1.f) : Highlight ? FLinearColor(.95f,.65f,.2f) : FLinearColor(.18f,.65f,.45f));
            Site.GroundMaterial->SetScalarParameterValue(TEXT("Strength"),Tint==2 ? .8f : Highlight ? .6f : .25f);
        }
        if (Site.GroundFX)
        {
            FVector At=Site.GroundFX->GetActorLocation();
            At.X=Site.Position.X;At.Y=Site.Position.Y;
            Site.GroundFX->SetActorLocation(At);
            Site.GroundFX->SetActorHiddenInGame(!Available || !Player || FVector::DistSquared2D(Player->GetActorLocation(),Site.Position)>FMath::Square(1800.f));
        }
        if (Site.BeaconFX)
        {
            // ST-058 사용자 요청: 빛기둥·점광원 없이 바닥만 빛난다. 평소 18m 안, 드론 아이템 탐색(내비게이터) 중엔 35m 안에서 더 밝게.
            const float D2=Player ? FVector::DistSquared2D(Player->GetActorLocation(),Site.Position) : MAX_flt;
            const bool Scan=DropScanActive(Site);
            const bool Show=Available && EscapePhase==0 && D2<FMath::Square(Scan?3500.f:1800.f);
            if(Site.GroundFX){FVector At=Site.GroundFX->GetActorLocation();At.Z-=3;Site.BeaconFX->SetActorLocation(At);}
            if(Show&&Site.BeaconFX->IsHidden())
            {
                // 드랍 종류(산소·배터리)는 시작 후 정해질 수 있어 켜질 때마다 색을 다시 맞춘다.
                const FLinearColor Color=DropBeaconColor(Site);
                if(Site.BeaconBeam)if(auto* Ray=Cast<UMaterialInstanceDynamic>(Site.BeaconBeam->GetMaterial(0)))Ray->SetVectorParameterValue(TEXT("Color"),Color);
                if(Site.FloorGlow)if(auto* Glow=Cast<UMaterialInstanceDynamic>(Site.FloorGlow->GetMaterial(0)))Glow->SetVectorParameterValue(TEXT("Color"),Color);
                if(Site.BeaconLight)Site.BeaconLight->SetLightColor(Color);
            }
            Site.BeaconFX->SetActorHiddenInGame(!Show);
            if(Site.BeaconBeam)
            {
                const bool Beam=false; // 하늘에서 내려오는 빛기둥은 쓰지 않는다
                if(Site.BeaconBeam->IsVisible()!=Beam)Site.BeaconBeam->SetVisibility(Beam);
            }
            if(Show&&Site.FloorGlow)
                if(auto* Glow=Cast<UMaterialInstanceDynamic>(Site.FloorGlow->GetMaterial(0)))
                    Glow->SetScalarParameterValue(TEXT("Strength"),FloorGlowStrength*(Scan?1.5f:1.f)*(.8f+.2f*FMath::Sin(Elapsed*2.f+I)));
            if(Site.BeaconLight)
            {
                const bool Near=false; // 위에서 비추는 점광원도 쓰지 않는다(바닥 발광만)
                if(Site.BeaconLight->IsVisible()!=Near)Site.BeaconLight->SetVisibility(Near);
                if(Near)Site.BeaconLight->SetIntensity(DropLightIntensity*(.75f+.25f*FMath::Sin(Elapsed*2.4f+I)));
            }
        }
        if (Site.GroundMaterial && Site.Kind<=3 && Tint==0 && Available)
            Site.GroundMaterial->SetScalarParameterValue(TEXT("Strength"),.55f+.15f*FMath::Sin(Elapsed*2.4f+I)); // 바닥 원광도 더 밝게 맥동
        // Only presentation sleeps off screen; availability and interaction still update above.
        if (Site.bFloating && Available && Site.Visual && (bReviewFullRate || Site.Visual->WasRecentlyRendered(.5f)))
        {
            Site.Visual->SetActorLocation(Site.HoverOrigin+FVector(0,0,2.5f*FMath::Sin(Elapsed*1.5f+I)));
            ++ReviewFloatingUpdates;
        }
    }
    for(int32 I=0;I<FXParticles.Num();++I)
    {
        if(FXAges[I]<0)continue;
        FXAges[I]+=GetWorld()->GetDeltaSeconds();
        const float Age=FXAges[I],Life=FXLives[I];
        if(Age>=Life){FXAges[I]=-1;FXParticles[I]->SetVisibility(false);continue;}
        auto* Particle=FXParticles[I].Get();
        Particle->SetWorldLocation(FXOrigins[I]+FXVelocities[I]*Age+FVector(0,0,12*Age*Age));
        Particle->SetWorldRotation(FRotationMatrix::MakeFromZ(CameraAt-Particle->GetComponentLocation()).Rotator());
        Particle->SetWorldScale3D(FVector(.07f*(1-Age/Life)));
        if(FXMaterials[I])FXMaterials[I]->SetScalarParameterValue(TEXT("Alpha"),1-Age/Life);
    }
}
// [AI] 끝

void AAbyssGameMode::TriggerWorldEffect(FName Cue,const FVector& Location)
{
    if(FXParticles.IsEmpty())return;
    const bool Repair=Cue==TEXT("repair_start") || Cue==TEXT("repair_complete");
    const bool Hurt=Cue==TEXT("diver_hurt");
    const FLinearColor Color=Hurt ? FLinearColor(.7f,.12f,.08f) : Repair ? FLinearColor(.9f,.48f,.12f) : FLinearColor(.22f,.8f,.55f);
    const int32 Count=Repair ? 10 : 7;
    for(int32 K=0;K<Count;++K)
    {
        const int32 I=NextFXParticle++%FXParticles.Num();
        const float A=K*2*PI/Count;
        FXAges[I]=0;FXLives[I]=Repair ? .65f : .8f;
        FXOrigins[I]=Location;
        FXVelocities[I]=FVector(FMath::Cos(A)*32,FMath::Sin(A)*32,Repair ? 32.f : 50.f);
        FXParticles[I]->SetWorldLocation(Location);FXParticles[I]->SetWorldScale3D(FVector(.07f));
        if(FXMaterials[I]){FXMaterials[I]->SetVectorParameterValue(TEXT("Tint"),Color);FXMaterials[I]->SetScalarParameterValue(TEXT("Alpha"),1.f);}
        FXParticles[I]->SetVisibility(true);
    }
}
