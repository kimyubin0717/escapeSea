
#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AbyssExperienceComponent.generated.h"
class FJsonObject;
class AAbyssGameMode;

struct FAbyssExperienceProgress
{
    int32 Seen=0;
    bool bSkipped=false;
    TArray<FName> Visited;
};

UCLASS()
class ESCAPESEA_API UAbyssExperienceComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UAbyssExperienceComponent();
    enum EHint { Move=1,Look=2,Interact=4,Inventory=8,Timing=16,Oxygen=32,Light=64,Repair=128,Save=256 };
    void Initialize();
    void SetPaused(bool Paused);
    void Advance(float Dt);
    void Mark(int32 Flag){Progress.Seen|=Flag;}
    void SetTutorial(bool Enabled,bool Restart=false);
    FString Tutorial() const;
    FString Area() const;
    TArray<FString> NearbyLandmarks() const;
    TArray<FString> Journal() const;
    FString RoomStatus() const;
    static FString RoomName(FName Key);
    bool SafeRestorePoint(const FVector& Saved,FVector& Out) const;
    bool WarnAmbush(int32 Index);
    void ClearAmbushes(){PendingAmbushes.Empty();}
    TSharedRef<FJsonObject> ToJson() const;
    static bool Deserialize(const TSharedPtr<FJsonObject>& Json,FAbyssExperienceProgress& Out);
    void Restore(const FAbyssExperienceProgress& In);
    FAbyssExperienceProgress Progress;
    float MouseSensitivity=1,Shake=1,LoadGrace=0;
    bool bInvertY=false;
    bool bDarkLighting=true;
    FVector Home=FVector::ZeroVector;
    FVector TutorialOrigin=FVector::ZeroVector;
    UPROPERTY() TObjectPtr<AActor> StatusAnchor;
    UPROPERTY() TArray<TObjectPtr<class UPointLightComponent>> StatusLights;
private:
    AAbyssGameMode* Game() const;
    FName CurrentRoom() const;
    bool bInventoryWasOpen=false;
    float RoomClock=0;
    TMap<int32,float> PendingAmbushes;
};
