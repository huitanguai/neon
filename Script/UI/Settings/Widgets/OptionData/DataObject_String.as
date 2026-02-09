class UDataObject_String : UDataObject_Value
{
    protected FString CurrentStringValue;
	protected FText CurrentDisplayText;
	protected TArray<FString> AvailableOptionsStringArray;
	protected TArray<FText> AvailableOptionsTextArray;

    const TArray<FText>& GetAvailableOptionsTextArray() const { return AvailableOptionsTextArray; }
    const FText GetCurrentDisplayText() const { return CurrentDisplayText; }

    UFUNCTION(BlueprintOverride)
    protected void OnDataObjectInitialized()
    {
        if (!AvailableOptionsStringArray.IsEmpty())
        {
            CurrentStringValue = AvailableOptionsStringArray[0];
        }

        if (HasDefaultValue())
        {
            CurrentStringValue = GetDefaultValueAsString();
        }

        if (GetterSetter.IsValid())
        {
            const FString RawGetterValue = GetterSetter.GetValueAsString();
            Log(f"----------Setting Getter RawValue: {GetDataID()} Value={RawGetterValue}");
            if (!RawGetterValue.IsEmpty())
            {
                CurrentStringValue = RawGetterValue;
            }
        }

        if (!TrySetDisplayTextFromStringValue(CurrentStringValue))
        {
            CurrentDisplayText = FText::FromString("Invalid Option");
        }

        CacheInitialValueFromString(CurrentStringValue);
    }

    void CacheInitialValueFromActual()
    {
        if (GetterSetter.IsValid())
        {
            const FString ActualValue = GetterSetter.GetValueAsString();
            if (!ActualValue.IsEmpty())
            {
                CurrentStringValue = ActualValue;
                TrySetDisplayTextFromStringValue(CurrentStringValue);
            }
        }

        CacheInitialValueFromString(CurrentStringValue);
    }

    void CacheInitialValueFromGetter() override
    {
        CacheInitialValueFromActual();
    }

    void RestoreInitialValue() override
    {
        if (!HasInitialValue())
        {
            return;
        }

        CurrentStringValue = GetInitialValueAsString();
        if (!TrySetDisplayTextFromStringValue(CurrentStringValue))
        {
            CurrentDisplayText = FText::FromString("Invalid Option");
        }

        if (GetterSetter.IsValid())
        {
            GetterSetter.SetValueFromString(CurrentStringValue);
        }

        NotifyListDataModified(this);
        
    }

    bool IsCurrentValueDifferentFromInitial() const override
    {
        if (!HasInitialValue())
        {
            return false;
        }

        FString CurrentValue = CurrentStringValue;
        if (GetterSetter.IsValid())
        {
            CurrentValue = GetterSetter.GetValueAsString();
        }

        const bool bIsDifferent = CurrentValue != GetInitialValueAsString();
        if (bIsDifferent)
        {
            Log(f"Setting UnsavedChange Detected: {GetDataID()} Current={CurrentValue} Initial={GetInitialValueAsString()}");
        }

        return bIsDifferent;
    }
        
    void AddDynamicOption(const FString& InStringValue,const FText& InDisplayText)
    {
        AvailableOptionsStringArray.Add(InStringValue);
	    AvailableOptionsTextArray.Add(InDisplayText);
    }

    void AdvanceToNextOption()
    {
        if (AvailableOptionsStringArray.IsEmpty() || AvailableOptionsTextArray.IsEmpty())
        {
            return;
        }

        const int32 CurrentDisplayIndex = AvailableOptionsStringArray.FindIndex(CurrentStringValue);
        const int32 NextIndexToDisplay = CurrentDisplayIndex + 1;

        const bool bIsNextIndexValid = AvailableOptionsStringArray.IsValidIndex(NextIndexToDisplay);

        if (bIsNextIndexValid)
        {
            CurrentStringValue = AvailableOptionsStringArray[NextIndexToDisplay];
        }
        else
        {
            CurrentStringValue = AvailableOptionsStringArray[0];
        }

        TrySetDisplayTextFromStringValue(CurrentStringValue);

        if (GetterSetter.IsValid())
        {
            GetterSetter.SetValueFromString(CurrentStringValue);

            Log(f"DataDynamicSetter is used. The latest value from Getter: {GetterSetter.GetValueAsString()}");

            NotifyListDataModified(this);
        }
    }

    void BackToPreviousOption()
    {
        if (AvailableOptionsStringArray.IsEmpty() || AvailableOptionsTextArray.IsEmpty())
        {
            return;
        }

        const int32 CurrentDisplayIndex = AvailableOptionsStringArray.FindIndex(CurrentStringValue);
        const int32 PreviousIndexToDisplay = CurrentDisplayIndex - 1;

        const bool bIsPreviousIndexValid = AvailableOptionsStringArray.IsValidIndex(PreviousIndexToDisplay);

        if (bIsPreviousIndexValid)
        {
            CurrentStringValue = AvailableOptionsStringArray[PreviousIndexToDisplay];
        }
        else
        {
            CurrentStringValue = AvailableOptionsStringArray[AvailableOptionsStringArray.Num() - 1];
        }

        TrySetDisplayTextFromStringValue(CurrentStringValue);

        if (GetterSetter.IsValid())
        {
            GetterSetter.SetValueFromString(CurrentStringValue);

            Log(f"DataDynamicSetter is used. The latest value from Getter: {GetterSetter.GetValueAsString()}");

            NotifyListDataModified(this);
        }
    }

    void OnRotatorInitiatedValueChange(const FText& InNewSelectedText)
    {
        const int32 FoundIndex = AvailableOptionsTextArray.FindIndex(InNewSelectedText);

        if(FoundIndex != -1 && AvailableOptionsStringArray.IsValidIndex(FoundIndex))
        {
            CurrentStringValue = AvailableOptionsStringArray[FoundIndex];
            CurrentDisplayText = InNewSelectedText;

            if (GetterSetter.IsValid())
            {
                GetterSetter.SetValueFromString(CurrentStringValue);

                NotifyListDataModified(this);
            }
        }
    }

    UFUNCTION(BlueprintOverride)
    protected bool CanResetBackToDefaultValue() const
    {
        return HasDefaultValue() && CurrentStringValue != GetDefaultValueAsString();
    }

    UFUNCTION(BlueprintOverride)
    protected bool TryResetBackToDefaultValue()
    {
        if (CanResetBackToDefaultValue())
        {
            CurrentStringValue = GetDefaultValueAsString();

            TrySetDisplayTextFromStringValue(CurrentStringValue);

            if (GetterSetter.IsValid())
            {
                GetterSetter.SetValueFromString(CurrentStringValue);

                NotifyListDataModified(this,EMyOptionsListDataModifyReason::ResetToDefault);

                return true;
            }
        }

        return false;
    }

    UFUNCTION(BlueprintOverride)
    protected bool CanSetToForcedStringValue(const FString& InForcedValue) const
    {
        return CurrentStringValue != InForcedValue;
    }

    UFUNCTION(BlueprintOverride)
    protected void OnSetToForcedStringValue(const FString& InForcedValue)
    {
        CurrentStringValue = InForcedValue;
        TrySetDisplayTextFromStringValue(CurrentStringValue);

        if (GetterSetter.IsValid())
        {
            GetterSetter.SetValueFromString(CurrentStringValue);

            NotifyListDataModified(this,EMyOptionsListDataModifyReason::DependencyModified);
        }
        
    }

    protected bool TrySetDisplayTextFromStringValue(const FString& InStringValue)
    {
        const int32 CurrentFoundIndex = AvailableOptionsStringArray.FindIndex(InStringValue);

        if (AvailableOptionsTextArray.IsValidIndex(CurrentFoundIndex))
        {
            CurrentDisplayText = AvailableOptionsTextArray[CurrentFoundIndex];

            return true;
        }

        return false;
    }
}



class UDataObject_StringBool : UDataObject_String
{
    private const FString TrueString = "True";
    private const FString FalseString = "False";

    private void TryInitBoolValues()
    {
        if (!AvailableOptionsStringArray.Contains(TrueString))
        {
            AddDynamicOption(TrueString, NeonL10N::GetCodeText("Setting_Option_ON"));
        }

        if (!AvailableOptionsStringArray.Contains(FalseString))
        {
            AddDynamicOption(FalseString, NeonL10N::GetCodeText("Setting_Option_OFF"));
        }
    }

    UFUNCTION(BlueprintOverride)
    protected void OnDataObjectInitialized()
    {
        TryInitBoolValues();

        Super::OnDataObjectInitialized();
    }

    void OverrideTrueDisplayText(const FText& InNewTrueDisplayText)
    {
        if (!AvailableOptionsStringArray.Contains(TrueString))
        {
            AddDynamicOption(TrueString,InNewTrueDisplayText);
        }
    }

    void OverrideFalseDisplayText(const FText& InNewFalseDisplayText)
    {
        if (!AvailableOptionsStringArray.Contains(FalseString))
        {
            AddDynamicOption(FalseString,InNewFalseDisplayText);
        }
    }

    void SetTrueAsDefaultValue()
    {
        SetDefaultValueFromString(TrueString);
    }

    void SetFalseAsDefaultValue()
    {
        SetDefaultValueFromString(FalseString);
    }
}




class UDataObject_StringInteger : UDataObject_String
{
    UFUNCTION(BlueprintOverride)
    void OnDataObjectInitialized()
    {
        Super::OnDataObjectInitialized();
        
        if (!TrySetDisplayTextFromStringValue(CurrentStringValue))
        {
            CurrentDisplayText = NeonL10N::GetCodeText("Setting_Option_Custom");
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnEditDependencyDataModified(UDataObject_Base ModifiedDependencyData,
                                      EMyOptionsListDataModifyReason ModifyReason)
    {
        if (GetterSetter.IsValid())
        {	
            if (CurrentStringValue == GetterSetter.GetValueAsString())
            {
                return;
            }

            CurrentStringValue = GetterSetter.GetValueAsString();

            if (!TrySetDisplayTextFromStringValue(CurrentStringValue))
            {
                CurrentDisplayText = NeonL10N::GetCodeText("Setting_Option_Custom");
            }

            NotifyListDataModified(this,EMyOptionsListDataModifyReason::DependencyModified);
        }

        Super::OnEditDependencyDataModified(ModifiedDependencyData, ModifyReason);
        
    }

    void AddIntegerOption(int32 InIntegerValue, const FText& InDisplayText)
    {
        AddDynamicOption(String::Conv_IntToString(InIntegerValue),InDisplayText);
    }
}




class UDataObject_StringEnum : UDataObject_String
{
    void AddEnumOption(UEnum InEnumType, int64 InEnumValue, const FText& InDisplayText)
    {
        if (InEnumType == nullptr)
        {
            return;
        }

        const FString ConvertedEnumString = InEnumType.GetNameStringByValue(InEnumValue);

        AddDynamicOption(ConvertedEnumString,InDisplayText);
    }

    int64 GetCurrentValueAsEnum(UEnum InEnumType) const
    {
        if (InEnumType == nullptr)
        {
            return 0;
        }

        return InEnumType.GetValueByNameString(CurrentStringValue);
    }

    void SetDefaultValueFromEnumOption(UEnum InEnumType, int64 InEnumValue)
    {
        if (InEnumType == nullptr)
        {
            return;
        }

        const FString ConvertedEnumString = InEnumType.GetNameStringByValue(InEnumValue);

        SetDefaultValueFromString(ConvertedEnumString);
    }
}