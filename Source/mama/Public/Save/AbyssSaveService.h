// 역할 — 게임 상태와 화물을 JSON으로 저장하고 복원한다.
#pragma once
#include "CoreMinimal.h"
class UObject;
class FJsonObject;
class FJsonValue;
/** Owns save format, validation and disk IO. No UI or browser lifecycle. */
class FAbyssSaveService
{
public:
    static FString SavePath(const UObject* Context,bool bCheckpoint=false);
    static bool HasSave(const UObject* Context,bool bCheckpoint=false);
    static bool SaveRun(const UObject* Context,bool bCheckpoint=false,bool bAllowPause=false);
    static bool LoadRun(const UObject* Context,bool bCheckpoint=false,const FString& Snapshot=FString());
    static TSharedRef<FJsonObject> ReadSummary(const UObject* Context,bool bCheckpoint=false,const FString& Snapshot=FString());
    static TArray<TSharedPtr<FJsonValue>> ReadHistory(const UObject* Context);
};
