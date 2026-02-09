class UGMInputText : UGMItemBase
{
    UPROPERTY(BindWidget)
    UEditableText inputTxt;

    UPROPERTY(BindWidget)
    USizeBox tipClip;

    UPROPERTY(BindWidget)
    UCommonTextBlock BtnStr;

    UPROPERTY()
    FSubTabInfo_Item ItemCfg;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        inputTxt.OnTextCommitted.AddUFunction(this, FName("SelectItem"));
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        inputTxt.OnTextCommitted.Unbind(this, FName("SelectItem"));
    }

    void SetData(FSubTabInfo_Item InData) override
    {
        ItemCfg = InData;
        if(!ItemCfg.ToolTip.IsEmpty())
        {
            ViewUtil::SetActive(tipClip,true,true);
            tipClip.SetToolTipText(FText::FromString(ItemCfg.ToolTip));
        }
        else
        {
            ViewUtil::SetActive(tipClip,false);
        }

        BtnStr.SetText(FText::FromString(ItemCfg.NameStr));

        if(!ItemCfg.InputFuncName.IsNone())
        {
            FString Str;
            CallFuncBy(ItemCfg.InputFuncName, Str);
            inputTxt.SetText(FText::FromString(Str));
            // ViewUtil.PrintString(string.format("%s :%s", inputFuc,inputStr))
        }
    }

    UFUNCTION()
    void SelectItem(const FText&in Text, ETextCommit CommitMethod)
    {
        if(!ItemCfg.DoFuncName.IsNone())
        {
            FString Str = Text.ToString();
            
            // if(Str.IsNumeric())
            // {
            //     int32 Num = String::Conv_StringToInt(Str);
            //     CallFuncBy(ItemCfg.DoFuc, Num);
            // }
            // else
                CallFuncBy(ItemCfg.DoFuncName, Str);
            
            // ViewUtil.PrintString(string.format("%s :%s", gmFuc,self.inputTxt:GetText()))
        }
    }
}