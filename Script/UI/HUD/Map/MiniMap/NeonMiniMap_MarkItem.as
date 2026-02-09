class UNeonMiniMap_MarkItem : UUserWidget
{
    UPROPERTY(Category="Config",Meta=(ToolTip="图标缩放"))
    double IconScale = 0.6f;

    //设置任务图标颜色
    UFUNCTION(BlueprintEvent)
    void SetTaskIconColor(FLinearColor inColor)
    {
    }

    UFUNCTION(BlueprintEvent)
    void RetrySetTaskIconColor()
    {
    }

    UFUNCTION(BlueprintEvent)
    void SetTaskCornerColor(FLinearColor inColor)
    {
    }

    UFUNCTION(BlueprintEvent)
    void RetrySetTaskCornerColor()
    {
    }

    //设置任务图标材质
    UFUNCTION(BlueprintEvent)
    void SetTaskIconBrush(UTexture2D InTexture)
    {
    }

    UFUNCTION(BlueprintEvent)
    void RetrySetTaskIconBrush()
    {
    }

    UFUNCTION(BlueprintEvent)
    void PlayCompleteAnim()
    {
    }

    UFUNCTION(BlueprintEvent)
    void PlayAnimOn()
    {
    }

    UFUNCTION(BlueprintEvent)
    void PlayAnimActive()
    {
    }

    UFUNCTION(BlueprintEvent)
    void PlayAnimLock()
    {
    }

    UFUNCTION(BlueprintEvent)
    void GetIconColorAndOpacity(FLinearColor& OutColor)
    {
    }
}