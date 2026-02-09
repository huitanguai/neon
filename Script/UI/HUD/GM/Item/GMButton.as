class UGMButton : UGMItemBase
{

    UPROPERTY(BindWidget)
    UButton Button_35;

    UPROPERTY(BindWidget)
    UTextBlock BtnStr;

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
    }

    UFUNCTION()
    void SelectItem()
    {
        if(!ItemCfg.DoFuncName.IsNone())
        {
            CallFuncBy(ItemCfg.DoFuncName);
        }
    }
}