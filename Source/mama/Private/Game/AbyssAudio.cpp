#include "Game/AbyssGameMode.h"
#include "Sound/SoundBase.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

void AAbyssGameMode::PlayCue(FName Cue)
{
    if(Cue==TEXT("pickup") || Cue==TEXT("repair_start") || Cue==TEXT("repair_complete") || Cue==TEXT("diver_hurt"))
        if(const APawn* Player=UGameplayStatics::GetPlayerPawn(this,0))
            TriggerWorldEffect(Cue,Player->GetActorLocation()+FVector(0,0,Cue==TEXT("diver_hurt") ? 0.f : -40.f));
    if (IsRunningCommandlet() || FParse::Param(FCommandLine::Get(),TEXT("nosound"))) return;
    TObjectPtr<USoundBase>& Sound=SoundCues.FindOrAdd(Cue);
    if (!Sound) Sound=LoadObject<USoundBase>(nullptr,*(TEXT("/Game/Audio/EscapeSea/SFX/")+Cue.ToString()));
    if (Sound) UGameplayStatics::PlaySound2D(this,Sound,.8f);
}
