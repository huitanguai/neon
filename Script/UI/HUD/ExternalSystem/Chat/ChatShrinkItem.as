/** 收缩状态的聊天Item */
class UChatShrinkItem : UUserWidget
{
    // 聊天富文本
    UPROPERTY(BindWidget)
    URichTextBox RTetBoxContent;
    // 入场动画
    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimStart;
    // 出场动画
    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimOut;

    private FText CurText;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        RTetBoxContent.SetText(CurText);
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    { 
    }

    UFUNCTION()
    void SetData(FText InText)
    {
        CurText = InText;
        RTetBoxContent.SetText(CurText);
    }

    UFUNCTION()
    FText GetData()
    {
        return CurText;
    }

}