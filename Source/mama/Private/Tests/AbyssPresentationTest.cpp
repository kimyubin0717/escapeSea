#include "Game/AbyssGameMode.h"
#include "Characters/AbyssDiver.h"
#include "Characters/AbyssBlendAnimInstance.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkeletalMesh.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

void AAbyssGameMode::RunPresentationCheck()
{
    if (Elapsed<.5f) return;
    bSmokeTest=false;
    int32 Failures=0,Checks=0;
    auto Check=[&](bool OK,const FString& Name)
    {
        ++Checks;if(!OK)++Failures;
        UE_LOG(LogTemp,Display,TEXT("PRESENTATION_CHECK %s %s"),OK ? TEXT("PASS") : TEXT("FAIL"),*Name);
    };
    auto* Diver=CastChecked<AAbyssDiver>(UGameplayStatics::GetPlayerPawn(this,0));
    Check(Diver->DiverMesh->GetMaterial(0)!=nullptr,TEXT("Diver material restored"));
    for(const TCHAR* Action:{TEXT("Pickup"),TEXT("Install"),TEXT("Hit"),TEXT("Death"),TEXT("Hide_Enter"),TEXT("Hide_Idle"),TEXT("Hide_Exit"),TEXT("Repair_Start"),TEXT("Repair_LoopA"),TEXT("Repair_LoopB"),TEXT("Repair_LoopC"),TEXT("Repair_End"),TEXT("TurnL"),TEXT("TurnR"),TEXT("SwimTurnL"),TEXT("SwimTurnR"),TEXT("SwimFastTurnL"),TEXT("SwimFastTurnR")})
    {
        const UAnimSequence* Clip=Diver->ActionClips.FindRef(FName(Action));
        Check(Clip && Clip->GetSkeleton()==Diver->DiverMesh->GetSkeletalMeshAsset()->GetSkeleton(),FString(TEXT("Diver rig action "))+Action);
        if(Clip)
        {
            Diver->PlayAction(FName(Action));
            Diver->DiverMesh->TickAnimation(.35f,false);
            Diver->DiverMesh->RefreshBoneTransforms();
            UE_LOG(LogTemp,Display,TEXT("DIVER_POSE %s pelvis=%s head=%s scale=%s clip=%s"),Action,
                *Diver->DiverMesh->GetBoneLocation(TEXT("pelvis"),EBoneSpaces::ComponentSpace).ToString(),*Diver->DiverMesh->GetBoneLocation(TEXT("head"),EBoneSpaces::ComponentSpace).ToString(),
                *Diver->DiverMesh->GetComponentScale().ToString(),*GetNameSafe(Clip));
            const float Torso=FVector::Distance(Diver->DiverMesh->GetBoneLocation(TEXT("head")),Diver->DiverMesh->GetBoneLocation(TEXT("pelvis")));
            Check(Torso>30.f && Torso<250.f,FString(TEXT("Diver action retains visible body scale "))+Action+FString::Printf(TEXT(" torso=%.1f"),Torso));
        }
    }
    for(const TCHAR* Cue:{TEXT("ui_confirm"),TEXT("pickup"),TEXT("oxygen_use"),TEXT("battery_charge"),TEXT("flashlight"),TEXT("cache_open"),TEXT("qte_fail"),TEXT("repair_start"),TEXT("repair_complete"),TEXT("diver_hurt"),TEXT("hide"),TEXT("escape"),TEXT("failure")})
        Check(LoadObject<USoundBase>(nullptr,*(FString(TEXT("/Game/Audio/EscapeSea/SFX/"))+Cue))!=nullptr,FString(TEXT("Sound cue "))+Cue);
    int32 Markers=0,Floating=0,Creatures=0,Lamps=0;
    for(const FAbyssSite& Site:Sites)
    {
        Markers+=Site.GroundFX!=nullptr;
        Floating+=Site.bFloating;
        if(Site.bFloating && Site.Visual && Site.GroundFX)
        {
            FBox Bounds(ForceInit);
            TInlineComponentArray<UStaticMeshComponent*> Parts(Site.Visual);
            for(UStaticMeshComponent* Part:Parts)
                if(Part->GetStaticMesh() && Part->IsVisible())Bounds+=Part->Bounds.GetBox();
            const float Height=Bounds.Min.Z-(Site.GroundFX->GetActorLocation().Z-3.f);
            Check(Bounds.IsValid && Height>=10.f && Height<=24.f,TEXT("Pickup floats 10-24cm above the floor"));
        }
    }
    Check(Markers==Sites.Num(),TEXT("Every interaction has a ground marker"));
    Check(Floating>20,TEXT("Loose pickups float near the floor"));
    for(TActorIterator<AActor> It(GetWorld());It;++It)
    {
        if(auto* Mesh=It->FindComponentByClass<USkeletalMeshComponent>())
            if(Mesh!=Diver->DiverMesh && Mesh->GetSkeletalMeshAsset())
            {
                ++Creatures;
                auto* Clip=Cast<UAnimSequence>(Mesh->AnimationData.AnimToPlay);
                Check(Clip && Clip->GetSkeleton()==Mesh->GetSkeletalMeshAsset()->GetSkeleton(),TEXT("Creature animation matches its active rig"));
            }
        if(It->ActorHasTag(TEXT("EscapeSeaRoadLight")))
        {
            ++Lamps;
            auto* Light=It->FindComponentByClass<USpotLightComponent>();
            Check(Light && It->GetActorRotation().Pitch<-60.f && !Light->CastShadows,TEXT("Road lamp points down without building shadows"));
        }
    }
    // [AI: ChatGPT] 시작 - 수색 중 이동의 고정 자세 회귀 검사
    for(auto& Pair:CreatureAnimations)
    {
        AActor* Actor=Pair.Key.Get();auto& Anim=Pair.Value;
        auto* Mesh=Actor?Actor->FindComponentByClass<USkeletalMeshComponent>():nullptr;
        auto* Blend=Mesh?UAbyssBlendAnimInstance::Ensure(Mesh):nullptr;
        if(!Blend||!Anim.Movement)continue;
        Anim.AttackEnds=0;
        UpdateCreatureAnimation(Actor,true,true,false);
        Check(Blend->Current()==Anim.Movement,TEXT("Moving search uses locomotion instead of a stationary search pose"));
        UpdateCreatureAnimation(Actor,false,true,false);
        Check(Blend->Current()==(Anim.Search?Anim.Search.Get():Anim.Idle?Anim.Idle.Get():Anim.Movement.Get()),TEXT("Stationary search uses search or idle animation"));
        UpdateCreatureAnimation(Actor,false,false,false);
        Check(Blend->Current()==(Anim.Idle?Anim.Idle.Get():Anim.Movement.Get()),TEXT("Stationary non-search uses idle animation"));
    }
    // [AI] 끝
    Check(Creatures>=10,TEXT("All authored creatures remain present"));
    Check(Lamps>20,TEXT("Roadside lamps replaced decorative pods"));
    for(TActorIterator<ADirectionalLight> It(GetWorld());It;++It)
        Check(FMath::Abs(It->GetActorRotation().Pitch+90.f)<.1f && !It->GetLightComponent()->CastShadows,TEXT("Vertical main light without cast shadows"));
    const int32 Gear=Sites.IndexOfByPredicate([](const FAbyssSite& S){return S.Kind==FAbyssSite::Fins&&!S.bUsed;});
    Check(Gear!=INDEX_NONE,TEXT("Fins pickup remains available"));
    if(Gear!=INDEX_NONE)
    {
        Diver->SetActorLocation(Sites[Gear].Position+FVector(0,0,70));
        const int32 Target=InteractionTarget();
        {
            FHitResult Hit;FCollisionQueryParams Q;Q.AddIgnoredActor(Diver);if(Sites[Gear].Visual)Q.AddIgnoredActor(Sites[Gear].Visual);
            const FVector To=Sites[Gear].GroundFX?Sites[Gear].GroundFX->GetActorLocation()+FVector(0,0,35):Sites[Gear].Position;
            const bool B=GetWorld()->LineTraceSingleByChannel(Hit,Diver->GetActorLocation(),To,ECC_Visibility,Q);
            UE_LOG(LogTemp,Display,TEXT("PRESENTATION_GEAR_TRACE blocked=%d by=%s comp=%s to=%s hidden=%d"),B,*GetNameSafe(Hit.GetActor()),*GetNameSafe(Hit.GetComponent()),*To.ToString(),Hit.GetActor()?Hit.GetActor()->IsHidden():-1);
        }
        UE_LOG(LogTemp,Display,TEXT("PRESENTATION_GEAR site=%d target=%d at=%s diver=%s kind=%d"),Gear,Target,*Sites[Gear].Position.ToString(),*Diver->GetActorLocation().ToString(),Sites.IsValidIndex(Target)?Sites[Target].Kind:-1);
        Interact();UpdateInteractionEffects();
// [AI: ChatGPT] 시작 - 서기·바닥 줍기 회귀 검사
        Check(Sites[Gear].bUsed && Diver->CurrentClip==Diver->ActionClips.FindRef(TEXT("Pickup")) && Diver->ActionRemaining>0,TEXT("Ground item pickup plays the original GitHub swimming reach animation"));
// [AI] 끝
        Check(Sites[Gear].GroundFX->IsHidden(),TEXT("Collected item loses its sparkle"));
    }
    UE_LOG(LogTemp,Display,TEXT("PRESENTATION_RESULT checks=%d failures=%d markers=%d floating=%d creatures=%d lamps=%d"),Checks,Failures,Markers,Floating,Creatures,Lamps);
    FPlatformMisc::RequestExitWithStatus(false,Failures ? 1 : 0);
}
