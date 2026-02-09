class UEntry_Scalar : UEntry_Base
{
    UPROPERTY(BindWidget)
    private USettingSlider WBP_Set_Volume_Item; // 通用滑条组件

    UPROPERTY(BindWidget)
    private UCommonBorder ColorIllustrate;  // 队友语音通道颜色

    UPROPERTY(BindWidget)
    private UImage ImgIcon; // 语音通道图标

    UPROPERTY(Transient)
    private UDataObject_Scalar CachedOwningScalarDataObject;

    private float CachedUnmutedValue = -1.0f;

    UFUNCTION(BlueprintOverride)
    void OnInitialized()
    {
        WBP_Set_Volume_Item.OnSettingSliderValueChanged.AddUFunction(this, n"OnSliderValueChanged");
        WBP_Set_Volume_Item.OnSettingSliderMuteToggled.AddUFunction(this, n"OnSliderMuteToggled");
    }

    UFUNCTION(BlueprintOverride)
    void OnOwningListDataObjectSet(UDataObject_Base InOwningListDataObject)
    {
        Super::OnOwningListDataObjectSet(InOwningListDataObject);

        CachedOwningScalarDataObject = Cast<UDataObject_Scalar>(InOwningListDataObject);
        if (CachedOwningScalarDataObject == nullptr)
        {
            return;
        }

        // TetContent.SetNumericType(CachedOwningScalarDataObject.GetDisplayNumericType());
        // CommonNumeric_SettingValue.FormattingSpecification = CachedOwningScalarDataObject.GetNumberFormattingOptions();
        // TetContent.SetCurrentValue(CachedOwningScalarDataObject.GetCurrentValue());

        WBP_Set_Volume_Item.SetSliderMinValue(CachedOwningScalarDataObject.GetDisplayValueRange().X);
        WBP_Set_Volume_Item.SetSliderMaxValue(CachedOwningScalarDataObject.GetDisplayValueRange().Y);
        WBP_Set_Volume_Item.SetSliderStepSize(CachedOwningScalarDataObject.GetSliderStepSize());
        WBP_Set_Volume_Item.SetValue(CachedOwningScalarDataObject.GetCurrentValue());

        RefreshVoiceChannelVisuals();
        
    }

    UFUNCTION(BlueprintOverride)
    void OnOwningListDataObjectModified(UDataObject_Base OwningModifiedData,
                                        EMyOptionsListDataModifyReason ModifyReason)
    {
        if (CachedOwningScalarDataObject != nullptr)
        {
            WBP_Set_Volume_Item.SetValue(CachedOwningScalarDataObject.GetCurrentValue());
            RefreshVoiceChannelVisuals();
        }
    }

    UFUNCTION()
    void OnSliderValueChanged(float32 Value)
    {
        if (CachedOwningScalarDataObject != nullptr)
        {
            CachedOwningScalarDataObject.SetCurrentValueFromSlider(Value);
        }
    }

    UFUNCTION()
    void OnSliderMuteToggled(bool bIsMuted)
    {
        if (CachedOwningScalarDataObject == nullptr || !CachedOwningScalarDataObject.IsChannelVoice())
        {
            return;
        }

        const FVector2D ValueRange = CachedOwningScalarDataObject.GetDisplayValueRange();

        if (bIsMuted)
        {
            CachedUnmutedValue = CachedOwningScalarDataObject.GetCurrentValue();
            const float MutedValue = ValueRange.X;
            WBP_Set_Volume_Item.SetValue(MutedValue);
            CachedOwningScalarDataObject.SetCurrentValueFromSlider(MutedValue);
        }
        else
        {
            float RestoreValue = CachedUnmutedValue;
            if (RestoreValue < ValueRange.X || RestoreValue > ValueRange.Y)
            {
                RestoreValue = CachedOwningScalarDataObject.GetCurrentValue();
            }

            WBP_Set_Volume_Item.SetValue(RestoreValue);
            CachedOwningScalarDataObject.SetCurrentValueFromSlider(RestoreValue);
        }
    }

    private void RefreshVoiceChannelVisuals()
    {
        if (CachedOwningScalarDataObject == nullptr)
        {
            return;
        }

        if (ColorIllustrate != nullptr)
        {
            const bool bShowChannel = CachedOwningScalarDataObject.IsChannelVoice();
            ViewUtil::SetActive(ImgIcon, bShowChannel);
            WBP_Set_Volume_Item.SetEnableIcon(bShowChannel);
            if (bShowChannel)
            {
                ColorIllustrate.SetContentColorAndOpacity(CachedOwningScalarDataObject.GetChannelColor());
            }
            else
            {
                ColorIllustrate.SetContentColorAndOpacity(FLinearColor::White);
            }
        }
    }
}