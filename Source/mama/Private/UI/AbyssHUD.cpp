#include "UI/AbyssHUD.h"
// [AI: ChatGPT] 시작 - 탐사 보조 드론 기능 구현
#include "Drone/AbyssDroneComponent.h"
// [AI] 끝
#include "Status/AbyssConditionsComponent.h"
#include "UI/AbyssUIComponent.h"
#include "Player/AbyssController.h"
#include "Game/AbyssGameLookup.h"
#include "Engine/Canvas.h"
#include "Components/SkeletalMeshComponent.h"
#include "World/AbyssExplorationComponent.h"
#include "../World/AbyssRoadSupplySpans.h"
#include "Engine/Engine.h"
#include "Kismet/GameplayStatics.h"

void AAbyssHUD::DrawHUD()
{
    Super::DrawHUD();
    const auto* Controller = Cast<AAbyssController>(GetOwningPlayerController());
    const bool bHtmlHUD=Controller && Controller->GameUI && Controller->GameUI->IsConnected();
    const AAbyssGameMode* Game = Abyss::Game(this);
    if (!Canvas || !GEngine || !Game || Canvas->SizeX <= 0 || Canvas->SizeY <= 0) return;

    const float Scale = FMath::Min(Canvas->SizeX / 1600.f, Canvas->SizeY / 900.f);
    const float W = Canvas->SizeX / Scale, H = Canvas->SizeY / Scale;
    const FLinearColor Ink(.82f, .93f, .94f), Muted(.49f, .69f, .7f);
    const FLinearColor PlayerGreen(.22f, 1.f, .12f); // 형광 초록(플레이어)
    const FLinearColor Panel(.008f, .023f, .033f, .94f), Line(.075f, .153f, .179f, 1);
    const FLinearColor Mint(.38f, .89f, .77f), Amber(.96f, .70f, .31f), Danger(1.f, .38f, .33f);
    UFont* Font = GEngine->GetMediumFont();
    const float TextScale = 1.35f * Scale;
    auto Box = [&](float X, float Y, float Width, float Height, FLinearColor Color)
    {
        DrawRect(Color, X*Scale, Y*Scale, Width*Scale, Height*Scale);
    };
    auto Text = [&](const FString& Label, float X, float Y, FLinearColor Color, float Size = 1.f)
    {
        DrawText(Label, Color, X*Scale, Y*Scale, Font, Size*TextScale);
    };
    auto Center = [&](const FString& Label, float X, float Y, FLinearColor Color, float Size = 1.f)
    {
        float Width = 0, Height = 0;
        GetTextSize(Label, Width, Height, Font, Size*TextScale);
        Text(Label, X-Width/(2*Scale), Y, Color, Size);
    };
    auto Card = [&](float X, float Y, float Width, float Height, FLinearColor Accent)
    {
        Box(X+2, Y+4, Width, Height, FLinearColor(0, .009f, .015f, .50f));
        Box(X, Y, Width, Height, Panel);
        Box(X, Y, Width, 1, Line);
        Box(X, Y, 2, Height, Accent);
    };
    auto Meter = [&](float X, float Y, float Width, float Value, FLinearColor Color)
    {
        Box(X, Y, Width, 4, Line);
        const float Fill = FMath::Clamp(Value, 0.f, 1.f);
        if (Fill > 0) Box(X, Y, Width*Fill, 4, Color);
    };
    const APawn* Diver = UGameplayStatics::GetPlayerPawn(this, 0);
    const FAbyssSite* Supply=Game->SurvivalTarget();
    const FAbyssSite* GuideSite = Supply ? Supply : Game->FirstDiveTarget();
    const auto* Drone=Game->DroneSupport.Get();
    // ST-059 탐사 지도 공통: 오른쪽=동(+X), 위=북(+Y)로 위치 안내 문구(동·서·남·북)와 방향을 맞춘다.
    const UAbyssExplorationComponent* Explore=Game->Exploration.Get();
    const bool bFog=Explore&&Explore->GridSize>0;
    auto Known=[&](const FVector& At){return !bFog||Explore->IsRevealed(At);};
    auto IconColor=[&](EAbyssMapIcon Icon)
    {
        switch(Icon)
        {
        case EAbyssMapIcon::RepairBay:return Mint;
        case EAbyssMapIcon::Refuge:return FLinearColor(.35f,.75f,1.f);
        case EAbyssMapIcon::Cave:return FLinearColor(.7f,.5f,1.f);
        case EAbyssMapIcon::Landmark:return Amber;
        case EAbyssMapIcon::Flooded:return FLinearColor(.9f,.82f,.55f);
        case EAbyssMapIcon::House:return FLinearColor(.75f,.6f,.45f);
        case EAbyssMapIcon::Warehouse:return FLinearColor(.55f,.6f,.62f);
        case EAbyssMapIcon::Shop:return FLinearColor(.95f,.55f,.7f);
        default:return FLinearColor(.4f,.42f,.44f);
        }
    };
    auto MapPoint=[&](const FVector& P,float X0,float Y0,float W0,float H0)
    {
        const float E=FMath::Max(1.f,Game->MapHalfExtent);
        return FVector2D(X0+(FMath::Clamp(P.X/E,-1.f,1.f)*.5f+.5f)*W0,Y0+(.5f-FMath::Clamp(P.Y/E,-1.f,1.f)*.5f)*H0);
    };
    auto DrawFog=[&](float X0,float Y0,float W0,float H0)
    {
        if(!bFog||!Explore->FogTexture)return;
        const float K=FMath::Clamp(2*Game->MapHalfExtent/(Explore->GridSize*UAbyssExplorationComponent::CellSize),.01f,1.f);
        DrawTexture(Explore->FogTexture,X0*Scale,Y0*Scale,W0*Scale,H0*Scale,0,1-K,K,K,FLinearColor::White,BLEND_Translucent);
    };
    auto Bearing=[](const FVector& D)
    {
        static const TCHAR* Names[]={TEXT("동"),TEXT("북동"),TEXT("북"),TEXT("북서"),TEXT("서"),TEXT("남서"),TEXT("남"),TEXT("남동")};
        const float A=FMath::RadiansToDegrees(FMath::Atan2(D.Y,D.X));
        return Names[(FMath::RoundToInt(A/45.f)%8+8)%8];
    };
    auto Line2=[&](const FVector2D& A,const FVector2D& B,FLinearColor Color,float Thick){DrawLine(A.X*Scale,A.Y*Scale,B.X*Scale,B.Y*Scale,Color,Thick*Scale);};
    auto Diamond=[&](const FVector2D& C,float R,FLinearColor Color,float Thick)
    {
        const FVector2D N(C.X,C.Y-R),E2(C.X+R,C.Y),S2(C.X,C.Y+R),W2(C.X-R,C.Y);
        Line2(N,E2,Color,Thick);Line2(E2,S2,Color,Thick);Line2(S2,W2,Color,Thick);Line2(W2,N,Color,Thick);
    };
    auto DrawNavigationMap=[&](float MapX,float MapY)
    {
        Card(MapX, MapY, 197, 188, Line);
        Text(Game->bImportedCity ? TEXT("심해 도시") : TEXT("해저"), MapX+14, MapY+10, Mint, .83f);
        Text(TEXT("[M] 지도"), MapX+128, MapY+10, Muted, .7f);
        const float MX = MapX+98, MY = MapY+103;
        const float X0=MX-70,Y0=MY-59,W0=140,H0=118;
        Text(TEXT("북"), MX-6, MY-73, Muted, .67f);
        for (int32 I=-2; I<=2; ++I)
        {
            const float Offset = I*25.f;
            Box(MX+Offset, MY-62, 1, 124, Line);
            Box(MX-72, MY+Offset, 144, 1, Line);
        }
        auto Dot = [&](const FVector& Pos, float Size, FLinearColor Color)
        {
            const FVector2D P=MapPoint(Pos,X0,Y0,W0,H0);
            Box(P.X-Size/2, P.Y-Size/2, Size, Size, Color);
        };
        // 탐지된 곳의 건물·대상만 보인다(정비소는 처음부터).
        if(bFog)for(const auto& B:Explore->Buildings)
            if((B.bDiscovered||B.bAlwaysKnown)&&!B.bVacant)Dot(B.Location,B.bEnterable?4.f:2.f,IconColor(B.Icon)*FLinearColor(1,1,1,B.bEnterable?1.f:.6f));
        for (const FAbyssSite& Site : Game->Sites)
        {
            if (Site.bUsed || Site.Kind == 4) continue;
            const bool bTerminal = Site.Kind >= 5 && Site.Kind <= 8;
            if(!bTerminal&&!Known(Site.Position))continue;
            const bool bSalvage = Site.Kind < 3 || Site.Kind == FAbyssSite::LootCache;
            const FLinearColor DotColor = Site.ResourceDrop == EAbyssResourceDrop::Battery ? FLinearColor(.39f,.66f,1.f) : bSalvage ? Amber : Mint;
            Dot(Site.Position, bTerminal ? 5.f : 3.f, DotColor);
        }
        DrawFog(X0,Y0,W0,H0);
        if (GuideSite && (GuideSite->Kind>=5 || Known(GuideSite->Position)))
        {
            Dot(GuideSite->Position, 12.f, Amber);
            Dot(GuideSite->Position, 6.f, Panel);
        }
        if(bFog&&Explore->Buildings.IsValidIndex(Explore->Waypoint))Diamond(MapPoint(Explore->Buildings[Explore->Waypoint].Location,X0,Y0,W0,H0),6,Ink,1.5f);
        if (Diver)
        {
            const FVector Position = Diver->GetActorLocation();
            // ST-060 플레이어는 형광 초록 점(어두운 테두리)으로 아이템·건물 점과 구분.
            Dot(Position, 11, FLinearColor(0,.02f,0,1)); Dot(Position, 8, PlayerGreen);
            if (Game->Sites.IsValidIndex(Game->HarborHatchIndex))
            {
                const int32 Meters = FMath::RoundToInt(FVector::Dist2D(Position, Game->Sites[Game->HarborHatchIndex].Position)/100.f);
                Text(FString::Printf(TEXT("노틸러스 탑승구  %d m"), Meters), MapX+14, MapY+160, Mint, .78f);
            }
            const auto Sonar = [&](const AActor* Creature, float Range)
            {
                if (Creature && FVector::DistSquared2D(Position, Creature->GetActorLocation()) <= FMath::Square(Range))
                    Dot(Creature->GetActorLocation(), 6, Danger);
            };
            Sonar(Game->Hunter, 950.f);
            for (const FAbyssHunter& Enemy : Game->ExtraHunters) Sonar(Enemy.Actor, 950.f);
            Sonar(Game->RoamingKraken, 1800.f);
        }
    };
    // ST-059 전체 탐사 지도([M]): 안개, 발견한 건물(종류별 색), 선택·웨이포인트, 목록과 범례.
    auto DrawWorldMap=[&]()
    {
        if(!bFog)return;
        const float S0=580,X0=W/2-S0/2-170,Y0=H/2-S0/2+36; // 위쪽 알림(토스트)과 겹치지 않게
        Box(0,0,W,H,FLinearColor(0,.004f,.01f,.6f));
        Card(X0-18,Y0-62,S0+36+340,S0+140,Mint);
        Text(FString::Printf(TEXT("탐사 지도 · 탐지 반경 %dm%s · 탐사율 %.1f%%"),FMath::RoundToInt(Explore->RevealRadius()/100),Explore->RevealRadius()>UAbyssExplorationComponent::BaseRadius?TEXT("(드론 레이더 확장)"):TEXT(""),Explore->ExploredRatio()*100),X0,Y0-50,Mint,1.f);
        // 지도를 보는 동안에도 시간·산소는 흐른다(HTML 계기판은 숨김).
        const float Air=100.f*Game->Oxygen/FMath::Max(1.f,Game->OxygenCapacity);
        Text(FString::Printf(TEXT("산소 %d%% · 손전등 %d%% · 시간은 계속 흐릅니다"),FMath::RoundToInt(Air),FMath::RoundToInt(100.f*Game->BatteryRemaining/FMath::Max(1.f,Game->FlashlightDuration))),X0+S0+24,Y0-50,Air<=30?Danger:Muted,.8f);
        Box(X0,Y0,S0,S0,FLinearColor(.012f,.04f,.055f,1));
        for(int32 I=1;I<8;++I){Box(X0+I*S0/8,Y0,1,S0,Line);Box(X0,Y0+I*S0/8,S0,1,Line);}
        for(const FVector4d& Road:RoadSupplySpans)
        {
            const FVector2D A=MapPoint(FVector(Road.X,Road.W,0),X0,Y0,S0,S0),B=MapPoint(FVector(Road.Y,Road.Z,0),X0,Y0,S0,S0);
            Box(A.X,A.Y,FMath::Max(1.f,float(B.X-A.X)),FMath::Max(1.f,float(B.Y-A.Y)),FLinearColor(.07f,.15f,.17f,1));
        }
        for(const FAbyssSite& Site:Game->Sites)
            if(!Site.bUsed&&Site.Kind<4&&Known(Site.Position)){const FVector2D P=MapPoint(Site.Position,X0,Y0,S0,S0);Box(P.X-2,P.Y-2,4,4,Site.ResourceDrop==EAbyssResourceDrop::Battery?FLinearColor(.39f,.66f,1.f):Site.Kind<3?Amber:Mint);}
        for(int32 I=0;I<Explore->Buildings.Num();++I)
        {
            const auto& B=Explore->Buildings[I];if(!(B.bDiscovered||B.bAlwaysKnown)||B.bVacant)continue;
            const FVector2D P=MapPoint(B.Location,X0,Y0,S0,S0);const float Sz=B.bEnterable?10.f:6.f;
            Box(P.X-Sz/2,P.Y-Sz/2,Sz,Sz,IconColor(B.Icon));
        }
        DrawFog(X0,Y0,S0,S0);
        Text(TEXT("북"),X0+S0/2-7,Y0+4,Muted,.75f);Text(TEXT("동"),X0+S0-22,Y0+S0/2-10,Muted,.75f);
        if(Explore->Buildings.IsValidIndex(Explore->Waypoint))Diamond(MapPoint(Explore->Buildings[Explore->Waypoint].Location,X0,Y0,S0,S0),11,Ink,2.f);
        if(Explore->Buildings.IsValidIndex(Explore->Selected))
        {
            const auto& B=Explore->Buildings[Explore->Selected];const FVector2D P=MapPoint(B.Location,X0,Y0,S0,S0);
            Diamond(P,16,Amber,2.f);Center(B.Name,P.X,P.Y-36<Y0+4?P.Y+20:P.Y-36,Amber,.8f); // 지도 위 끝이면 이름을 아래에
        }
        if(Diver)
        {
            const FVector2D P=MapPoint(Diver->GetActorLocation(),X0,Y0,S0,S0);const FVector F=Diver->GetActorForwardVector();
            Box(P.X-8,P.Y-8,16,16,FLinearColor(0,.02f,0,1));Box(P.X-6,P.Y-6,12,12,PlayerGreen);Line2(P,P+FVector2D(F.X,-F.Y)*22,PlayerGreen,3.f);
        }
        // 목록: 가까운 순, 선택 항목 주변 14개.
        const float LX=X0+S0+24;const auto KnownList=Explore->KnownBuildings();
        Text(FString::Printf(TEXT("발견한 건물 %d곳"),KnownList.Num()),LX,Y0,Ink,.95f);
        const int32 At=FMath::Max(0,KnownList.IndexOfByKey(Explore->Selected));const int32 First=FMath::Clamp(At-6,0,FMath::Max(0,KnownList.Num()-14));
        for(int32 R=0;R<14&&First+R<KnownList.Num();++R)
        {
            const int32 I=KnownList[First+R];const auto& B=Explore->Buildings[I];const float Y=Y0+34+R*28;
            if(I==Explore->Selected)Box(LX-6,Y-3,320,26,FLinearColor(.12f,.09f,.03f,.9f));
            Box(LX,Y+5,10,10,IconColor(B.Icon));
            const int32 M=Diver?FMath::RoundToInt(FVector::Dist2D(Diver->GetActorLocation(),B.Location)/100.f):0;
            Text(FString::Printf(TEXT("%s%s · %dm"),*B.Name,I==Explore->Waypoint?TEXT(" · 웨이포인트"):TEXT(""),M),LX+18,Y,I==Explore->Selected?Amber:Ink,.75f);
        }
        // 범례
        const EAbyssMapIcon Legend[]={EAbyssMapIcon::RepairBay,EAbyssMapIcon::Refuge,EAbyssMapIcon::Cave,EAbyssMapIcon::Landmark,EAbyssMapIcon::Flooded,EAbyssMapIcon::House,EAbyssMapIcon::Warehouse,EAbyssMapIcon::Shop,EAbyssMapIcon::Vacant};
        for(int32 I=0;I<9;++I){const float LXX=X0+(I%5)*122,LY=Y0+S0+10+(I/5)*22;Box(LXX,LY+5,9,9,IconColor(Legend[I]));Text(UAbyssExplorationComponent::IconName(Legend[I]),LXX+14,LY,Muted,.68f);}
        Box(X0+4*122,Y0+S0+10+22+5,9,9,PlayerGreen);Text(TEXT("나(플레이어)"),X0+4*122+14,Y0+S0+10+22,PlayerGreen,.68f);
        Text(TEXT("[↑][↓] 건물 선택 · [Enter]/[E] 웨이포인트 지정·해제 · [M]/[ESC] 닫기 · 지도를 보는 동안 다이버는 멈춥니다"),X0,Y0+S0+56,Muted,.72f);
    };
    // ST-059 웨이포인트 HUD: 화면 안이면 표식, 밖이면 가장자리 화살표, 위쪽에 방향·거리.
    auto DrawWaypoint=[&]()
    {
        if(!bFog||!Explore->Buildings.IsValidIndex(Explore->Waypoint)||Explore->bMapOpen||!Diver||Game->EscapePhase>0||Game->bMenu||Game->bEnded)return;
        const auto& B=Explore->Buildings[Explore->Waypoint];
        const FVector D=B.Location-Diver->GetActorLocation();const int32 Meters=FMath::RoundToInt(D.Size2D()/100.f);
        const FVector S=Canvas->Project(FVector(B.Location.X,B.Location.Y,Diver->GetActorLocation().Z+120));
        const float CX=W/2,CY=H/2;const bool Behind=S.Z<=0;
        const FVector2D P(S.X/Scale,S.Y/Scale);
        if(!Behind&&P.X>70&&P.X<W-70&&P.Y>90&&P.Y<H-90)
        {
            Diamond(P,12,Mint,2.5f);Center(FString::Printf(TEXT("%s · %dm"),*B.Name,Meters),P.X,P.Y-40,Mint,.8f);
        }
        else
        {
            FVector2D Dir=P-FVector2D(CX,CY);if(Behind)Dir=-Dir;if(Dir.IsNearlyZero())Dir=FVector2D(0,-1);Dir.Normalize();
            const FVector2D Edge(CX+Dir.X*(W/2-90),CY+Dir.Y*(H/2-110)),Perp(-Dir.Y,Dir.X);
            const FVector2D Tip=Edge+Dir*28;
            Line2(Tip,Edge-Dir*10+Perp*20,Mint,4.f);Line2(Tip,Edge-Dir*10-Perp*20,Mint,4.f);Line2(Edge-Dir*10+Perp*20,Edge-Dir*10-Perp*20,Mint,3.f);
            Center(FString::Printf(TEXT("%dm"),Meters),Edge.X-Dir.X*34,Edge.Y-Dir.Y*34-10,Mint,.8f);
        }
        Center(FString::Printf(TEXT("웨이포인트 · %s · %s %dm"),*B.Name,Bearing(D),Meters),W/2,158,Mint,.9f);
    };
    // ST-057 손전등 기절 게이지: 비추는 동안 호박색으로 차오르고, 기절하면 하늘색 '눈 멂' 바가 5초간 줄어든다.
    if(!Game->bMenu&&!Game->bEnded&&Game->EscapePhase==0)
        for(const auto& Pair:Game->FlashStuns)
        {
            const AActor* Monster=Pair.Key.Get();const auto& Stun=Pair.Value;
            if(!Monster||(Stun.Blind<=0&&Stun.Lit<.4f))continue;
            const auto* Body=Monster->FindComponentByClass<USkeletalMeshComponent>();
            const FBoxSphereBounds B=Body?Body->Bounds:FBoxSphereBounds(Monster->GetActorLocation(),FVector(100),100);
            const FVector S=Canvas->Project(B.Origin+FVector(0,0,B.BoxExtent.Z+50));
            if(S.Z<=0)continue;
            const bool Blind=Stun.Blind>0;
            const float BX=S.X/Scale-70,BY=S.Y/Scale-10;
            Box(BX-2,BY-2,144,13,FLinearColor(0,.01f,.02f,.8f));
            Box(BX,BY,140*(Blind?Stun.Blind/AAbyssGameMode::FlashBlindTime:Stun.Lit/AAbyssGameMode::FlashStunTime),9,Blind?FLinearColor(.45f,.8f,1.f):Amber);
            if(Blind)Center(TEXT("눈 멂"),BX+70,BY-24,FLinearColor(.6f,.88f,1.f),.85f);
        }
    DrawWaypoint();
    const bool bWorldMap=bFog&&Explore->bMapOpen&&!Game->bMenu&&!Game->bEnded;
    if(bHtmlHUD)
    {
        if(Game->bStartupUIReady&&!Game->bMenu&&!Game->bInventory&&!Game->bEnded&&Game->EscapePhase==0&&!bWorldMap&&(!Drone||(!Drone->bChoiceOpen&&!Drone->bAiming)))
            DrawNavigationMap(1375,350);
        if(bWorldMap)DrawWorldMap();
        return;
    }
    if(bWorldMap){DrawWorldMap();return;}
    const auto Critical = [&](float Percent) { return Percent <= 30 ? Danger : Mint; };
    const float OxygenPercent = 100.f * Game->Oxygen / Game->OxygenCapacity;
    const float Lamp = 100.f * Game->BatteryRemaining / FMath::Max(1.f, Game->FlashlightDuration);
    const int32 Seconds = FMath::Max(0, FMath::FloorToInt(Game->Elapsed));
    const FString Time = FString::Printf(TEXT("%02d:%02d"), Seconds/60, Seconds%60);
// [AI: ChatGPT] 시작 - 탐사 보조 드론 기능 구현
    if(Drone && Drone->bChoiceOpen)
    {
        Box(0,0,W,H,Panel);
        Center(TEXT("탐사 드론 · 기능 하나 선택 · 선택 후 변경 불가"),W/2,80,Mint,1.3f);
        for(int32 I=0;I<Drone->State.Candidates.Num();++I)
        {
            const int32 Id=Drone->State.Candidates[I];const float Y=160+I*170;
            Card(100,Y,W-200,150,Line);
            Text(FString::Printf(TEXT("[%d] %s"),I+1,*UAbyssDroneComponent::FeatureName(Id)),120,Y+15,Mint,1.2f);
            Text(UAbyssDroneComponent::FeatureEffect(Id),120,Y+58,Ink,.75f);
            if(Drone->State.Reasons.IsValidIndex(I))Text(Drone->State.Reasons[I],120,Y+103,Muted,.75f);
        }
        Center(TEXT("[1] [2] [3] 선택 · [ESC] 보류 · 후보 유지 · [G] 다시 열기 · 월드 일시 정지"),W/2,H-65,Muted,.9f);
        return;
    }
    if(Drone && Drone->bAiming)
    {
        Card(W/2-450,H-130,900,90,Mint);
        Center(TEXT("소음 지점 지정 · 14m 안의 바닥 클릭 · [X] / [ESC] 취소"),W/2,H-110,Ink,.9f);
        if(Game->NoticeTime>0)Center(Game->Notice,W/2,H-75,Muted,.8f);
        return;
    }
// [AI] 끝

// [AI: ChatGPT] 시작 - 시작 로딩·잠수함 중간 저장 구현
    if(Game->AtCheckpoint())
    {
        Card(W/2-360,H-90,720,55,Mint);
        Center(TEXT("[E] 잠수함 중간 저장 · 자동 저장과 별도 보관"),W/2,H-75,Ink,.95f);
    }
// [AI] 끝
    if (Game->bEnded)
    {
        const FLinearColor Accent = Game->bWon ? Mint : Danger;
        Box(0, 0, W, H, FLinearColor(.002f, .007f, .012f, .86f));
        Card(W/2-365, H/2-94, 730, 188, Accent);
        Center(Game->bWon ? TEXT("잠수 완료") : TEXT("잠수 실패"), W/2, H/2-66, Accent, 1.8f);
        Center(Game->Ending, W/2, H/2-15, Ink);
        Center(FString::Printf(TEXT("%s    |    [R] 다시 잠수"), *Time), W/2, H/2+40, Muted, .95f);
        return;
    }

    const int32 Stage = Game->NextRepairStage();
    const TCHAR* Names[] = { TEXT("전력 전지"), TEXT("선체 합금"), TEXT("추진 부품") };
    Card(28, 28, 310, 144, Mint);
    Text(Stage<3 ? TEXT("하얀 노틸러스 Mk2를 수리하세요") : TEXT("탈출구 열림"), 47, 41, Mint, .93f);
    for (int32 I=0; I<3; ++I)
    {
        const float Y = 70.f + 22.f*I;
        const FLinearColor Tint = Game->Repaired[I] || I==Stage ? Ink : Muted;
        Text(Names[I], 49, Y, Tint, .88f);
        Text(Game->Repaired[I] ? FString(TEXT("복구됨")) :
            FString::Printf(TEXT("%d / 2"), Game->Inventory[I]), 252, Y,
            Game->Repaired[I] ? Mint : Tint, .85f);
    }
    FString Hint = Stage<3 ? TEXT("금고와 상자를 열어 부품을 항구로 가져오세요.") : TEXT("잠수함으로 돌아가 탈출하세요.");
    if (GuideSite && Diver)
    {
        const TCHAR* Target = Supply ? (Supply->ResourceDrop==EAbyssResourceDrop::Oxygen ? TEXT("산소 보급") : TEXT("손전등 배터리")) : GuideSite->Kind == FAbyssSite::Fins ? TEXT("부두 오리발") :
            GuideSite->Kind == FAbyssSite::Welder ? TEXT("부두 용접기") : TEXT("보급함");
        Hint = FString::Printf(TEXT("%s  %d m  |  금색 표식을 따라가세요"), Target,
            FMath::RoundToInt(FVector::Dist2D(Diver->GetActorLocation(),GuideSite->Position)/100.0));
    }
    Text(Hint, 47, 143, GuideSite ? Amber : Muted, .73f);
    Card(W/2-62, 28, 124, 44, Line);
    Center(Time, W/2, 37, Ink, 1.2f);

    const float StatusX = W-280;
    Card(StatusX, 28, 252, 124, OxygenPercent<=30 ? Danger : Line);
    auto Resource = [&](const TCHAR* Label, float Y, float Value, const FLinearColor& Color)
    {
        Text(Label, StatusX+14, Y, Muted, .8f);
        Text(FString::Printf(TEXT("%d%%"), FMath::CeilToInt(Value)), StatusX+192, Y, Color, .84f);
        Meter(StatusX+14, Y+17, 224, Value/100.f, Color);
    };
    Resource(TEXT("산소"), 40, OxygenPercent, Critical(OxygenPercent));
    Resource(TEXT("체력"), 75, Game->Health, Critical(Game->Health));
    Resource(Game->bLight ? TEXT("손전등") : TEXT("손전등 꺼짐"), 110, Lamp, Critical(Lamp));

    if (Game->Oxygen<=0 || Game->Alert>.15f)
    {
        Card(W/2-214, 84, 428, 44, Danger);
        Center(Game->Oxygen<=0 ? TEXT("산소 고갈  ·  [Q] 예비 산소통 사용") :
            Game->bChasing ? TEXT("추적자 추격 중  ·  시야에서 벗어나세요") : TEXT("근처에 음파 반응"),
            W/2, 96, Danger, .92f);
    }
    if (Game->NoticeTime>0 && !Game->Notice.IsEmpty())
    {
        Card(28, 182, 655, 37, Line);
        Text(Game->Notice, 46, 191, Ink, .78f);
    }

    DrawNavigationMap(W-225,H-260);

    Card(28, H-64, 470, 47, Line);
    Text(TEXT("WASD / 방향키   수영       마우스   시점"), 41, H-57, Ink, .90f);
    Text(TEXT("SHIFT   가속       E   상호작용       F   손전등       TAB   장비"), 41, H-36, Muted, .84f);
    const FLinearColor OxygenTint = OxygenPercent<=30 ? Danger : Mint;
    Text(FString::Printf(TEXT("[Q] 예비 산소   %d"), Game->Inventory[3]), W-211, H-51, OxygenTint, .94f);
    if (Game->FinsRemaining>0)
        Text(FString::Printf(TEXT("오리발 +50%%  ·  %d초"), FMath::CeilToInt(Game->FinsRemaining)), 30, H-110, Mint, .86f);
    if (Game->bHidden) Text(TEXT("해초에 숨음"), 30, H-88, Mint, .86f);
    else if (Game->bInsideBuilding)
        for (const FAbyssCityInterior& Room:Game->CityInteriors)
            if (Room.bInside)
            {
                Text(Room.bRefuge ? TEXT("피난처 · 산소는 계속 줄어듭니다") : TEXT("추적자가 이 건물을 수색할 수 있습니다"),30,H-88,Room.bRefuge ? Mint : Amber,.86f);
                break;
            }
    const auto& Effect=Game->Conditions->GetState();
    const bool Warning=Effect.Pending!=EAbyssCondition::None;
    const uint8 Kind=static_cast<uint8>(Warning ? Effect.Pending : Effect.Active);
    if (Kind>0 && Kind<=4)
    {
        const TCHAR* EffectNames[]={TEXT(""),TEXT("어둠 · 손전등을 켜세요"),TEXT("조작 반전 · 방향을 확인하세요"),TEXT("호흡 가빠짐 · 가속을 멈추세요"),TEXT("저체온 · 도망칠 거리를 더 두세요")};
        Card(W/2-280,H-240,560,80,Amber);
        Center(EffectNames[Kind],W/2,H-225,Amber,.86f);
        Center(FString::Printf(TEXT("%d초 후 %s"),FMath::CeilToInt(Effect.Remaining),Warning ? TEXT("발현 · 아직 조작은 정상입니다") : TEXT("회복")),W/2,H-195,Ink,.80f);
    }
    const bool Salvaging = Game->SalvageSite != INDEX_NONE;
    const int32 Nearby = Game->NearestSite();
    if (Nearby != INDEX_NONE && !Salvaging && !Game->bInventory)
    {
        Card(W/2-313, H-130, 626, 48, Amber);
        Center(Game->SitePrompt(Nearby), W/2, H-117, Ink, 1.f);
    }
    if (Game->RepairProgress>0)
    {
        Center(TEXT("장치 설치 중"), W/2, H-75, Mint, .88f);
        Meter(W/2-170, H-52, 340, Game->RepairProgress/4.f, Mint);
    }

    if (Game->bInventory && !Salvaging)
    {
        const float X=W/2-320, Y=H/2-188;
        Box(0,0,W,H,FLinearColor(0,.007f,.012f,.67f));
        Card(X,Y,640,376,Mint);
        Text(TEXT("잠수 장비함"),X+24,Y+15,Ink,1.45f);
        Text(TEXT("[Tab] 닫기"),X+504,Y+20,Muted,.86f);
        auto Slot=[&](int32 Column,float Row,const FString& Label,const FString& Value,FLinearColor Tint)
        {
            const float Left=X+24+Column*150;
            Box(Left,Row,140,78,FLinearColor(.026f,.06f,.076f));
            Box(Left,Row,140,2,Tint);
            Text(Label,Left+8,Row+10,Ink,.84f);
            Text(Value,Left+8,Row+43,Tint,.84f);
        };
        Text(TEXT("보급품"),X+24,Y+65,Mint,.85f);
        for (int32 K=0;K<3;++K)
            Slot(K,Y+92,Names[K],FString::Printf(TEXT("%d개 보유  ·  %s"),Game->Inventory[K],
                Game->Repaired[K] ? TEXT("장착됨") : TEXT("2개 필요")),Game->Repaired[K] ? Mint : Amber);
        Slot(3,Y+92,TEXT("산소통"),FString::Printf(TEXT("%d개 보유  [Q]"),Game->Inventory[3]),Mint);
        Text(TEXT("잠수 장비"),X+24,Y+192,Mint,.85f);
        Slot(0,Y+220,TEXT("손전등"),FString::Printf(TEXT("%d초  [F]"),FMath::CeilToInt(Game->BatteryRemaining)),Mint);
        Slot(1,Y+220,TEXT("오리발"),Game->FinsRemaining>0 ? FString::Printf(TEXT("%d초 남음"),FMath::CeilToInt(Game->FinsRemaining)) : FString(TEXT("미사용")),Game->FinsRemaining>0 ? Mint : Muted);
        Slot(2,Y+220,TEXT("용접기"),Game->bHasWelder ? TEXT("장착") : TEXT("항구에 있음"),Game->bHasWelder ? Mint : Amber);
        Text(Stage<3 ? FString::Printf(TEXT("다음: %d단계  ·  %s"),Stage+1,Names[Stage]) : FString(TEXT("수리 완료. 탈출구로 돌아가세요.")),X+24,Y+332,Ink,.92f);
    }
    if (Salvaging)
    {
        const float X = W/2-270, Y = H/2-72, Width = 492;
        Card(X, Y, 540, 144, Amber);
        Text(Game->Sites[Game->SalvageSite].Kind==FAbyssSite::LootCache ? FString::Printf(TEXT("%s 열기"), *Game->Sites[Game->SalvageSite].Name) : FString(TEXT("부품 회수")), X+24, Y+16, Ink, 1.25f);
        Text(TEXT("[Space] 표시가 초록 구간에 있을 때 멈추세요."), X+24, Y+47, Muted, .88f);
        Box(X+24, Y+77, Width, 15, Line);
        Box(X+24+Width*Game->SalvageTarget, Y+77, Width*Game->SalvageWindow, 15, Mint);
        const float Phase = FMath::Clamp(Game->SalvageTime/FMath::Max(.01f, Game->SalvageDuration), 0.f, 1.f);
        Box(X+22+Width*Phase, Y+71, 4, 27, Ink);
        Text(TEXT("실패하면 28m 안의 괴물이 소리를 듣습니다."), X+24, Y+110, Amber, .82f);
    }
}

