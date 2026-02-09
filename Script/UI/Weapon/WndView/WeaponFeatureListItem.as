// 武器属性列表项
class UWeaponFeatureListItem : UUserWidget
{
    UPROPERTY(BindWidget)
    private UCommonTextBlock TxtTitle; // 属性名称

    UPROPERTY(BindWidget)
    private URichTextBox TxtNumber; // 属性数值

    UPROPERTY(BindWidget)
    private UCanvasPanel FrameBar; // 进度条容器（默认折叠，只有在有进度条的属性才显示）

    UPROPERTY(BindWidget)
    private UProgressBar BarValues; // 进度条

    UFUNCTION(BlueprintOverride)
    private void Construct()
    {
        // 默认隐藏进度条容器
        if(FrameBar.IsValid_())
        {
            FrameBar.SetVisibility(ESlateVisibility::Collapsed);
        }
    }

    UFUNCTION(BlueprintOverride)
    private void Destruct()
    {
    }

    // 设置属性数据
    // @param Title 属性名称
    // @param Value 属性数值（字符串）
    // @param bShowProgressBar 是否显示进度条
    // @param ProgressPercent 进度条百分比（0.0-1.0），仅在 bShowProgressBar 为 true 时有效
    void SetData(FString Title, FString Value, bool bShowProgressBar = false, float32 ProgressPercent = 0.0f)
    {
        // 设置属性名称
        if(TxtTitle.IsValid_())
        {
            TxtTitle.SetText(FText::FromString(Title));
        }

        // 设置属性数值
        if(TxtNumber.IsValid_())
        {
            TxtNumber.SetText(FText::FromString(Value));
        }

        // 设置进度条显示状态
        if(FrameBar.IsValid_())
        {
            if(bShowProgressBar)
            {
                FrameBar.SetVisibility(ESlateVisibility::Visible);
                
                // 设置进度条数值
                if(BarValues.IsValid_())
                {
                    // 确保进度值在 0.0-1.0 范围内
                    float32 ClampedPercent = Math::Clamp(ProgressPercent, 0.0f, 1.0f);
                    BarValues.SetPercent(ClampedPercent);
                }
            }
            else
            {
                FrameBar.SetVisibility(ESlateVisibility::Collapsed);
            }
        }
    }
}
