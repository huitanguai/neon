class UDataObject_Value : UDataObject_Base
{
    private TOptional<FString> DefaultStringValue;
    private TOptional<FString> InitialStringValue;
    protected FNeonSettingDataHelperStruct GetterSetter;

    void SetDefaultValueFromString(const FString& InDefaultValue) { DefaultStringValue = InDefaultValue;}

    UFUNCTION(BlueprintOverride)
    bool HasDefaultValue() const
    {
        return DefaultStringValue.IsSet();
    }

    protected FString GetDefaultValueAsString() const { return DefaultStringValue.GetValue();}

    bool HasInitialValue() const
    {
        return InitialStringValue.IsSet();
    }

    protected FString GetInitialValueAsString() const
    {
        return InitialStringValue.IsSet() ? InitialStringValue.GetValue() : "";
    }

    protected void CacheInitialValueFromString(const FString& InValue)
    {
        InitialStringValue = InValue;
    }

    void CacheInitialValueFromGetter()
    {
        if (GetterSetter.IsValid())
        {
            CacheInitialValueFromString(GetterSetter.GetValueAsString());
        }
    }

    void RestoreInitialValue()
    {
        if (InitialStringValue.IsSet() && GetterSetter.IsValid())
        {
            GetterSetter.SetValueFromString(InitialStringValue.GetValue());

            NotifyListDataModified(this);
        }
    }

    bool IsCurrentValueDifferentFromInitial() const
    {
        if (!InitialStringValue.IsSet() || !GetterSetter.IsValid())
        {
            return false;
        }

        const FString CurrentValue = GetterSetter.GetValueAsString();
        const bool bIsDifferent = CurrentValue != InitialStringValue.GetValue();
        if (bIsDifferent)
        {
            Log(f"Setting UnsavedChange Detected: {GetDataID()} Current={CurrentValue} Initial={InitialStringValue.GetValue()}");
        }

        return bIsDifferent;
    }

    void SetDataDynamicGetter(const FString& InGetterFunctionName)
    {
        GetterSetter.SetDataDynamicGetter(InGetterFunctionName);
    }

    void SetDataDynamicSetter(const FString& InSetterFunctionName)
    {
        GetterSetter.SetDataDynamicSetter(InSetterFunctionName);
    }
    
}