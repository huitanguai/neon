event void FOnSettingSliderValueChanged(float32 InValue);
event void FOnSettingSliderMuteToggled(bool bIsMuted);

class USettingSlider : UUserWidget
{
    UPROPERTY(BindWidget)
    private USizeBox SboxIcon; // 音量Icon显隐控制容器，默认折叠

    UPROPERTY(BindWidget)
    private UNImage NImageIcon; // 音量Icon,Brushes设置中0代表非静音，1代表静音

    UPROPERTY(BindWidget)
    private UButton Btn_Click; // 点击按钮，用于静音切换

    UPROPERTY(BindWidget)
    private UProgressBar BarVolume; // 进度条

    UPROPERTY(BindWidget)
    private UAnalogSlider SliderVolume; // 滑动条

    UPROPERTY(BindWidget)
    private UEditableTextBox InputNumber; // 数值输入框

    FOnSettingSliderValueChanged OnSettingSliderValueChanged;
    FOnSettingSliderMuteToggled OnSettingSliderMuteToggled;

    private bool bIsMuted = false;

    UFUNCTION(BlueprintOverride)
    void OnInitialized()
    {
        Btn_Click.OnClicked.AddUFunction(this, n"OnClickMuteToggle");
        SliderVolume.OnValueChanged.AddUFunction(this, n"OnSliderValueChanged");
        InputNumber.OnTextCommitted.AddUFunction(this, n"OnTextCommitted");

        SetMuteState(false);
    }

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        
    }

    void SetEnableIcon(bool bEnable)
    {
        ViewUtil::SetActive(SboxIcon, bEnable);
    }

    void SetSliderMinValue(float InMinValue)
    {
        SliderVolume.SetMinValue(InMinValue);
    }

    void SetSliderMaxValue(float InMaxValue)
    {
        SliderVolume.SetMaxValue(InMaxValue);
    }

    void SetSliderStepSize(float InStepSize)
    {
        SliderVolume.SetStepSize(InStepSize);
    }

    void SetValue(float InValue)
    {
        float Value = Math::Clamp(InValue, SliderVolume.MinValue, SliderVolume.MaxValue);
        float Percentage = Value / SliderVolume.MaxValue;
        SliderVolume.SetValue(Value);
        BarVolume.SetPercent(Percentage);
        InputNumber.SetText(FText::AsNumber(Percentage * 100,FNumberFormattingOptions()));
    }

    UFUNCTION()
    void OnSliderValueChanged(float32 Value)
    {
        OnSettingSliderValueChanged.Broadcast(Value);
    }

    UFUNCTION()
    void OnClickMuteToggle()
    {
        SetMuteState(!bIsMuted);
    }

    bool IsMuted() const
    {
        return bIsMuted;
    }

    void SetMuteStateExternal(bool bMuted)
    {
        SetMuteState(bMuted);
    }

    private void SetMuteState(bool bMuted)
    {
        bIsMuted = bMuted;

        if (NImageIcon == nullptr)
        {
            return;
        }

        NImageIcon.SetCurrentIndex(bIsMuted ? 1 : 0);

        OnSettingSliderMuteToggled.Broadcast(bIsMuted);
    }

    UFUNCTION()
    void OnTextCommitted(const FText&in Text, ETextCommit CommitMethod)
    {
        auto InputStr = InputNumber.GetText().ToString().TrimStartAndEnd();
        if(!InputStr.IsEmpty() && InputStr.IsNumeric())
        {
            // 这里传入的是百分比
            float InputPercent = String::Conv_StringToDouble(InputStr);
            float NewValue = (InputPercent / 100.0) * SliderVolume.MaxValue;
            SetValue(NewValue);
        }
        else
        {
            // 恢复当前值显示
            float CurrentValue = SliderVolume.GetValue();
            float Percentage = CurrentValue / SliderVolume.MaxValue;
            InputNumber.SetText(FText::AsNumber(Percentage * 100,FNumberFormattingOptions()));
        }
        
    }
}