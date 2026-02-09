class UEntry_Base : UUserWidget
{
    UPROPERTY(BindWidget)
    private UCommonTextBlock TetContent;

    UPROPERTY(Transient)
    private UDataObject_Base CachedOwningDataObject;

    UFUNCTION(BlueprintEvent)
    protected void OnOwningListDataObjectSet(UDataObject_Base InOwningListDataObject)
    {
        if (TetContent != nullptr)
        {
            TetContent.SetText(InOwningListDataObject.GetDisplayName());
        }

        InOwningListDataObject.OnListDataModified.AddUFunction(this,n"OnOwningListDataObjectModified");
        
        // if (!InOwningListDataObject.OnListDataModified.IsBound())
        // {
        // }

        InOwningListDataObject.OnDependencyDataModified.AddUFunction(this,n"OnOwningDependencyDataObjectModified");
        // if (!InOwningListDataObject.OnDependencyDataModified.IsBound())
        // {
        // }

        OnToggleEditableState(InOwningListDataObject.IsDataCurrentlyEditable());

        CachedOwningDataObject = InOwningListDataObject;
    }

    UFUNCTION()
    void SetOwningListDataObject(UDataObject_Base InOwningListDataObject)
    {
        OnOwningListDataObjectSet(InOwningListDataObject);
    }

    UFUNCTION(BlueprintEvent)
    protected void OnOwningListDataObjectModified(UDataObject_Base OwningModifiedData,EMyOptionsListDataModifyReason ModifyReason)
    {

    }

    UFUNCTION(BlueprintEvent)
    protected void OnOwningDependencyDataObjectModified(UDataObject_Base OwningModifiedDependencyData,EMyOptionsListDataModifyReason ModifyReason)
    {
        if (CachedOwningDataObject != nullptr)
        {
            OnToggleEditableState(CachedOwningDataObject.IsDataCurrentlyEditable());
        }
    }

    UFUNCTION(BlueprintEvent)
    protected void OnToggleEditableState(bool bIsEditable)
    {
        
    }

}