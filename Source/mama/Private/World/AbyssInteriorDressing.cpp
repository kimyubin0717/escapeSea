// AI 시작
// 역할 — 건물 실내 소품과 표시 조명을 구성한다.
// 들어갈 수 있는 건물의 바닥·벽 설비·입구 표지.
// 블렌더 키트(/Game/IntegratedCity/Interior)를 실내마다 실행 중에 배치한다. 맵 원본은 바꾸지 않는다.
// - 바닥: 녹슨 논슬립 철판 타일로 실내 바닥 전체를 덮는다(충돌 없음, 기존 바닥 높이 그대로).
// - 벽 설비: 입구 반대편 세 벽의 배관과 벽등.
// - 입구: 발광 문턱 패드 + 양쪽 기둥 + 빛기둥이 번쩍인다(피난처 청록, 일반 건물 호박색).
#include "Game/AbyssGameMode.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace
{
    UStaticMesh* KitMesh(const TCHAR* Name)
    {
        return LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/IntegratedCity/Interior/%s.%s"),Name,Name));
    }
    const FLinearColor RefugeGlow(.15f,1.f,.75f),RoomGlow(1.f,.55f,.12f);
}

void AAbyssGameMode::DressCityInteriors()
{
    UStaticMesh* Floor=KitMesh(TEXT("SM_Int_FloorPlate"));
    UStaticMesh* Pad=KitMesh(TEXT("SM_Int_EntryPad"));UStaticMesh* Pylon=KitMesh(TEXT("SM_Int_EntryPylon"));UStaticMesh* Beam=KitMesh(TEXT("SM_Int_EntryBeam"));
    UStaticMesh* Pipe=KitMesh(TEXT("SM_Int_PipeRun"));UStaticMesh* Lamp=KitMesh(TEXT("SM_Int_WallLamp"));
    if(!Floor||!Pad||!Pylon||!Beam||!Pipe||!Lamp){UE_LOG(LogTemp,Warning,TEXT("INTERIOR_DRESSING skipped: kit missing"));return;}
    UMaterialInterface* GlowBase=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/IntegratedCity/Interior/Materials/MI_Int_Glow.MI_Int_Glow"));
    UMaterialInterface* BeamBase=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/IntegratedCity/Interior/Materials/MI_Int_Beam.MI_Int_Beam"));
    if(!GlowBase||!BeamBase)return;

    InteriorDressing=GetWorld()->SpawnActor<AActor>();
    InteriorDressing->Tags.Add(TEXT("AbyssInteriorDressing"));
    auto* Root=NewObject<USceneComponent>(InteriorDressing);InteriorDressing->SetRootComponent(Root);Root->RegisterComponent();
    auto MakeISM=[&](UStaticMesh* Mesh,bool bShadow)
    {
        auto* C=NewObject<UInstancedStaticMeshComponent>(InteriorDressing);
        C->SetStaticMesh(Mesh);C->SetupAttachment(Root);C->SetMobility(EComponentMobility::Movable);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetCastShadow(bShadow);C->RegisterComponent();return C;
    };
    UInstancedStaticMeshComponent* FloorISM=MakeISM(Floor,false);
    UInstancedStaticMeshComponent* PipeISM=MakeISM(Pipe,true);UInstancedStaticMeshComponent* LampISM=MakeISM(Lamp,false);
    // 입구 표지: [0]=일반 건물(호박색), [1]=피난처(청록).
    BeaconMaterials.Reset();
    UInstancedStaticMeshComponent *PadISM[2],*PylonISM[2],*BeamISM[2],*FloorGlowISM[2];
    EntryFloorGlows.Reset();
    for(int32 K=0;K<2;++K)
    {
        auto* Glow=UMaterialInstanceDynamic::Create(GlowBase,this);Glow->SetVectorParameterValue(TEXT("Color"),K?RefugeGlow:RoomGlow);
        auto* Ray=UMaterialInstanceDynamic::Create(BeamBase,this);Ray->SetVectorParameterValue(TEXT("Color"),K?RefugeGlow:RoomGlow);
        BeaconMaterials.Add(Glow);BeaconMaterials.Add(Ray);
        PadISM[K]=MakeISM(Pad,false);PylonISM[K]=MakeISM(Pylon,false);BeamISM[K]=MakeISM(Beam,false);
        for(auto* C:{PadISM[K],PylonISM[K]})
            for(int32 S=0;S<C->GetNumMaterials();++S)
                if(C->GetMaterial(S)&&C->GetMaterial(S)->GetName().Contains(TEXT("Glow")))C->SetMaterial(S,Glow);
        BeamISM[K]->SetMaterial(0,Ray);BeamISM[K]->SetTranslucentSortPriority(1);
        FloorGlowISM[K]=nullptr;
        if(UStaticMesh* Plane=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane")))
            if(UMaterialInterface* GlowFloor=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/IntegratedCity/Props/M_FloorGlow.M_FloorGlow")))
            {
                auto* M=UMaterialInstanceDynamic::Create(GlowFloor,this);M->SetVectorParameterValue(TEXT("Color"),K?RefugeGlow:RoomGlow);
                EntryFloorGlows.Add(M);FloorGlowISM[K]=MakeISM(Plane,false);FloorGlowISM[K]->SetMaterial(0,M);
            }
    }
    BeaconLights.Reset();
    FCollisionQueryParams Query(SCENE_QUERY_STAT(InteriorDressing),false,InteriorDressing);
    if(APawn* P=UGameplayStatics::GetPlayerPawn(this,0))Query.AddIgnoredActor(P);
    auto GroundAt=[&](const FVector& At,float Top,float& Z)
    {
        FHitResult Hit;
        if(!GetWorld()->LineTraceSingleByChannel(Hit,FVector(At.X,At.Y,Top),FVector(At.X,At.Y,-400),ECC_Visibility,Query)||Hit.ImpactNormal.Z<.8f)return false;
        Z=Hit.ImpactPoint.Z;return true;
    };
    int32 Rooms=0,Beacons=0;
    for(int32 R=0;R<CityInteriors.Num();++R)
    {
        const FAbyssCityInterior& Room=CityInteriors[R];
        if(!Room.Roof)continue;
        const bool bBay=Room.Roof->ActorHasTag(TEXT("AbyssInterior_RepairBay")),bCave=Room.Roof->ActorHasTag(TEXT("AbyssInterior_SeaCave"));
        // 입구 방향(실내 → 바깥)과 그 축.
        const FVector Out=(Room.Entrance-Room.Center).GetSafeNormal2D();
        const bool bAlongX=FMath::Abs(Out.X)>FMath::Abs(Out.Y);
        const FVector Axis=bAlongX?FVector(FMath::Sign(Out.X),0,0):FVector(0,FMath::Sign(Out.Y),0);
        const FVector Side(-Axis.Y,Axis.X,0);
        // ---- 입구 표지 ----
        {
            const int32 K=Room.bRefuge?1:0;float GZ=0;
            const FVector Door(Room.Entrance.X,Room.Entrance.Y,0);
            if(!GroundAt(Door,Room.Center.Z+200,GZ))GZ=4;
            const FRotator In=(-Axis).Rotation();
            const float Half=bBay?960.f:340.f;
            PadISM[K]->AddInstance(FTransform(In,FVector(Door.X,Door.Y,GZ+.5f),bBay?FVector(1.4f,3.f,1):FVector(1.4f,1.6f,1)),true);
            for(float S:{-1.f,1.f})PylonISM[K]->AddInstance(FTransform(In,Door+Side*S*Half+FVector(0,0,GZ),FVector(1)),true);
            // 입구 바닥만 빛나게 한다.
            if(FloorGlowISM[K])FloorGlowISM[K]->AddInstance(FTransform(FRotator::ZeroRotator,Door+Axis*60+FVector(0,0,GZ+2),bBay?FVector(9.f,9.f,1):FVector(5.f,5.f,1)),true);
            ++Beacons;
        }
        if(bBay||bCave)continue;   // 정비소·해저 동굴은 고유 바닥과 내부를 유지한다.
        // ---- 바닥 높이: 네 사분점의 가장 낮은 바닥 ----
        float FloorZ=TNumericLimits<float>::Max();
        for(float SX:{-.5f,.5f})for(float SY:{-.5f,.5f})
        {
            float Z;if(GroundAt(Room.Center+FVector(Room.Extent.X*SX,Room.Extent.Y*SY,0),Room.Center.Z-120,Z))FloorZ=FMath::Min(FloorZ,Z);
        }
        if(FloorZ==TNumericLimits<float>::Max())continue;
        ++Rooms;
        const float Wall=60.f;const FVector2D Inner(Room.Extent.X-Wall,Room.Extent.Y-Wall);
        if(Inner.X<200||Inner.Y<200)continue;
        // ---- 바닥 타일(2 m, 방 크기에 맞춰 살짝 늘림) ----
        const int32 NX=FMath::Max(1,FMath::CeilToInt(Inner.X*2/200)),NY=FMath::Max(1,FMath::CeilToInt(Inner.Y*2/200));
        const FVector TileScale(Inner.X*2/(NX*200),Inner.Y*2/(NY*200),1);
        for(int32 IX=0;IX<NX;++IX)for(int32 IY=0;IY<NY;++IY)
            FloorISM->AddInstance(FTransform(FRotator::ZeroRotator,FVector(Room.Center.X-Inner.X+(IX+.5f)*200*TileScale.X,Room.Center.Y-Inner.Y+(IY+.5f)*200*TileScale.Y,FloorZ+.5f),TileScale),true);
        int32 WallIndex=R;
        for(const FVector& Normal:{Axis*-1.f,Side,Side*-1.f})   // 바깥 방향 법선(벽이 있는 쪽)
        {
            const FVector Along(-Normal.Y,Normal.X,0);
            const float Depth=FMath::Abs(Normal.X)>.5f?Inner.X:Inner.Y,Span=FMath::Abs(Normal.X)>.5f?Inner.Y:Inner.X;
            const FRotator Face=(-Normal).Rotation();     // 소품 앞면(+X)이 방 안쪽을 본다.
            const FVector WallPlane=FVector(Room.Center.X,Room.Center.Y,FloorZ)+Normal*Depth;
            // 벽등·배관: 바닥을 차지하지 않는다.
            for(float T=-Span+220;T<=Span-220;T+=520)LampISM->AddInstance(FTransform(Face,WallPlane+Along*T+FVector(0,0,240)),true);
            if((WallIndex&1)&&Span>420)PipeISM->AddInstance(FTransform(Face,WallPlane+Along*(Span*.35f)+FVector(0,0,320),FVector(1)),true);
            const float FirstProp=-Span+170.f,LastProp=Span-170.f;
            if(FirstProp<=LastProp)WallIndex+=1+FMath::FloorToInt((LastProp-FirstProp)/300.f);
        }
        // 실내 조명: 은은한 청록 보조광 하나.
        auto* Fill=NewObject<UPointLightComponent>(InteriorDressing);Fill->SetupAttachment(Root);Fill->SetMobility(EComponentMobility::Movable);
        Fill->SetWorldLocation(FVector(Room.Center.X,Room.Center.Y,FloorZ+330));Fill->SetLightColor(FLinearColor(.55f,.85f,.8f));
        Fill->SetIntensity(3200);Fill->SetAttenuationRadius(FMath::Max(Inner.X,Inner.Y)*1.3f);Fill->SetCastShadows(false);Fill->RegisterComponent();
    }
    UE_LOG(LogTemp,Display,TEXT("INTERIOR_DRESSING rooms=%d beacons=%d floor=%d lamps=%d"),Rooms,Beacons,FloorISM->GetInstanceCount(),LampISM->GetInstanceCount());
    UpdateInteriorBeacons();
}

void AAbyssGameMode::UpdateInteriorBeacons()
{
    if(!InteriorDressing)return;
    // 1.6초마다 두 번 번쩍(약 1.25 Hz, 광과민 기준 3 Hz 미만) + 은은한 바탕 밝기.
    const float T=GetWorld()->GetTimeSeconds(),Phase=FMath::Fmod(T,1.6f);
    auto Flash=[](float X,float At){return FMath::Exp(-FMath::Square((X-At)/.05f));};
    BeaconPulse=.28f+.72f*FMath::Max(Flash(Phase,.1f),Flash(Phase,.36f))+.1f*FMath::Sin(T*2.f);
    const bool bShow=GetEscapePhase()==0;
   for(int32 I=0;I<BeaconMaterials.Num();++I)if(BeaconMaterials[I])BeaconMaterials[I]->SetScalarParameterValue(TEXT("Pulse"),bShow?BeaconPulse:(I%2?0.f:.3f));
    for(UPointLightComponent* L:BeaconLights)if(L)L->SetIntensity(bShow?BeaconLightIntensity*BeaconPulse:0.f);
    for(UMaterialInstanceDynamic* M:EntryFloorGlows)if(M)M->SetScalarParameterValue(TEXT("Strength"),bShow?.35f+.45f*BeaconPulse:0.f);
}
// AI 끝
