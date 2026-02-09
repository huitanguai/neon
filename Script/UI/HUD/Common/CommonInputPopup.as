event void FCommonInputPopupBtnClickedEvent(FText InInput);

struct FCommonInputPopupData
{
    // 监听对象：当配置了回调函数名时必填
    UPROPERTY()
    UObject ListenerObject;

    FText TitleText;
    FText BtnEnterText;
    // 确认回调（可选，签名：void Func(FText InInput)）
    UPROPERTY()
    FName BtnEnterFunc;

    FText BtnBackText;
    // 返回/取消回调（可选，签名：void Func(FText InInput)）
    UPROPERTY()
    FName BtnBackFunc;

    // 关闭回调（可选，签名：void Func()）
    UPROPERTY()
    FName OnCloseFunc;

    // 输入框默认文本（可选）
    UPROPERTY()
    FText DefaultInputText;

    // 输入框Hint（可选）
    UPROPERTY()
    FText HintText;

    // 是否裁剪首尾空白（默认true）
    UPROPERTY()
    bool bTrimWhitespace = true;

    // 是否允许空输入（默认false）
    UPROPERTY()
    bool bAllowEmpty = false;

    // 最小/最大字符数（UTF8字符长度，0表示不限制）
    UPROPERTY()
    int32 MinCharCount = 0;
    UPROPERTY()
    int32 MaxCharCount = 0;

    // 校验失败提示（可选，不填则使用Common_InputContentPrompt）
    UPROPERTY()
    FText EmptyTipText;
    UPROPERTY()
    FText TooShortTipText;
    UPROPERTY()
    FText TooLongTipText;

    // 点击后是否自动关闭（默认true；如果作为子控件手动SetActive控制，可设为false）
    UPROPERTY()
    bool bAutoHideOnEnter = true;
    UPROPERTY()
    bool bAutoHideOnBack = true;

    // 隐藏时是否清空输入框内容（默认true）
    UPROPERTY()
    bool bClearInputOnHide = true;
}

class UCommonInputPopup : UWndBase
{
    private UButton BtnEnter;
    private UButton BtnBack;
    private UEditableTextBox InputBox;
    private UCommonTextBlock TxtTitle;
    private UCommonTextBlock TxtConfirm;
    private UCommonTextBlock TxtBack;

    FCommonInputPopupBtnClickedEvent OnEnter;
    FCommonInputPopupBtnClickedEvent OnBack;
    FOnEditableTextBoxChangedEvent__EditableTextBox OnInputTextChanged;
    FOnButtonClickedEvent OnClose;

    private FCommonInputPopupData CurrentData;

    private UObject BoundEnterListener;
    private FName BoundEnterFunc;
    private UObject BoundBackListener;
    private FName BoundBackFunc;
    private UObject BoundCloseListener;
    private FName BoundCloseFunc;

    private bool bProgrammaticSetText = false;
    private FText PreInputText;

    UPROPERTY(EditAnywhere, Category="Config")
    FText TitleText = NeonL10N::GetCodeText("Common_InputContentPrompt");
    UPROPERTY(EditAnywhere, Category="Config")
    FText BtnEnterText = NeonL10N::GetCodeText("Common_Confirm");
    UPROPERTY(EditAnywhere, Category="Config")
    FText BtnBackText = NeonL10N::GetCodeText("Common_Back");

    UFUNCTION(BlueprintOverride)
    void OnCreated()
    {
        BtnEnter = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnEnter"));
        BtnBack = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnBack"));
        InputBox = Cast<UEditableTextBox>(UMGWidget.FindChildWidget(n"InputBox"));
        TxtTitle = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtTitle"));
        TxtConfirm = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtConfirm"));
        TxtBack = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtBack"));

        TxtTitle.SetText(TitleText);
        TxtConfirm.SetText(BtnEnterText);
        TxtBack.SetText(BtnBackText);
    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        BtnEnter.OnClicked.AddUFunction(this, n"OnBtnEnterClick");
        BtnBack.OnClicked.AddUFunction(this, n"OnBtnBackClick");
        InputBox.OnTextChanged.AddUFunction(this, n"OnTextChangeHandle");

        auto ThisWndData = Cast<UCommonInputPopupWndData>(WndData);
        if(ThisWndData != nullptr)
        {
            SetData(ThisWndData.InputPopupData);
        }
        else
        {
            Error(f"窗口对象:{WndLogTag}没有绑定数据对象");
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        BtnEnter.OnClicked.Unbind(this, n"OnBtnEnterClick");
        BtnBack.OnClicked.Unbind(this, n"OnBtnBackClick");
        InputBox.OnTextChanged.Unbind(this, n"OnTextChangeHandle");

        if(IsValid(BoundEnterListener) && !BoundEnterFunc.IsNone())
        {
            OnEnter.Unbind(BoundEnterListener, BoundEnterFunc);
        }
        BoundEnterListener = nullptr;
        BoundEnterFunc = FName();

        if(IsValid(BoundBackListener) && !BoundBackFunc.IsNone())
        {
            OnBack.Unbind(BoundBackListener, BoundBackFunc);
        }
        BoundBackListener = nullptr;
        BoundBackFunc = FName();

        OnClose.Broadcast();
        if(IsValid(BoundCloseListener) && !BoundCloseFunc.IsNone())
        {
            OnClose.Unbind(BoundCloseListener, BoundCloseFunc);
        }
        BoundCloseListener = nullptr;
        BoundCloseFunc = FName();

        if(CurrentData.bClearInputOnHide)
        {
            ClearInput();
        }

    }

    void SetData(const FCommonInputPopupData& InData)
    {
        CurrentData = InData;

        TxtTitle.SetText(InData.TitleText.IsEmptyOrWhitespace() ? TitleText : InData.TitleText);
        TxtConfirm.SetText(InData.BtnEnterText.IsEmptyOrWhitespace() ? BtnEnterText : InData.BtnEnterText);
        TxtBack.SetText(InData.BtnBackText.IsEmptyOrWhitespace() ? BtnBackText : InData.BtnBackText);

        if(!InData.HintText.IsEmptyOrWhitespace())
        {
            InputBox.SetHintText(InData.HintText);
        }

        if(!InData.DefaultInputText.IsEmptyOrWhitespace())
        {
            SetInputText(InData.DefaultInputText);
        }
        else
        {
            PreInputText = InputBox.GetText();
        }

        BindCallbacks(InData);
    }

    private void BindCallbacks(const FCommonInputPopupData& InData)
    {
        // 先解除上一次通过Data绑定的回调，避免重复叠加
        if(IsValid(BoundEnterListener) && !BoundEnterFunc.IsNone())
        {
            OnEnter.Unbind(BoundEnterListener, BoundEnterFunc);
        }
        BoundEnterListener = nullptr;
        BoundEnterFunc = FName();

        if(IsValid(BoundBackListener) && !BoundBackFunc.IsNone())
        {
            OnBack.Unbind(BoundBackListener, BoundBackFunc);
        }
        BoundBackListener = nullptr;
        BoundBackFunc = FName();

        if(IsValid(BoundCloseListener) && !BoundCloseFunc.IsNone())
        {
            OnClose.Unbind(BoundCloseListener, BoundCloseFunc);
        }
        BoundCloseListener = nullptr;
        BoundCloseFunc = FName();

        if(!IsValid(InData.ListenerObject))
        {
            return;
        }

        if(!InData.BtnEnterFunc.IsNone())
        {
            OnEnter.AddUFunction(InData.ListenerObject, InData.BtnEnterFunc);
            BoundEnterListener = InData.ListenerObject;
            BoundEnterFunc = InData.BtnEnterFunc;
        }

        if(!InData.BtnBackFunc.IsNone())
        {
            OnBack.AddUFunction(InData.ListenerObject, InData.BtnBackFunc);
            BoundBackListener = InData.ListenerObject;
            BoundBackFunc = InData.BtnBackFunc;
        }

        if(!InData.OnCloseFunc.IsNone())
        {
            OnClose.AddUFunction(InData.ListenerObject, InData.OnCloseFunc);
            BoundCloseListener = InData.ListenerObject;
            BoundCloseFunc = InData.OnCloseFunc;
        }
    }

    private FText GetDefaultTipText() const
    {
        return NeonL10N::GetCodeText("Common_InputContentPrompt");
    }

    private bool ValidateAndMakeFinalInput(FText& OutFinalInput)
    {
        FString FinalStr = InputBox.GetText().ToString();
        if(CurrentData.bTrimWhitespace)
        {
            FinalStr = FinalStr.TrimStartAndEnd();
        }

        OutFinalInput = Text::Conv_StringToText(FinalStr);

        if(!CurrentData.bAllowEmpty && FinalStr.Len() <= 0)
        {
            ClientGameUitls::ShowCommonTips(CurrentData.EmptyTipText.IsEmptyOrWhitespace() ? GetDefaultTipText() : CurrentData.EmptyTipText);
            return false;
        }

        const int32 CharNum = NeonMisc::GetStrUtf8CharLen(FinalStr);
        if(CurrentData.MinCharCount > 0 && CharNum < CurrentData.MinCharCount)
        {
            ClientGameUitls::ShowCommonTips(CurrentData.TooShortTipText.IsEmptyOrWhitespace() ? GetDefaultTipText() : CurrentData.TooShortTipText);
            return false;
        }

        if(CurrentData.MaxCharCount > 0 && CharNum > CurrentData.MaxCharCount)
        {
            ClientGameUitls::ShowCommonTips(CurrentData.TooLongTipText.IsEmptyOrWhitespace() ? GetDefaultTipText() : CurrentData.TooLongTipText);
            return false;
        }

        return true;
    }

    UFUNCTION()
    void OnBtnEnterClick()
    {
        FText FinalInput;
        if(!ValidateAndMakeFinalInput(FinalInput))
        {
            return;
        }

        OnEnter.Broadcast(FinalInput);

        if(CurrentData.bAutoHideOnEnter)
        {
            Hide();
        }
    }

    UFUNCTION()
    void OnBtnBackClick()
    {
        FText FinalInput;
        // Back默认不强制校验，只做一次裁剪
        FString FinalStr = InputBox.GetText().ToString();
        if(CurrentData.bTrimWhitespace)
        {
            FinalStr = FinalStr.TrimStartAndEnd();
        }
        FinalInput = Text::Conv_StringToText(FinalStr);

        OnBack.Broadcast(FinalInput);

        if(CurrentData.bAutoHideOnBack)
        {
            Hide();
        }
    }

    void ClearInput()
    {
        InputBox.SetText(FText());
    }

    void SetInputText(FText InText)
    {
        bProgrammaticSetText = true;
        InputBox.SetText(InText);
        PreInputText = InText;
        bProgrammaticSetText = false;
    }

    UFUNCTION()
    void OnTextChangeHandle(const FText&in NewText)
    {
        if(!bProgrammaticSetText && CurrentData.MaxCharCount > 0)
        {
            const FString NewStr = NewText.ToString();
            const int32 CharNum = NeonMisc::GetStrUtf8CharLen(NewStr);
            if(CharNum > CurrentData.MaxCharCount)
            {
                bProgrammaticSetText = true;
                InputBox.SetText(PreInputText);
                bProgrammaticSetText = false;

                ClientGameUitls::ShowCommonTips(CurrentData.TooLongTipText.IsEmptyOrWhitespace() ? GetDefaultTipText() : CurrentData.TooLongTipText);
                return;
            }
            PreInputText = NewText;
        }
        OnInputTextChanged.Broadcast(NewText);
    }
}