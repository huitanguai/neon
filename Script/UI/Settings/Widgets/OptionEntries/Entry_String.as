class UEntry_String : UEntry_Base
{
    UPROPERTY(BindWidget)
    private UNeonCommonRotator WBP_Set_Txt_Item;

    UPROPERTY(BindWidget)
    private UCommonBackBtn Btn_LeftSwitch;

    UPROPERTY(BindWidget)
    private UCommonBackBtn Btn_RightSwitch;

    // UPROPERTY(BindWidget)
    // private USizeBox SboxBtn;

    UPROPERTY(Transient)
    private UDataObject_String CachedOwningStringDataObject;

    UFUNCTION(BlueprintOverride)
    void OnInitialized()
    {
        ViewUtil::BindBtnClick(Btn_LeftSwitch, this, n"OnClickLeftSwitch");
        ViewUtil::BindBtnClick(Btn_RightSwitch, this, n"OnClickRightSwitch");

        WBP_Set_Txt_Item.OnRotated.AddUFunction(this, n"OnRotatorValueChanged");
    }

    UFUNCTION(BlueprintOverride)
    void OnOwningListDataObjectSet(UDataObject_Base InOwningListDataObject)
    {
        Super::OnOwningListDataObjectSet(InOwningListDataObject);

        CachedOwningStringDataObject = Cast<UDataObject_String>(InOwningListDataObject);
        if (CachedOwningStringDataObject == nullptr)
        {
            return;
        }
        
        WBP_Set_Txt_Item.PopulateTextLabels(CachedOwningStringDataObject.GetAvailableOptionsTextArray());
        WBP_Set_Txt_Item.SetSelectedOptionByText(CachedOwningStringDataObject.GetCurrentDisplayText());
    }

    UFUNCTION(BlueprintOverride)
    void OnOwningListDataObjectModified(UDataObject_Base OwningModifiedData, EMyOptionsListDataModifyReason ModifyReason)
    {
        if (CachedOwningStringDataObject != nullptr)
        {
            WBP_Set_Txt_Item.SetSelectedOptionByText(CachedOwningStringDataObject.GetCurrentDisplayText());
        }            
    }

    UFUNCTION(BlueprintOverride)
    void OnToggleEditableState(bool bIsEditable)
    {
        Super::OnToggleEditableState(bIsEditable);

        WBP_Set_Txt_Item.SetIsEnabled(bIsEditable);
        Btn_LeftSwitch.SetIsEnabled(bIsEditable);
        Btn_RightSwitch.SetIsEnabled(bIsEditable);
    }

    UFUNCTION()
    void OnClickLeftSwitch()
    {
        if (CachedOwningStringDataObject != nullptr)
        {
            CachedOwningStringDataObject.BackToPreviousOption();
        }
    }

    UFUNCTION()
    void OnClickRightSwitch()
    {
        if (CachedOwningStringDataObject != nullptr)
        {
            CachedOwningStringDataObject.AdvanceToNextOption();
        }
    }

    UFUNCTION()
    void OnRotatorValueChanged(int32 Value)
    {
        if (CachedOwningStringDataObject != nullptr)
        {
            CachedOwningStringDataObject.OnRotatorInitiatedValueChange(WBP_Set_Txt_Item.GetSelectedText());
        }
    }
    
}