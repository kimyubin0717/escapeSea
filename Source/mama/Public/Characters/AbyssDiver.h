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
    virtual void CalcCamera(float DeltaTime,FMinimalViewInfo& OutResult) override;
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
    // ST-063 1인칭 팔: 카메라에 붙은 본인 전용 팔(같은 잠수부 메시, 머리·다리 숨김)과 손전등 모델.
    // 동작 클립은 Content/IntegratedCity/Player/FirstPerson/FP_*(Tools/Presentation/build_diver_fp_actions.py).
    UPROPERTY() TObjectPtr<USkeletalMeshComponent> FPArms;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> FPLamp;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> FPPickup;
    UPROPERTY() TObjectPtr<UPointLightComponent> FPFill;
    UPROPERTY() TMap<FName,TObjectPtr<UAnimSequence>> FPClips;
    FName FPAction=NAME_None;      // 지금 재생 중인 1인칭 단발 동작
    float FPActionRemaining=0.f;
    bool bFPLampGripped=false;     // ST-064 손전등을 FP_Idle 쥔 자리에서 손 뼈에 고정했는지
    void PlayFirstPerson(FName Clip);
    void PlayGearPickup(AActor* Source);
    void UpdateFirstPerson(float Dt, bool bMoving);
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
    // 플레이 시선과 손전등은 눈 카메라를 기준으로 유지한다.
    float ViewYaw=180.f;
    float EyePitch=0.f;
    void Orbit(float DeltaX, float DeltaY=0.f);
    void MoveDiver(const FVector& Delta);
    bool bSprinting = false;
    // 명시적 검수/시연 전용 이동 벡터. 일반 실행은 0이며 실제 키 입력이 우선한다.
    FVector DemoMove=FVector::ZeroVector;
    bool bDemoSprint=false;
private:
    FTransform FrameRepairView(const UStaticMeshComponent& Hull,float Aspect) const;
    FTransform RepairView;
    float RepairViewAspect=0.f;
    bool bRepairView=false;
    TWeakObjectPtr<AActor> GearBeforeGrip;
    void FinishGearPickup();
    // [AI: ChatGPT] 시작 - 줍기 포즈의 발끝 바닥 침투 방지
    void KeepPickupAboveFloor();
    // [AI] 끝
    bool bHadGameplayFocus=false;
    float FocusSettling=0.f;
};
