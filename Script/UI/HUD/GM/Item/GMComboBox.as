class UGMComboBox : UGMItemBase
{

    UPROPERTY(BindWidget)
    UButton Button_35;

    UPROPERTY(BindWidget)
    UTextBlock BtnStr;

    UPROPERTY(BindWidget)
    UComboBoxString ComboBoxString_42;

    UPROPERTY()
    FSubTabInfo_Item ItemCfg;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        Button_35.OnClicked.AddUFunction(this, FName("SelectItem"));
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        Button_35.OnClicked.Unbind(this, FName("SelectItem"));
    }

    void SetData(FSubTabInfo_Item InData) override
    {
        ItemCfg = InData;
        BtnStr.SetText(FText::FromString(ItemCfg.NameStr));
        if(!ItemCfg.InputFuncName.IsNone())
        {
            TArray<FString>  Info;
            CallFuncBy(ItemCfg.InputFuncName, Info);
            ComboBoxString_42.ClearOptions();
            for(int i = 0; i< Info.Num();i++)
            {
                ComboBoxString_42.AddOption(Info[i]);
            }

            if(Info.Num()> 0 )
            {
                ComboBoxString_42.SetSelectedIndex(0);
            }
            
        }
    }

    UFUNCTION()
    void SelectItem()
    {
        if(!ItemCfg.DoFuncName.IsNone())
        {
            if(ComboBoxString_42.GetOptionCount() > 0)
            {
                int32 Index = ComboBoxString_42.GetSelectedIndex();
                CallFuncBy(ItemCfg.DoFuncName, Index);
            }
        }
    }
}