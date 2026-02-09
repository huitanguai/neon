// 通用数量设置组件，对应 UMG 中的数量输入和加减按钮
// 提供数量的本地控制和数量变更事件

event void FQuantityChangedEvent(int32 NewCount, int32 OldCount);

class UComSetQuantity : UUserWidget
{
    UPROPERTY(BindWidget)
    private UEditableTextBox InputNum;

    UPROPERTY(BindWidget)
    private UButton BtnAdd;

    UPROPERTY(BindWidget)
    private UButton BtnMinus;

    // 当前数量
    private int32 CurQuantity = 1;

    // 最小/最大数量，后续有需要可以在外部配置
    private int32 MinQuantity = 1;
    private int32 MaxQuantity = 9999;

    // 是否允许手动输入
    private bool bAllowInput = true;

    FQuantityChangedEvent QuantityChangedEvent;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        // 绑定按钮点击
        if(BtnAdd.IsValid_())
        {
            BtnAdd.OnClicked.AddUFunction(this, n"_OnClickAddBtn");
        }
        if(BtnMinus.IsValid_())
        {
            BtnMinus.OnClicked.AddUFunction(this, n"_OnClickMinusBtn");
        }

        // 绑定输入框事件
        if(InputNum.IsValid_())
        {
            InputNum.OnTextCommitted.AddUFunction(this, n"_OnQuantityTextCommit");
            InputNum.OnTextChanged.AddUFunction(this, n"_OnQuantityTextChanged");
        }

        _RefreshInputState();
        _UpdateQuantityText(false);
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        if(BtnAdd.IsValid_())
        {
            BtnAdd.OnClicked.Unbind(this, n"_OnClickAddBtn");
        }
        if(BtnMinus.IsValid_())
        {
            BtnMinus.OnClicked.Unbind(this, n"_OnClickMinusBtn");
        }

        if(InputNum.IsValid_())
        {
            InputNum.OnTextCommitted.Unbind(this, n"_OnQuantityTextCommit");
            InputNum.OnTextChanged.Unbind(this, n"_OnQuantityTextChanged");
        }
    }

    // 对外接口：获取当前数量
    int32 GetQuantity() const
    {
        return CurQuantity;
    }

    // 对外接口：设置当前数量（不会触发文本输入事件，但会触发数量变更事件）
    void SetQuantity(int32 InQuantity)
    {
        _SetQuantityInternal(InQuantity, true);
    }

    // 对外接口：设置最小/最大值
    void SetQuantityRange(int32 InMinQuantity, int32 InMaxQuantity)
    {
        MinQuantity = Math::Max(1, InMinQuantity);
        MaxQuantity = Math::Max(MinQuantity, InMaxQuantity);
        _SetQuantityInternal(CurQuantity, true);
    }

    // 对外接口：设置是否允许手动输入
    void SetAllowInput(bool bInAllowInput)
    {
        bAllowInput = bInAllowInput;
        _RefreshInputState();
    }

    // 内部：统一设置数量，处理边界和事件广播
    void _SetQuantityInternal(int32 InQuantity, bool bBroadcastEvent)
    {
        int32 NewQuantity = InQuantity;
        NewQuantity = Math::Clamp(NewQuantity, MinQuantity, MaxQuantity);

        if(NewQuantity == CurQuantity)
        {
            _UpdateQuantityText(false);
            _RefreshButtonsState();
            return;
        }

        int32 OldQuantity = CurQuantity;
        CurQuantity = NewQuantity;

        _UpdateQuantityText(false);
        _RefreshButtonsState();

        if(bBroadcastEvent)
        {
            QuantityChangedEvent.Broadcast(CurQuantity, OldQuantity);
        }
    }

    void _RefreshInputState()
    {
        if(InputNum.IsValid_())
        {
            InputNum.SetIsReadOnly(!bAllowInput);
        }
    }

    void _RefreshButtonsState()
    {
        if(BtnMinus.IsValid_())
        {
            BtnMinus.SetIsEnabled(CurQuantity > MinQuantity);
        }
        if(BtnAdd.IsValid_())
        {
            BtnAdd.SetIsEnabled(CurQuantity < MaxQuantity);
        }
    }

    void _UpdateQuantityText(bool bFromInput)
    {
        if(!InputNum.IsValid_())
        {
            return;
        }
        // 直接显示当前数量
        InputNum.SetText(FText::FromString(String::Conv_IntToString(CurQuantity)));
    }

    UFUNCTION()
    void _OnClickAddBtn()
    {
        _SetQuantityInternal(CurQuantity + 1, true);
    }

    UFUNCTION()
    void _OnClickMinusBtn()
    {
        _SetQuantityInternal(CurQuantity - 1, true);
    }

    UFUNCTION()
    void _OnQuantityTextCommit(const FText&in NewText, ETextCommit eCommitType)
    {
        if(!InputNum.IsValid_())
        {
            return;
        }

        auto InputStr = InputNum.GetText().ToString().TrimStartAndEnd();
        if(!InputStr.IsEmpty() && InputStr.IsNumeric())
        {
            int32 InputValue = String::Conv_StringToInt(InputStr);
            _SetQuantityInternal(InputValue, true);
        }
        else
        {
            // 非法输入还原回当前数量
            _UpdateQuantityText(false);
            _RefreshButtonsState();
        }
    }

    UFUNCTION()
    void _OnQuantityTextChanged(const FText&in NewText)
    {
        if(!InputNum.IsValid_())
        {
            return;
        }

        auto InputStr = InputNum.GetText().ToString().TrimStartAndEnd();
        if(!InputStr.IsEmpty() && InputStr.IsNumeric())
        {
            int32 InputValue = String::Conv_StringToInt(InputStr);
            // 输入过程中可以实时更新数量和按钮状态
            _SetQuantityInternal(InputValue, true);
        }
    }
}

