// AI 시작
// 역할 — 회수 물건, 바닥 표시와 상호작용 효과를 갱신한다.
#include "Game/AbyssGameMode.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Characters/AbyssDiver.h"
#include "Camera/CameraComponent.h"

FLinearColor AAbyssGameMode::DropBeaconColor(const FAbyssSite& Site) const
{
    // 부품=호박색, 배터리=하늘색, 산소·예비 산소통=초록
    return Site.Kind<3 ? FLinearColor(1.f,.62f,.18f) : Site.ResourceDrop==EAbyssResourceDrop::Battery ? FLinearColor(.45f,.75f,1.f) : FLinearColor(.2f,1.f,.55f);
}

void AAbyssGameMode::CreateInteractionEffects()
{
    UStaticMesh* Sphere=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/IntegratedCity/Effects/SM_FX_Glint"));
    UMaterialInterface* Spark=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/IntegratedCity/Effects/M_FXGlint"));
    if (!Sphere || !Spark) return;
    UStaticMesh* FloorGlowMesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
    UMaterialInterface* FloorGlowBase=FloorGlowMesh?LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/IntegratedCity/Props/M_FloorGlow.M_FloorGlow")):nullptr;
    for (FAbyssSite& Site:Sites)
    {
        if (!Site.Visual) continue;
        FCollisionQueryParams Query;
        Query.AddIgnoredActor(Site.Visual);
        Query.AddIgnoredActor(Site.OpenedVisual);
        Query.AddIgnoredActor(UGameplayStatics::GetPlayerPawn(this,0));
        FHitResult Hit;
        FVector Floor=Site.Position;
        // 책상 위 장비(지느러미·용접기)는 상판이 바닥이다. 아래 바닥까지 내려가면 반짝임이 책상 밑에 깔리고
        // 상호작용 시야 검사(NearestSite)가 상판에 막혀 줍지 못한다.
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
        // 상호작용 시야 검사와 보급품 재배치에 쓰는 바닥 기준점이다.
        auto* GroundAnchor=NewObject<USceneComponent>(Site.GroundFX);
        GroundAnchor->SetMobility(EComponentMobility::Movable);
        Site.GroundFX->SetRootComponent(GroundAnchor);
        GroundAnchor->RegisterComponent();
        Site.GroundFX->SetActorLocation(Floor+FVector(0,0,3));
        if (Site.Kind<=3 && FloorGlowBase)
        {
            Site.BeaconFX=GetWorld()->SpawnActor<AActor>();
            auto* Root=NewObject<USceneComponent>(Site.BeaconFX);Root->SetMobility(EComponentMobility::Movable);
            Site.BeaconFX->SetRootComponent(Root);Root->RegisterComponent();
            auto* FloorGlow=NewObject<UStaticMeshComponent>(Site.BeaconFX);
            FloorGlow->SetupAttachment(Root);FloorGlow->SetMobility(EComponentMobility::Movable);
            FloorGlow->SetStaticMesh(FloorGlowMesh);FloorGlow->SetCollisionEnabled(ECollisionEnabled::NoCollision);FloorGlow->SetCastShadow(false);
            FloorGlow->SetRelativeLocation(FVector(0,0,2));FloorGlow->SetRelativeScale3D(FVector(3.2f,3.2f,1));
            Site.FloorGlowMaterial=UMaterialInstanceDynamic::Create(FloorGlowBase,Site.BeaconFX);
            Site.FloorGlowMaterial->SetVectorParameterValue(TEXT("Color"),DropBeaconColor(Site));
            Site.FloorGlowMaterial->SetScalarParameterValue(TEXT("Strength"),FloorGlowStrength);
            FloorGlow->SetMaterial(0,Site.FloorGlowMaterial);
            FloorGlow->RegisterComponent();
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

void AAbyssGameMode::UpdateInteractionEffects(bool bReviewFullRate)
{
    const APawn* Player=UGameplayStatics::GetPlayerPawn(this,0);
    const auto* Diver=Cast<AAbyssDiver>(Player);
    const FVector CameraAt=Diver ? Diver->Camera->GetComponentLocation() : FVector(0,0,2000);
    for (int32 I=0;I<Sites.Num();++I)
    {
        FAbyssSite& Site=Sites[I];
        bool Available=!Site.bUsed;
        if (Site.Kind>=5 && Site.Kind<=7) Available=!Repaired[Site.Kind-5];
        if (Site.Kind==8) Available=NextRepairStage()==3;
        if (Site.GroundFX)
        {
            FVector At=Site.GroundFX->GetActorLocation();
            At.X=Site.Position.X;At.Y=Site.Position.Y;
            Site.GroundFX->SetActorLocation(At);
            Site.GroundFX->SetActorHiddenInGame(!Available || !Player || FVector::DistSquared2D(Player->GetActorLocation(),Site.Position)>FMath::Square(1800.f));
        }
        if (Site.BeaconFX)
        {
            const float D2=Player ? FVector::DistSquared2D(Player->GetActorLocation(),Site.Position) : MAX_flt;
            const bool Show=Available && GetEscapePhase()==0 && D2<FMath::Square(1800.f);
            if(Site.GroundFX){FVector At=Site.GroundFX->GetActorLocation();At.Z-=3;Site.BeaconFX->SetActorLocation(At);}
            // 드랍 종류(산소·배터리)가 바뀔 수 있어 다시 보일 때 색을 갱신한다.
            if(Show && Site.BeaconFX->IsHidden())
                Site.FloorGlowMaterial->SetVectorParameterValue(TEXT("Color"),DropBeaconColor(Site));
            Site.BeaconFX->SetActorHiddenInGame(!Show);
            if(Show)
                Site.FloorGlowMaterial->SetScalarParameterValue(TEXT("Strength"),FloorGlowStrength*(.8f+.2f*FMath::Sin(Elapsed*2.f+I)));
        }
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
        FXAges[I]=0;
        FXLives[I]=Repair ? .65f : .8f;
        FXOrigins[I]=Location;
        FXVelocities[I]=FVector(FMath::Cos(A)*32,FMath::Sin(A)*32,Repair ? 32.f : 50.f);
        FXParticles[I]->SetWorldLocation(Location);
        FXParticles[I]->SetWorldScale3D(FVector(.07f));
        if(FXMaterials[I]){
            FXMaterials[I]->SetVectorParameterValue(TEXT("Tint"),Color);
            FXMaterials[I]->SetScalarParameterValue(TEXT("Alpha"),1.f);
        }
        FXParticles[I]->SetVisibility(true);
    }
}
// AI 끝
