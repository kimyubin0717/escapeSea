#include "Game/AbyssGameMode.h"
#include "Characters/AbyssDiver.h"
#include "Status/AbyssConditionsComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/PointLight.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerInput.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"
#include "Save/AbyssSaveService.h"
#include "Misc/FileHelper.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

void AAbyssGameMode::RunBalanceCheck()
{
    if (SmokeStage!=-3 || Elapsed<1.f) return;
    auto* P=Cast<AAbyssDiver>(UGameplayStatics::GetPlayerPawn(this,0));
    auto* PC=UGameplayStatics::GetPlayerController(this,0);
    if (!P || !PC || !PC->PlayerInput) return;
    bool Passed=true;
    auto Check=[&](bool OK,const TCHAR* Name){UE_LOG(LogTemp,Display,TEXT("BALANCE_TEST %s: %s"),OK?TEXT("PASS"):TEXT("FAIL"),Name);Passed&=OK;};
    const FVector Start=P->GetActorLocation();
    if(GetWorld()->GetMapName().EndsWith(TEXT("_Harbor_Mk2")))Check(AdditionalPatrols==6,TEXT("Six additional swimmers have safe distributed patrol placements"));
    TArray<AActor*> Spawned;if(Hunter)Spawned.Add(Hunter);for(const auto& H:ExtraHunters)if(H.Actor)Spawned.Add(H.Actor);
    bool Separate=true;
    for(int32 A=0;A<Spawned.Num();++A)for(int32 B=A+1;B<Spawned.Num();++B)
        Separate&=FVector::DistSquared2D(Spawned[A]->GetActorLocation(),Spawned[B]->GetActorLocation())>FMath::Square(300.f);
    Check(Separate,TEXT("All active hunters have distinct separated spawn positions"));
    Check(KrakenRoute.Num()>1 && KrakenRouteLength>0.f,TEXT("Low-altitude kraken route is connected"));
    AActor* LightHunter=nullptr;
    for(AActor* Enemy:Spawned)if(!ExplorationHomes.Contains(Enemy)&&!Enemy->ActorHasTag(TEXT("AbyssBobbitWorm"))){LightHunter=Enemy;break;}
    if(LightHunter)
    {
        const auto SavedLights=StreetLights;
        const auto SavedInterests=StreetLightInterests;
        const FVector EnemyStart=LightHunter->GetActorLocation();
        LightHunter->SetActorLocation(FVector(-12000,-4500,95));
        auto* Lamp=GetWorld()->SpawnActor<APointLight>(LightHunter->GetActorLocation()+FVector(0,400,400),FRotator::ZeroRotator);
        auto* Fixture=Lamp->FindComponentByClass<UPointLightComponent>();
        StreetLights={Fixture};StreetLightInterests.Remove(LightHunter);FVector Target;
        Fixture->SetIntensity(500);
        Check(StreetLightTarget(LightHunter,Target),TEXT("Visible lit street lamp draws investigation"));
        Fixture->SetIntensity(0);
        Check(!StreetLightTarget(LightHunter,Target),TEXT("Switched-off lamp immediately releases attention"));
        Fixture->SetIntensity(500);Lamp->SetActorHiddenInGame(true);StreetLightInterests.Remove(LightHunter);
        Check(!StreetLightTarget(LightHunter,Target),TEXT("Hidden lamps do not attract hunters"));
        Lamp->SetActorHiddenInGame(false);StreetLightInterests.Remove(LightHunter);
        if(ExtraHunters.Num()>=2)
        {
            for(int32 I=0;I<2;++I){auto& Reserved=StreetLightInterests.FindOrAdd(ExtraHunters[I].Actor);Reserved.Light=Fixture;Reserved.Until=Elapsed+10;}
            Check(!StreetLightTarget(LightHunter,Target),TEXT("At most two hunters investigate one street lamp"));
            for(int32 I=0;I<2;++I)StreetLightInterests.Remove(ExtraHunters[I].Actor);
            StreetLightInterests.Remove(LightHunter);
        }
        auto* Block=Shape(FVector::ZeroVector,FVector(3,3,10),FLinearColor::Gray,true);
        Block->GetOwner()->SetActorLocation(LightHunter->GetActorLocation()+FVector(0,200,200));
        Check(!StreetLightTarget(LightHunter,Target),TEXT("Wall blocks attraction to a street lamp"));
        Block->GetOwner()->Destroy();StreetLightInterests.Remove(LightHunter);
        const float Now=Elapsed;StreetLightTarget(LightHunter,Target);Elapsed+=13;
        Check(!StreetLightTarget(LightHunter,Target),TEXT("Investigation expires instead of camping forever at a lamp"));
        Elapsed=Now;StreetLightInterests=SavedInterests;StreetLights=SavedLights;
        Lamp->Destroy();LightHunter->SetActorLocation(EnemyStart);
        const bool SavedLight=bLight,SavedHidden=bHidden,SavedSprint=P->bSprinting,SavedChasing=bChasing;
        const float SavedCooldown=DamageCooldown;
        auto* SenseLight=LightHunter->FindComponentByClass<UPointLightComponent>();
        Check(SenseLight!=nullptr,TEXT("Detection fixture has its normal hunter light"));
        if(SenseLight)
        {
            // 8000cm에서는 늦게 보이는 건물 윗층(AbyssUpperStorey)이 손전등 시야를 간헐적으로 가렸다. 모든 건물 위 빈 물속에서 감지 거리만 잰다.
            const FVector Origin(-12000,-4500,20000);
            auto Sense=[&](float Distance,bool Lit,bool Sprint,bool Repair)
            {
                LightHunter->SetActorLocation(Origin);P->SetActorLocation(Origin+FVector(Distance,0,0));
                bLight=Lit;bHidden=false;P->bSprinting=Sprint;DamageCooldown=100;
                float Recall=0;FVector Known=Origin;int32 Route=0;
                TickHunter(LightHunter,SenseLight,Recall,Known,Route,.016f,Repair);
                return Recall>0 && Known.Equals(P->GetActorLocation(),1.f);
            };
            Check(!Sense(1600,false,false,false),TEXT("ST-062 unlit still player is not seen at sixteen metres"));Check(!Sense(300,false,false,false),TEXT("ST-062 unlit still player is not seen even up close"));
            Check(!Sense(2000,false,false,false),TEXT("Dark sight still has a finite boundary"));
            Check(Sense(2700,true,false,false),TEXT("Lit player is detected at twenty-seven actual metres"));
            Check(!Sense(5000,true,false,false),TEXT("Lit sight still has a finite boundary"));// GAME_DESIGN: 손전등 관심 최대 48m
            Check(Sense(3200,false,true,false),TEXT("Sprint noise reaches thirty-two actual metres"));
            Check(Sense(4200,false,false,true),TEXT("Repair noise reaches forty-two actual metres"));
            Check(!Sense(4700,false,false,true),TEXT("Repair hearing still has a finite boundary"));
            ExplorationHomes.Add(LightHunter,Origin);
            Check(Sense(2700,true,false,false),TEXT("A resident detects the player beyond its ten-metre home"));
            float PursuitMemory=3;FVector PursuitTarget=P->GetActorLocation();int32 PursuitRoute=0;
            for(int32 Step=0;Step<50;++Step)TickHunter(LightHunter,SenseLight,PursuitMemory,PursuitTarget,PursuitRoute,.1f,false);
            Check(FVector::Dist2D(LightHunter->GetActorLocation(),Origin)>1100,TEXT("A resident can chase beyond its old home clamp"));
            bHidden=true;P->bSprinting=false;PursuitMemory=.01f;
            const FVector BeforeReturn=LightHunter->GetActorLocation();
            TickHunter(LightHunter,SenseLight,PursuitMemory,PursuitTarget,PursuitRoute,.1f,false);
            Check(FVector::Dist2D(BeforeReturn,LightHunter->GetActorLocation())<=HunterPatrolSpeed*.1f+.1f,TEXT("Losing pursuit outside home returns at patrol speed without teleporting"));
            bHidden=false;
            ExplorationHomes.Remove(LightHunter);
            auto* SightBlock=Shape(FVector::ZeroVector,FVector(2,4,4),FLinearColor::Gray,true);
            SightBlock->GetOwner()->SetActorLocation(Origin+FVector(450,0,0));
            Check(!Sense(900,true,false,false),TEXT("Extended sight cannot see a player through a wall"));
            SightBlock->GetOwner()->Destroy();
        }
        LightHunter->SetActorLocation(EnemyStart);P->SetActorLocation(Start);
        bLight=SavedLight;bHidden=SavedHidden;P->bSprinting=SavedSprint;bChasing=SavedChasing;DamageCooldown=SavedCooldown;
    }
    if (KrakenRoute.Num()>1) Check(KrakenRoute[0].Equals(KrakenRoute.Last()),TEXT("Low kraken route is a closed loop"));
    const float Air=Oxygen,Battery=BatteryRemaining;
    Oxygen=OxygenCapacity*.2f;BatteryRemaining=0;
    const auto* Supply=SurvivalTarget();
    Check(Supply && Supply->ResourceDrop==EAbyssResourceDrop::Oxygen,TEXT("Low oxygen takes guidance priority over empty battery"));
    Oxygen=OxygenCapacity;Supply=SurvivalTarget();
    Check(Supply && Supply->ResourceDrop==EAbyssResourceDrop::Battery,TEXT("Low battery points to an unused battery"));
    BatteryRemaining=FlashlightDuration;
    Check(!SurvivalTarget(),TEXT("Healthy resources do not override the mission guide"));
    Oxygen=Air;BatteryRemaining=Battery;
    for (int32 Layout:{1,2})
    {
        ResourceLayoutVersion=Layout;SetResourceDropLayout(CacheLayoutSeed);
        TArray<int32> Before;for (const auto& Site:Sites) Before.Add(int32(Site.ResourceDrop));
        SetResourceDropLayout(CacheLayoutSeed);
        bool Same=true;for (int32 I=0;I<Sites.Num();++I) Same&=Before[I]==int32(Sites[I].ResourceDrop);
        Check(Same,TEXT("Legacy and district resource layouts both reproduce by seed"));
    }
    ResourceLayoutVersion=2;SetResourceDropLayout(CacheLayoutSeed);
    for (int32 District=0;District<4;++District)
    {
        int32 Slots=0,AirCount=0,BatteryCount=0;
        for (const auto& Site:Sites) if (Site.Kind==3 && ((Site.Position.X>=0?1:0)+(Site.Position.Y>=0?2:0))==District)
        {++Slots;AirCount+=Site.ResourceDrop==EAbyssResourceDrop::Oxygen;BatteryCount+=Site.ResourceDrop==EAbyssResourceDrop::Battery;}
        Check(Slots<2 || (AirCount>0 && BatteryCount>0),TEXT("Districts with supply slots receive both refill kinds"));
    }
    // Preserve the former resource layout for saves written before this update.
    bSmokeTest=false;
    Check(FAbyssSaveService::SaveRun(this),TEXT("Current resource layout saves"));
    FString Raw;FFileHelper::LoadFileToString(Raw,*FAbyssSaveService::SavePath(this));
    TSharedPtr<FJsonObject> Json;FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Raw),Json);
    if (Json)
    {
        Json->GetObjectField(TEXT("state"))->RemoveField(TEXT("resourceLayoutVersion"));
        FString Old;FJsonSerializer::Serialize(Json.ToSharedRef(),TJsonWriterFactory<>::Create(&Old));
        FFileHelper::SaveStringToFile(Old,*FAbyssSaveService::SavePath(this));
        Check(FAbyssSaveService::LoadRun(this) && ResourceLayoutVersion==1,TEXT("Old saves keep legacy refill assignments"));
    }
    else Check(false,TEXT("Saved state can be inspected"));
    bSmokeTest=true;ResourceLayoutVersion=2;SetResourceDropLayout(CacheLayoutSeed);
    int32 Refuges=0,Exposed=0;
    for (const auto& Room:CityInteriors) {Refuges+=Room.bRefuge;Exposed+=!Room.bRefuge;}
    UE_LOG(LogTemp,Display,TEXT("BALANCE_ROOMS refuges=%d searchable=%d"),Refuges,Exposed);
    Check(Refuges>0 && Refuges<Exposed,TEXT("City has both protected refuges and searchable interiors"));
    const auto* Refuge=CityInteriors.FindByPredicate([](const FAbyssCityInterior& R){return R.bRefuge;});
    if (Refuge && Hunter)
    {
        P->SetActorLocation(FVector(Refuge->Center.X,Refuge->Center.Y,Refuge->Center.Z-100.f));
        const FVector EnemyStart=Hunter->GetActorLocation();
        Hunter->SetActorLocation(P->GetActorLocation()+FVector(80,0,0));
        const float HP=Health;float Recall=9;FVector Known=P->GetActorLocation();int32 Route=0;
        TickHunter(Hunter,HunterLight,Recall,Known,Route,.05f,true);
        Check(Recall==0 && Health==HP,TEXT("Refuge stops detection and contact damage"));
        Hunter->SetActorLocation(EnemyStart);
    }
    P->SetActorLocation(Start);
    const float OriginalYaw=P->ViewYaw,OriginalPitch=P->EyePitch;
    for (int32 I=0;I<5;++I)
    {
        bMenu=true;P->Tick(.016f);bMenu=false;
        PC->PlayerInput->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseX,IE_Axis,100.f,1));
        PC->PlayerInput->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::W,IE_Pressed,1.f));
        P->Tick(.016f);
        PC->PlayerInput->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::W,IE_Released,0.f));
    }
    Check(P->ViewYaw==OriginalYaw && P->EyePitch==OriginalPitch && P->GetActorLocation().Equals(Start),TEXT("Five focus/menu returns reject stale mouse and movement input"));
    for (uint8 Kind=1;Kind<=4;++Kind)
    {
        FAbyssConditionState S;S.Pending=static_cast<EAbyssCondition>(Kind);S.Remaining=3.f;
        Conditions->Restore(S,8400.f);
        Check(Conditions->InputDirection()==1.f && Conditions->MovementMultiplier()==1.f,TEXT("Effect warnings preserve normal controls"));
        Conditions->Advance(3.f,8403.f);Check(Conditions->GetState().Active==static_cast<EAbyssCondition>(Kind),TEXT("Warned effect starts"));
        Conditions->Advance(15.f,8418.f);
        Check(Conditions->MovementMultiplier()==1.f && Conditions->InputDirection()==1.f && Conditions->LightMultiplier()==1.f && Conditions->OxygenMultiplier()==1.f,TEXT("All effect modifiers recover"));
    }
    UE_LOG(LogTemp,Display,TEXT("BALANCE_TEST %s"),Passed?TEXT("ALL PASSED"):TEXT("FAILED"));
    bSmokeTest=false;FPlatformMisc::RequestExitWithStatus(false,Passed?0:1);
}
