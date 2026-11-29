#include "Characters/AbyssBlendAnimInstance.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimationPoseData.h"
#include "AnimationRuntime.h"
#include "Components/SkeletalMeshComponent.h"

UAbyssBlendAnimInstance* UAbyssBlendAnimInstance::Ensure(USkeletalMeshComponent* Mesh)
{
    if (!Mesh) return nullptr;
    if (auto* Existing = Cast<UAbyssBlendAnimInstance>(Mesh->GetAnimInstance())) return Existing;
    Mesh->SetAnimationMode(EAnimationMode::AnimationBlueprint);
    Mesh->SetAnimInstanceClass(StaticClass());
    return Cast<UAbyssBlendAnimInstance>(Mesh->GetAnimInstance());
}

void UAbyssBlendAnimInstance::Play(UAnimSequence* Clip, bool bLoop, float BlendTime)
{
    if (!Clip) return;
    if (Clip == To && bLoop && bToLoop) return;          // 같은 반복 클립은 이어서 재생
    From = To; FromTime = ToTime; bFromLoop = bToLoop;
    To = Clip; ToTime = 0; bToLoop = bLoop;
    Blend = FMath::Max(BlendTime, 0.f);
    Alpha = (From && Blend > 0) ? 0.f : 1.f;
}

static float Advance(const UAnimSequence* Clip, float Time, float Dt, bool bLoop)
{
    if (!Clip) return 0;
    const float Length = FMath::Max(Clip->GetPlayLength(), KINDA_SMALL_NUMBER);
    Time += Dt;
    return bLoop ? FMath::Fmod(Time, Length) : FMath::Min(Time, Length);
}

void UAbyssBlendAnimInstance::NativeUpdateAnimation(float Dt)
{
    Super::NativeUpdateAnimation(Dt);
    const float Step = Dt * PlayRate;
    ToTime = Advance(To, ToTime, Step, bToLoop);
    if (Alpha < 1)
    {
        FromTime = Advance(From, FromTime, Step, bFromLoop);
        Alpha = FMath::Min(1.f, Alpha + Dt / FMath::Max(Blend, KINDA_SMALL_NUMBER));
        if (Alpha >= 1) From = nullptr;
    }
}

FAnimInstanceProxy* UAbyssBlendAnimInstance::CreateAnimInstanceProxy() { return new FAbyssBlendProxy(this); }
void UAbyssBlendAnimInstance::DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy) { delete Proxy; }

void FAbyssBlendProxy::PreUpdate(UAnimInstance* Instance, float Dt)
{
    FAnimInstanceProxy::PreUpdate(Instance, Dt);
    const auto* Blend = CastChecked<UAbyssBlendAnimInstance>(Instance);
    From = Blend->From; To = Blend->To; FromTime = Blend->FromTime; ToTime = Blend->ToTime; Alpha = Blend->Alpha;
}

bool FAbyssBlendProxy::Evaluate(FPoseContext& Output)
{
    if (!To) { Output.ResetToRefPose(); return true; }
    const auto Sample = [](UAnimSequence* Clip, float Time, FPoseContext& Context)
    {
        FAnimationPoseData Data(Context);
        Clip->GetAnimationPose(Data, FAnimExtractContext(static_cast<double>(Time), false));
    };
    if (!From || Alpha >= 1) { Sample(To, ToTime, Output); return true; }
    FPoseContext A(this), B(this);
    Sample(From, FromTime, A);
    Sample(To, ToTime, B);
    FAnimationPoseData PoseA(A), PoseB(B), Result(Output);
    // 부드러운 시작·끝(smoothstep)으로 섞는다.
    const float W = FMath::SmoothStep(0.f, 1.f, Alpha);
    FAnimationRuntime::BlendTwoPosesTogether(PoseA, PoseB, 1.f - W, Result);
    return true;
}
