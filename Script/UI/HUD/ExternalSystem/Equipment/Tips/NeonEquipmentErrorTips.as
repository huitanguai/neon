struct FEquipmentErrorData 
{
    int32 ErrorLevel = 0;   //0：红色，1：黄色
    FText Msg;
}

class UNeonEquipmentErrorTips : UUserWidget
{
    UPROPERTY(BindWidget)
    UButton BtnHover;

    UPROPERTY(BindWidget)
    UImage ImgErrorIcon;

    FEquipmentErrorData CurErrorData;

    TArray<FName> UIResIDS;
    const int32 MaxErrorLevel = 2;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        BtnHover.OnHovered.AddUFunction(this, n"OnBtnHovered");
        BtnHover.OnUnhovered.AddUFunction(this, n"OnBtnUnHovered");

        _InitConfig();
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        
    }

    void _InitConfig()
    {
        for(int32 i = 0; i < MaxErrorLevel; i++)
        {
            UIResIDS.Add(FName("EquipmentError0" + (i + 1)));
        }
        
    }

    UFUNCTION()
    void SetData(FEquipmentErrorData InErrorData)
    {
        CurErrorData = InErrorData;

        SetErrorIcon();
    }

    void SetErrorIcon()
    {
        if(ImgErrorIcon !=nullptr && UIResIDS.IsValidIndex(CurErrorData.ErrorLevel))
        {
            WidgetFunc::SetImageBrushByUIResID(ImgErrorIcon, UIResIDS[CurErrorData.ErrorLevel]);
        }
    }

    UFUNCTION()
    void OnBtnHovered()
    {
        Log("UNeonEquipmentErrorTips OnBtnHovered");
        FCommonHoverTipData TipData;
        TipData.TxtContent = CurErrorData.Msg;
        ClientGameUitls::ShowCommonHoverTips(TipData);
    }

    UFUNCTION()
    void OnBtnUnHovered()
    {
        Log("UNeonEquipmentErrorTips OnBtnUnHovered");
        ClientGameUitls::HideCommonHoverTips();
    }
}