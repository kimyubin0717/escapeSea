#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "AbyssDiver.generated.h"

class USphereComponent;
class USkeletalMeshComponent;
class UStaticMeshComponent;
class UAnimSequence;
class UCameraComponent;
class USpringArmComponent;
class USpotLightComponent;
class UPointLightComponent;
class UFloatingPawnMovement;

UCLASS()
class MAMA_API AAbyssDiver : public APawn
{
    GENERATED_BODY()
public:
    AAbyssDiver();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    UPROPERTY() TObjectPtr<USphereComponent> Collision;
    UPROPERTY() TObjectPtr<UFloatingPawnMovement> Movement;
    UPROPERTY() TObjectPtr<USkeletalMeshComponent> DiverMesh;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> HandLamp;
    UPROPERTY() TObjectPtr<UAnimSequence> IdleClip;
    UPROPERTY() TObjectPtr<UAnimSequence> StandingClip;
    UPROPERTY() TObjectPtr<UAnimSequence> GroundPickupClip;
    UPROPERTY() TObjectPtr<UAnimSequence> SwimClip;
    UPROPERTY() TObjectPtr<UAnimSequence> SprintClip;
    UPROPERTY() TObjectPtr<UAnimSequence> CurrentClip;
    UPROPERTY() TMap<FName,TObjectPtr<UAnimSequence>> ActionClips;
    void PlayAction(FName Action);
    bool IsAnimating() const;
    float ActionRemaining=0.f;
    UPROPERTY() TObjectPtr<UCameraComponent> Camera;
    UPROPERTY() TObjectPtr<USpringArmComponent> CameraBoom;
    UPROPERTY() TObjectPtr<USpotLightComponent> Flashlight;
    UPROPERTY() TObjectPtr<UPointLightComponent> DiveGlow;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Bubbles;
    TArray<float> BubbleAges;
    TArray<FVector> BubbleOrigins;
    float BubbleClock = 0;
    float BubbleTime = 0;
    int32 NextBubble = 0;
    int32 BubbleBursts = 0;
    void UpdateBubbles(float DeltaSeconds, bool bBreathing);
    bool bAngledView=true;
    float ViewYaw=180.f;
    float ViewPitch=-50.f;
    void Orbit(float DeltaX, float DeltaY=0.f);
    void ToggleView();
    // 1인칭: 카메라를 머리 위치로 당기고 손전등을 시선 방향으로 맞춘다(C로 전환).
    // 줍기·수리·은신·회수 판정·사망 동작 중에는 몸이 보이도록 잠깐 3인칭으로 보여 준다.
    bool bFirstPerson=false;      // 플레이어가 고른 시점
    bool bFirstPersonShown=false; // 지금 화면에 적용된 시점
    float EyePitch=0.f;
    float ActionViewHold=0.f;
    void ToggleFirstPerson();
    void ShowFirstPerson(bool bOn);
    void MoveDiver(const FVector& Delta);
    bool bSprinting = false;
    // 명시적 검수/시연 전용 이동 벡터. 일반 실행은 0이며 실제 키 입력이 우선한다.
    FVector DemoMove=FVector::ZeroVector;
    bool bDemoSprint=false;
private:
    // [AI: ChatGPT] 시작 - 줍기 포즈의 발끝 바닥 침투 방지
    void KeepPickupAboveFloor();
    // [AI] 끝
    bool bHadGameplayFocus=false;
    float FocusSettling=0.f;
};
