class UDataObject_Scalar : UDataObject_Value
{
    private float SliderStepSize = 0.1f;
    private FVector2D DisplayValueRange = FVector2D(0.f, 1.f);
    private FVector2D OutputValueRange = FVector2D(0.f, 1.f);

    // 语音频道UI扩展（可选）
    private bool bIsChannelVoice = false;
    private FLinearColor ChannelColor = FLinearColor::White;

    // private ECommonNumericType DisplayNumericType = ECommonNumericType::Number;
    // private FCommonNumberFormattingOptions NumberFormattingOptions;

    private float StringToFloat(const FString& InString) const
    {
        float OutConvertedValue = 0.f;

        OutConvertedValue = String::Conv_StringToDouble(InString);

	    return OutConvertedValue;
    }

    bool IsCurrentValueDifferentFromInitial() const override
    {
        if (!HasInitialValue() || !GetterSetter.IsValid())
        {
            return false;
        }

        const float CurrentValue = StringToFloat(GetterSetter.GetValueAsString());
        const float InitialValue = StringToFloat(GetInitialValueAsString());
        const bool bIsDifferent = !Math::IsNearlyEqual(CurrentValue, InitialValue, 0.0001f);
        if (bIsDifferent)
        {
            Log(f"Setting UnsavedChange Detected: {GetDataID()} Current={CurrentValue} Initial={InitialValue}");
        }

        return bIsDifferent;
    }

    UFUNCTION(BlueprintOverride)
    protected void OnDataObjectInitialized()
    {
        Super::OnDataObjectInitialized();

        CacheInitialValueFromGetter();
    }


    UFUNCTION(BlueprintOverride)
    private bool CanResetBackToDefaultValue() const
    {
        if (HasDefaultValue() && GetterSetter.IsValid())
        {	
            const float DefaultValue = StringToFloat(GetDefaultValueAsString());
            const float CurrentValue = StringToFloat(GetterSetter.GetValueAsString());

            return !Math::IsNearlyEqual(DefaultValue,CurrentValue,0.01f);
        }

        return false;
    }

    UFUNCTION(BlueprintOverride)
    private bool TryResetBackToDefaultValue()
    {
        if (CanResetBackToDefaultValue())
        {
            if (GetterSetter.IsValid())
            {
                GetterSetter.SetValueFromString(GetDefaultValueAsString());

                NotifyListDataModified(this,EMyOptionsListDataModifyReason::ResetToDefault);

                return true;
            }
        }

        return false;
    }

    UFUNCTION(BlueprintOverride)
    private void OnEditDependencyDataModified(UDataObject_Base ModifiedDependencyData,
                                      EMyOptionsListDataModifyReason ModifyReason)
    {
        Super::OnEditDependencyDataModified(ModifiedDependencyData, ModifyReason);
        
    }

    float GetCurrentValue() const
    {
        if (GetterSetter.IsValid())
        {
            return Math::GetMappedRangeValueClamped(
                OutputValueRange,
                DisplayValueRange,
                StringToFloat(GetterSetter.GetValueAsString())
            );
        }

        return 0.0f;
    }

	void SetCurrentValueFromSlider(float InNewValue)
    {
        if (GetterSetter.IsValid())
        {	
            const float ClampedValue = Math::GetMappedRangeValueClamped(
                DisplayValueRange,
                OutputValueRange,
                InNewValue
            );

            GetterSetter.SetValueFromString(String::Conv_DoubleToString(ClampedValue));

            NotifyListDataModified(this);
        }
    }

    

    void SetSliderStepSize(float InStepSize) { SliderStepSize = InStepSize; }
    // void SetDisplayNumericType(ECommonNumericType InNumericType) { DisplayNumericType = InNumericType; }
    // void SetNumberFormattingOptions(const FCommonNumberFormattingOptions& InFormattingOptions) { NumberFormattingOptions = InFormattingOptions; }
    void SetDisplayValueRange(const FVector2D& InValueRange) { DisplayValueRange = InValueRange; }
    void SetOutputValueRange(const FVector2D& InValueRange) { OutputValueRange = InValueRange; }
    FVector2D GetDisplayValueRange() const { return DisplayValueRange; }
    FVector2D GetOutputValueRange() const { return OutputValueRange; }
    float GetSliderStepSize() const { return SliderStepSize; }
    // ECommonNumericType GetDisplayNumericType() const { return DisplayNumericType; }
    // FCommonNumberFormattingOptions GetNumberFormattingOptions() const { return NumberFormattingOptions; }

    // 语音频道UI绑定接口
    void SetChannel(const FLinearColor& InColor)
    {
        ChannelColor = InColor;
        bIsChannelVoice = true;
    }

    bool IsChannelVoice() const { return bIsChannelVoice; }
    FLinearColor GetChannelColor() const { return ChannelColor; }
}