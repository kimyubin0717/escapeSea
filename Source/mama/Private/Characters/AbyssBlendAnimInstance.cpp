// AI 시작
// 역할 — 잠수부와 몬스터의 애니메이션 클립 전환을 처리한다.
#include "Characters/AbyssBlendAnimInstance.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"

static const TCHAR* TemplatePath = TEXT("/Game/IntegratedCity/Animation/ABP_AbyssSlotTemplate.ABP_AbyssSlotTemplate_C");
static const FName Slot = TEXT("DefaultSlot");
static const FName Section = TEXT("Default");   // 동적 몽타주의 유일한 구간 이름

UAbyssBlendAnimInstance* UAbyssBlendAnimInstance::Ensure(USkeletalMeshComponent* Mesh)
{
    if (!Mesh) return nullptr;
    if (auto* Existing = Cast<UAbyssBlendAnimInstance>(Mesh->GetAnimInstance())) return Existing;
    // Reacquire the class after map travel, which can unload the Blueprint.
    UClass* Template = LoadClass<UAnimInstance>(nullptr, TemplatePath);
    if (!Template || !Template->IsChildOf(StaticClass()))
    {
        UE_LOG(LogTemp, Error, TEXT("ANIM_TEMPLATE_MISSING %s (parent must be AbyssBlendAnimInstance)"), TemplatePath);
        return nullptr;
    }
    Mesh->SetAnimationMode(EAnimationMode::AnimationBlueprint);
    Mesh->SetAnimInstanceClass(Template);
    return Cast<UAbyssBlendAnimInstance>(Mesh->GetAnimInstance());
}

void UAbyssBlendAnimInstance::Play(UAnimSequence* Clip, bool bLoop, float BlendTime)
{
    if (!Clip) return;
    if (Clip == To && bLoop && bToLoop) return;          // 같은 반복 클립은 이어서 재생
    Blend = FMath::Max(BlendTime, 0.f);
    FMontageBlendSettings In(Blend); In.Blend.BlendOption = EAlphaBlendOption::HermiteCubic;
    // 아래 그래프로 돌아가는 단발 동작은 마지막 프레임까지 다 보여 준 뒤 0.25초에 걸쳐 빠진다.
    const bool bReturn = !bLoop && bReturnAfterAction;
    FMontageBlendSettings Out(bReturn ? .25f : Blend); Out.Blend.BlendOption = EAlphaBlendOption::HermiteCubic;
    UAnimMontage* Montage = PlaySlotAnimationAsDynamicMontage_WithBlendSettings(Clip, Slot, In, Out, PlayRate, 1, bReturn ? 0.f : -1.f);
    if (!Montage) return;
    Montage->bEnableAutoBlendOut = bReturn;
    if (bLoop) Montage_SetNextSection(Section, Section, Montage);
    From = To; FromMontage = ToMontage;
    To = Clip; ToMontage = Montage; bToLoop = bLoop; ToTime = 0; AppliedRate = PlayRate;
    Alpha = (From && Blend > 0) ? 0.f : 1.f;
}

void UAbyssBlendAnimInstance::StopAction(float BlendTime)
{
    Montage_Stop(BlendTime);
    From = To = nullptr; FromMontage = ToMontage = nullptr; Alpha = 1;
}

void UAbyssBlendAnimInstance::SetTime(float Seconds, bool bKeepBlend)
{
    Montage_SetPosition(ToMontage, Seconds);
    ToTime = Seconds;
    if (bKeepBlend) return;
    if (FromMontage) Montage_Stop(0.f, FromMontage);
    Alpha = 1; From = nullptr; FromMontage = nullptr;
}

void UAbyssBlendAnimInstance::NativeUpdateAnimation(float Dt)
{
    Super::NativeUpdateAnimation(Dt);
    if (ToMontage && !FMath::IsNearlyEqual(AppliedRate, PlayRate)) { Montage_SetPlayRate(ToMontage, PlayRate); AppliedRate = PlayRate; }
    if (ToMontage) ToTime = Montage_GetPosition(ToMontage);
    if (ToMontage && bReturnAfterAction && !bToLoop && !Montage_IsActive(ToMontage)) { To = nullptr; ToMontage = nullptr; }
    if (Alpha < 1)
    {
        Alpha = FMath::Min(1.f, Alpha + Dt / FMath::Max(Blend, KINDA_SMALL_NUMBER));
        if (Alpha >= 1) { From = nullptr; FromMontage = nullptr; }
    }
}
// AI 끝
