class UNeonMapDeathContainerWidget : UUserWidget
{
    UPROPERTY(DisplayName = "小地图图标尺寸")
    float ScaleByMiniMap = 1.f;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimRadar;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimComplete;
    
    void SetGlobalScale(bool bUsedByMini)
    {
        if(bUsedByMini)
        {
            if(ScaleByMiniMap > 0.f)
            {
                this.SetRenderScale(FVector2D(ScaleByMiniMap,ScaleByMiniMap));
            }
        }
        else
        {
            this.SetRenderScale(FVector2D(1.f,1.f));
        }
        PlayAnimRadar();
    }


    void PlayAnimRadar()
    {
        PlayAnimation(AnimRadar);
    }

    void PlayAnimComplete()
    {
        PlayAnimation(AnimComplete);
    }

    UFUNCTION(BlueprintOverride)
    void OnAnimationFinished(const UWidgetAnimation Animation)
    {
        if (Animation == AnimComplete)
        {
            this.RemoveFromParent();
        }
    }
}