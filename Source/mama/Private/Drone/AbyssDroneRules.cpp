// [AI: ChatGPT] 시작 - 탐사 보조 드론 기능 구현
#include "Drone/AbyssDroneComponent.h"
#include "Dom/JsonObject.h"

TArray<float> UAbyssDroneComponent::Scores(const FAbyssDroneNeed& N)
{
    const float Low=1-FMath::Min(FMath::Clamp(N.Oxygen,0.f,1.f),FMath::Clamp(N.Battery,0.f,1.f));
    const float Hurt=FMath::Clamp(1-N.HurtAge/45.f,0.f,1.f),Chase=FMath::Clamp(1-N.ChaseAge/45.f,0.f,1.f);
    return {1+Low*9,1+FMath::Clamp(N.Missing,0,2)*3.5f,1+Hurt*5+Chase*4,1+Chase*7+Hurt*2,1+(1-FMath::Clamp(N.Battery,0.f,1.f))*5+(N.bLight ? 0.f : 2.f),3.f}; // [5] 레이더 확장(ST-059): 상황과 무관한 고정 가중치
}
TArray<int32> UAbyssDroneComponent::Draw(const TArray<float>& Weights,int32 Seed)
{
    const int32 Count=Weights.Num();if(Count<3)return {};
    int32 Best=0;
    for(int32 I=1;I<Count;++I)if(Weights[I]>Weights[Best])Best=I; // Stable ID wins equal scores.
    TArray<int32> Result{Best};FRandomStream Random(Seed);
    while(Result.Num()<3)
    {
        float Total=0;for(int32 I=0;I<Count;++I)if(!Result.Contains(I))Total+=FMath::Max(1.f,Weights[I]);
        float Roll=Random.FRand()*Total;int32 Pick=INDEX_NONE;
        for(int32 I=0;I<Count;++I)if(!Result.Contains(I)){Pick=I;Roll-=FMath::Max(1.f,Weights[I]);if(Roll<0)break;}
        Result.Add(Pick);
    }
    return Result;
}
FString UAbyssDroneComponent::FeatureName(int32 Id)
{
    static const TCHAR* Names[]={TEXT("보급 탐색"),TEXT("부품 탐색"),TEXT("위험 경보"),TEXT("소음 유인"),TEXT("보조 조명"),TEXT("레이더 확장")};
    return Id>=0 && Id<6 ? Names[Id] : TEXT("미선택");
}
FString UAbyssDroneComponent::FeatureEffect(int32 Id)
{
    static const TCHAR* Effects[]={TEXT("35m 안에서 부족한 산소·배터리 보급을 안내합니다. 사용한 보급은 제외합니다."),TEXT("35m 안에서 다음 수리에 부족한 부품을 실제로 주는 미개봉 보급함·회수 지점을 안내합니다."),TEXT("드론 12m 안, 시야가 통하는 적을 빛·소리로 경고합니다. 재경고 간격 8초."),TEXT("[X]로 14m 안의 보이는 지점을 지정합니다. 6초간 소음으로 적을 유인한 뒤 복귀합니다. 재사용 25초."),TEXT("배터리를 소모하지 않는 약한 보조광입니다. 손전등을 꺼도 가까운 적의 빛 감지 거리가 늘어납니다. 은신 중에는 자동으로 꺼집니다."),TEXT("지도 탐지 반경이 50m에서 100m로 넓어집니다. 한 번 탐지된 지역과 건물은 [M] 지도에 계속 남습니다.")};
    return Id>=0 && Id<6 ? Effects[Id] : TEXT("");
}
TSharedRef<FJsonObject> UAbyssDroneComponent::ToJson() const
{
    auto O=MakeShared<FJsonObject>();O->SetBoolField(TEXT("recovered"),State.bRecovered);O->SetNumberField(TEXT("selected"),State.Selected);O->SetNumberField(TEXT("seed"),State.Seed);
    O->SetNumberField(TEXT("cooldown"),State.Cooldown);O->SetNumberField(TEXT("hurtAge"),State.HurtAge);O->SetNumberField(TEXT("chaseAge"),State.ChaseAge);
    TArray<TSharedPtr<FJsonValue>> Candidates,Reasons;
    for(int32 Id:State.Candidates)Candidates.Add(MakeShared<FJsonValueNumber>(Id));
    for(const FString& Reason:State.Reasons)Reasons.Add(MakeShared<FJsonValueString>(Reason));
    O->SetArrayField(TEXT("candidates"),Candidates);O->SetArrayField(TEXT("reasons"),Reasons);return O;
}
bool UAbyssDroneComponent::Deserialize(const TSharedPtr<FJsonObject>& O,FAbyssDroneState& Out)
{
    Out=FAbyssDroneState();if(!O)return true;
    FAbyssDroneState S;double Selected,Seed,Cooldown,Hurt,Chase;
    const TArray<TSharedPtr<FJsonValue>> *Ids,*Reasons;
    if(!O->TryGetBoolField(TEXT("recovered"),S.bRecovered) || !O->TryGetNumberField(TEXT("selected"),Selected) || !O->TryGetNumberField(TEXT("seed"),Seed) ||
       !O->TryGetNumberField(TEXT("cooldown"),Cooldown) || !O->TryGetNumberField(TEXT("hurtAge"),Hurt) || !O->TryGetNumberField(TEXT("chaseAge"),Chase) ||
       !O->TryGetArrayField(TEXT("candidates"),Ids) || !O->TryGetArrayField(TEXT("reasons"),Reasons))return false;
    if(!FMath::IsFinite(Selected)||Selected!=FMath::FloorToDouble(Selected)||Selected< -1||Selected>5 ||
       !FMath::IsFinite(Seed)||Seed!=FMath::FloorToDouble(Seed)||Seed<MIN_int32||Seed>MAX_int32 ||
       !FMath::IsFinite(Cooldown)||Cooldown<0||Cooldown>25 || !FMath::IsFinite(Hurt)||Hurt<0||Hurt>120 || !FMath::IsFinite(Chase)||Chase<0||Chase>120)return false;
    if(Ids->Num()!=(S.bRecovered ? 3 : 0) || Reasons->Num()!=Ids->Num())return false;
    for(int32 I=0;I<Ids->Num();++I)
    {
        double Id;FString Reason;
        if(!(*Ids)[I]->TryGetNumber(Id)||!FMath::IsFinite(Id)||Id<0||Id>5||Id!=FMath::FloorToDouble(Id)||S.Candidates.Contains(int32(Id))||!(*Reasons)[I]->TryGetString(Reason)||Reason.Len()>300)return false;
        S.Candidates.Add(int32(Id));S.Reasons.Add(Reason);
    }
    if(Selected!=-1 && (!S.bRecovered || !S.Candidates.Contains(int32(Selected))))return false;
    if(!S.bRecovered && Cooldown>0)return false;
    S.Selected=int32(Selected);S.Seed=int32(Seed);S.Cooldown=float(Cooldown);S.HurtAge=float(Hurt);S.ChaseAge=float(Chase);Out=MoveTemp(S);return true;
}
// [AI] 끝
