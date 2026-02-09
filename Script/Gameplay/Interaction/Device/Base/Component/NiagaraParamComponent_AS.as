namespace InteractNiagaraParam
{
    struct FNSCurveFloatDynamicData
    {
        UNiagaraComponent NSComp = nullptr;
        UCurveFloat CurveFloatValue = nullptr;
        float AccumulateTime = 0.f;
        FString ParamName = "";
    }    

    enum ENSValueType
    {
        Float,
        CurveFloat,
        LinearColor
    }

    struct FNSParamFrame
    {
        UPROPERTY(EditAnywhere)
        TMap<FString, FParamTypeToValue> NameToValueDic;
    }

    struct FParamTypeToValue
    {
        UPROPERTY(EditAnywhere, meta=(DisplayName="特效值类型"))
        ENSValueType Type = ENSValueType::Float;

        UPROPERTY(EditAnywhere, meta=(EditCondition = "Type == ENSValueType::Float", EditConditionHides))
        float FloatValue;

        UPROPERTY(EditAnywhere, meta=(EditCondition = "Type == ENSValueType::LinearColor", EditConditionHides))
        FLinearColor ColorValue;

        UPROPERTY(EditAnywhere, meta=(EditCondition = "Type == ENSValueType::CurveFloat", EditConditionHides))
        UCurveFloat CurveFloatValue;
    }
}

class UNiagaraParamComponent_AS : UActorComponent
{
    private TArray<InteractNiagaraParam::FNSCurveFloatDynamicData> NSDynamicArr;

    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaSeconds)
    {
        if(NSDynamicArr.Num() > 0)
        {
            for(int32 Index = NSDynamicArr.Num() - 1; Index >= 0 ; Index--)
            {
                InteractNiagaraParam::FNSCurveFloatDynamicData& NSDynamic = NSDynamicArr[Index];
                if (IsValid(NSDynamic.NSComp) && IsValid(NSDynamic.CurveFloatValue) && !NSDynamic.ParamName.IsEmpty())
                {
                    float32 Min = 1.0f;
                    float32 MaxValue = 1.0f;
                    NSDynamic.CurveFloatValue.GetTimeRange(Min, MaxValue);
                    NSDynamic.AccumulateTime += DeltaSeconds;
                    if (NSDynamic.AccumulateTime <= MaxValue)
                    {
                        float NewValue = NSDynamic.CurveFloatValue.GetFloatValue(NSDynamic.AccumulateTime);
                        //UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"[NiagaraParam] Set {NSDynamic.ParamName} To {NewValue}");
                        NSDynamic.NSComp.SetNiagaraVariableFloat(NSDynamic.ParamName, NewValue);
                    }
                    else
                    {
                        NSDynamicArr.RemoveAtSwap(Index);
                    }
                }
            }
        }
    }

    void ApplyConfigToComp(UNiagaraComponent InNSComp, InteractNiagaraParam::FNSParamFrame InParam)
    {
        if (!IsValid(InNSComp))
            return;

        for(auto& Tmp : InParam.NameToValueDic)
        {
            InteractNiagaraParam::ENSValueType ValueType = Tmp.GetValue().Type;
            FString ParamName = Tmp.GetKey();
            switch (ValueType)
            {
            case InteractNiagaraParam::ENSValueType::Float:
                UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"[NiagaraParam] Set {ParamName} To {Tmp.GetValue().FloatValue}");
                InNSComp.SetNiagaraVariableFloat(ParamName, Tmp.GetValue().FloatValue);
                break;

            case InteractNiagaraParam::ENSValueType::LinearColor:
                UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"[NiagaraParam] Set {ParamName} To {Tmp.GetValue().ColorValue}");
                InNSComp.SetNiagaraVariableLinearColor(ParamName, Tmp.GetValue().ColorValue);
                break;

            case InteractNiagaraParam::ENSValueType::CurveFloat:
                if (IsValid(Tmp.GetValue().CurveFloatValue))
                {
                    InteractNiagaraParam::FNSCurveFloatDynamicData DynamicData = InteractNiagaraParam::FNSCurveFloatDynamicData();
                    DynamicData.NSComp = InNSComp;
                    DynamicData.CurveFloatValue = Tmp.GetValue().CurveFloatValue;
                    DynamicData.AccumulateTime = 0.f;
                    DynamicData.ParamName = ParamName;
                    NSDynamicArr.Add(DynamicData); 
                }
                break;
            }
        }
    }
}