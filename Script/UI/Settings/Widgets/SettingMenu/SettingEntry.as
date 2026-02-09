class USettingEntry : UUserWidget
{
    UPROPERTY(BindWidget)
    private UEntry_Scalar Set_Slider;

    UPROPERTY(BindWidget)
    private UEntry_String Set_Switch;

    void SetData(UDataObject_Base InDataObject)
    {
        if (InDataObject == nullptr)
        {
            SetVisibility(ESlateVisibility::Collapsed);
            return;
        }

        const bool bIsScalar = InDataObject.IsA(UDataObject_Scalar.Get());
        const bool bIsString = InDataObject.IsA(UDataObject_String.Get());

        if (Set_Slider != nullptr)
        {
            Set_Slider.SetVisibility(bIsScalar ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
        }

        if (Set_Switch != nullptr)
        {
            Set_Switch.SetVisibility(bIsString ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
        }

        if (bIsScalar && Set_Slider != nullptr)
        {
            Set_Slider.SetOwningListDataObject(InDataObject);
            SetVisibility(ESlateVisibility::Visible);
            return;
        }

        if (bIsString && Set_Switch != nullptr)
        {
            Set_Switch.SetOwningListDataObject(InDataObject);
            SetVisibility(ESlateVisibility::Visible);
            return;
        }

    }

}