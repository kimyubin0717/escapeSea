#pragma once
#include "CoreMinimal.h"
class UObject;
class FJsonObject;
class FJsonValue;
/** Owns save format, validation and disk IO. No UI or browser lifecycle. */
class FAbyssSaveService
{
public:
// [AI: ChatGPT] 시작 - 시작 로딩·잠수함 중간 저장 구현
    static FString SavePath(const UObject* Context,bool bCheckpoint=false);
    static bool HasSave(const UObject* Context,bool bCheckpoint=false);
    static bool SaveRun(const UObject* Context,bool bCheckpoint=false,bool bAllowPause=false);
    static bool LoadRun(const UObject* Context,bool bCheckpoint=false,const FString& Snapshot=FString());
// [AI: ChatGPT] 시작 - 플레이 편의·튜토리얼·일시정지 UI 구현
    static TSharedRef<FJsonObject> ReadSummary(const UObject* Context,bool bCheckpoint=false,const FString& Snapshot=FString());
    static TArray<TSharedPtr<FJsonValue>> ReadHistory(const UObject* Context);
// [AI] 끝
// [AI] 끝
};
