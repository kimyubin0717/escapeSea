// [AI: ChatGPT] 시작 - 인벤토리 경량화 회귀 검사
#include "Inventory/AbyssInventoryComponent.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbyssInventoryCacheTest,"Abyss.Inventory.Serialization",
    EAutomationTestFlags::ClientContext|EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FAbyssInventoryCacheTest::RunTest(const FString& Parameters)
{
    auto* Cargo=NewObject<UAbyssInventoryComponent>();int32 Counts[4]={2,1,0,1};Cargo->Sync(Counts);
    const FString Before=Cargo->ToJson();
    for(int32 I=0;I<100;++I)Cargo->Sync(Counts);
    TestEqual(TEXT("Unchanged counts preserve serialized inventory"),Cargo->ToJson(),Before);
    const FString Id=Cargo->Items.Last().Id;bool Moved=false;
    for(int32 Y=0;Y<7&&!Moved;++Y)for(int32 X=0;X<7&&!Moved;++X)
        if((X!=Cargo->Items.Last().X||Y!=Cargo->Items.Last().Y)&&Cargo->Fits(Cargo->Items.Last(),X,Y))Moved=Cargo->Move(Id,X,Y);
    TestTrue(TEXT("Item can be moved into a valid free slot"),Moved);
    const FString AfterMove=Cargo->ToJson();TestTrue(TEXT("Move invalidates serialized cache"),AfterMove!=Before);
    Counts[0]=0;Cargo->Sync(Counts);const FString Reduced=Cargo->ToJson();
    TestTrue(TEXT("Consuming items invalidates cache"),Reduced!=AfterMove);
    TestFalse(TEXT("Mismatched save is rejected"),Cargo->Restore(Before,Counts));
    TestEqual(TEXT("Rejected restore retains cached current contents"),Cargo->ToJson(),Reduced);
    Counts[0]=2;TestTrue(TEXT("Valid legacy inventory restores"),Cargo->Restore(Before,Counts));
    TestEqual(TEXT("Restore updates serialization to restored positions"),Cargo->ToJson(),Before);
    TestTrue(TEXT("Failed move cannot corrupt cache"),!Cargo->Move(Id,99,99)&&Cargo->ToJson()==Before);
    auto* Restored=NewObject<UAbyssInventoryComponent>();int32 Empty[4]={0,0,0,0};
    const FString Legacy=TEXT("[{\"id\":\"cargo-101\",\"kind\":\"flashlight\",\"x\":0,\"y\":0}]");
    TestTrue(TEXT("High existing item ID restores"),Restored->Restore(Legacy,Empty));
    TestTrue(TEXT("A part can be collected after restoring"),Restored->Add(0));
    TestTrue(TEXT("Restored and collected IDs remain unique"),Restored->Items[0].Id!=Restored->Items[1].Id);
    int32 One[4]={1,0,0,0};auto* RoundTrip=NewObject<UAbyssInventoryComponent>();
    TestTrue(TEXT("Save after restore and pickup can load again"),RoundTrip->Restore(Restored->ToJson(),One));
    return true;
}
#endif
// [AI] 끝
