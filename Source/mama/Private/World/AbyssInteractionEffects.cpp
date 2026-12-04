#include "Game/AbyssGameMode.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Characters/AbyssDiver.h"
#include "Camera/CameraComponent.h"

void AAbyssGameMode::CreateInteractionEffects()
{
    UStaticMesh* Plane=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/IntegratedCity/Effects/SM_FX_GroundHalo"));
    UStaticMesh* Sphere=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/IntegratedCity/Effects/SM_FX_Glint"));
    UMaterialInterface* Ground=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/IntegratedCity/Effects/M_FXHalo"));
    UMaterialInterface* Spark=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/IntegratedCity/Effects/M_FXGlint"));
    if (!Plane || !Sphere || !Ground || !Spark) return;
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
        if (GetWorld()->LineTraceSingleByChannel(Hit,Floor+FVector(0,0,100),Floor-FVector(0,0,600),ECC_WorldStatic,Query))
            Floor=Hit.ImpactPoint;
        Site.bFloating=Site.Kind<4 || Site.Kind==FAbyssSite::Fins || Site.Kind==FAbyssSite::Welder;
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
            Glint->RegisterComponent();
            Site.Glints.Add(Glint);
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
        // Only presentation sleeps off screen; availability and interaction still update above.
        if (Site.bFloating && Available && Site.Visual && (bReviewFullRate || Site.Visual->WasRecentlyRendered(.5f)))
        {
            Site.Visual->SetActorLocation(Site.HoverOrigin+FVector(0,0,2.5f*FMath::Sin(Elapsed*1.5f+I)));
            ++ReviewFloatingUpdates;
        }
        if(Site.GroundFX && !Site.GroundFX->IsHidden())
            for(int32 K=0;K<Site.Glints.Num();++K)
            {
                auto* Glint=Site.Glints[K].Get();
                const float A=I*.7f+K*2.094f;
                Glint->SetRelativeLocation(FVector(FMath::Cos(A)*22,FMath::Sin(A)*22,7+K*3+2*FMath::Sin(Elapsed*2+K)));
                Glint->SetWorldRotation(FRotationMatrix::MakeFromZ(CameraAt-Glint->GetComponentLocation()).Rotator());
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
