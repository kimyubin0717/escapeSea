#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "AbyssBlendAnimInstance.generated.h"

class UAnimSequence;
class USkeletalMeshComponent;

// 애니메이션 블루프린트 없이 두 클립을 짧게 섞어 전환하는 재생기.
// 이전에는 PlayAnimation으로 즉시 바꿔 대기↔수영↔공격 전환마다 자세가 끊겼다.
UCLASS(Transient)
class MAMA_API UAbyssBlendAnimInstance : public UAnimInstance
{
    GENERATED_BODY()
public:
    // 메시에 이 재생기를 붙이고 돌려준다(이미 붙어 있으면 그대로).
    static UAbyssBlendAnimInstance* Ensure(USkeletalMeshComponent* Mesh);
    // 같은 클립이면 무시. BlendTime 동안 이전 클립에서 새 클립으로 섞는다.
    void Play(UAnimSequence* Clip, bool bLoop, float BlendTime = .25f);
    void SetTime(float Seconds) { ToTime = Seconds; Alpha = 1; }
    UAnimSequence* Current() const { return To; }
    float PlayRate = 1;

    UPROPERTY(Transient) TObjectPtr<UAnimSequence> From;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> To;
    float FromTime = 0, ToTime = 0, Alpha = 1, Blend = .25f;
    bool bFromLoop = true, bToLoop = true;
protected:
    virtual void NativeUpdateAnimation(float Dt) override;
    virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
    virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy) override;
};

struct FAbyssBlendProxy : public FAnimInstanceProxy
{
    FAbyssBlendProxy() = default;
    explicit FAbyssBlendProxy(UAnimInstance* Instance) : FAnimInstanceProxy(Instance) {}
    UAnimSequence* From = nullptr; UAnimSequence* To = nullptr;
    float FromTime = 0, ToTime = 0, Alpha = 1;
protected:
    virtual void PreUpdate(UAnimInstance* Instance, float Dt) override;
    virtual bool Evaluate(FPoseContext& Output) override;
};
