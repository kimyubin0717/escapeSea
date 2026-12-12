// AI 시작
#pragma once
// 역할 — 잠수부와 몬스터의 애니메이션 클립 전환을 처리한다.
#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "AbyssBlendAnimInstance.generated.h"

class UAnimSequence;
class UAnimMontage; 
class USkeletalMeshComponent;

// 클립 전환기. 섞기·재생은 엔진 몽타주가 맡고, 이 클래스는 "지금 어떤 클립인가"만 기억한다.
// 실제 그래프는 에디터 에셋 ABP_AbyssSlotTemplate(템플릿, 부모 = 이 클래스)의 Slot 'DefaultSlot' → 출력이다.
// 템플릿이라 스켈레톤과 무관하게 잠수부·1인칭 팔·모든 몬스터가 같은 에셋을 쓴다.
UCLASS(Transient)
class ESCAPESEA_API UAbyssBlendAnimInstance : public UAnimInstance
{
    GENERATED_BODY()
public:
    // 메시에 템플릿 AnimBP를 붙이고 돌려준다(이미 붙어 있으면 그대로).
    static UAbyssBlendAnimInstance* Ensure(USkeletalMeshComponent* Mesh);
    // 같은 반복 클립이면 무시. BlendTime 동안 이전 클립에서 새 클립으로 섞는다.
    void Play(UAnimSequence* Clip,bool bLoop, float BlendTime = .25f);
    // 현재 클립 위치를 옮긴다. bKeepBlend=false면 이전 클립과의 섞기를 즉시 끝낸다

    void SetTime(float Seconds, bool bKeepBlend = false);
    UAnimSequence* Current() const { return To; }

    // 단발 동작을 끝내고 아래 그래프(이동 자세)로 돌아간다.
    void StopAction(float BlendTime = .25f);
    float PlayRate = 1;
    // true면 단발 클립이 끝난 뒤 아래 그래프로 돌아간다(잠수부). false면 마지막 자세를 유지한다(몬스터·사망).
    bool bReturnAfterAction = false;

    // 상태 값(쓰기는 Play/SetTime으로만).
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> From;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> To;

    float ToTime = 0, Alpha = 1, Blend = .25f;
    bool bToLoop = true;

protected:
    virtual void NativeUpdateAnimation(float Dt) override;

private:
    UPROPERTY(Transient) TObjectPtr<UAnimMontage> ToMontage;
    UPROPERTY(Transient) TObjectPtr<UAnimMontage> FromMontage;
    float AppliedRate = 1;
};

// 잠수부·1인칭 팔 AnimBP(ABP_Diver, ABP_DiverFP)가 읽는 이동 자세.
// 에디터의 Blend Poses by EAbyssDiverPose 노드가 핀마다 클립·섞기 시간·재생 속도를 정한다.
UENUM(BlueprintType)
enum class EAbyssDiverPose : uint8
{ Idle, Swim, SwimFast, Hide, RepairA, RepairB, RepairC };

UCLASS(Transient)

class ESCAPESEA_API UAbyssDiverAnimInstance : public UAbyssBlendAnimInstance
{
    GENERATED_BODY()
public:
    UAbyssDiverAnimInstance() { bReturnAfterAction = true; }
    UPROPERTY(BlueprintReadOnly, Category = "Abyss") EAbyssDiverPose Pose = EAbyssDiverPose::Idle;
    
};
// AI 끝
