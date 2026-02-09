event void FMinimapPointMarkAnimationFinish(UNeonMiniMap_PointMark MarkItem, const UWidgetAnimation Animation);

class UNeonMiniMap_PointMark : UUserWidget
{
    UPROPERTY(BindWidget)
    UImage IconMapPoinMark;

    UPROPERTY(BindWidgetAnim)
	UWidgetAnimation AnimStart;
    
	UPROPERTY(BindWidgetAnim)
	UWidgetAnimation AnimOut;

    FGuid MarkerGuid;
    FMinimapPointMarkAnimationFinish OnAnimationFinishDelegate;

    UFUNCTION()
    void PlayAnimationStart()
    {
        // StopAllAnimations();
        PlayAnimation(AnimStart, 0.f, 1, EUMGSequencePlayMode::Forward, 1.0f, false);
    }

    UFUNCTION()
    void PlayAnimationOut()
    {
        PlayAnimation(AnimOut, 0.f, 1, EUMGSequencePlayMode::Forward, 1.0f, false);
    }

    UFUNCTION(BlueprintOverride)
    void OnAnimationFinished(const UWidgetAnimation Animation)
    {
        if (OnAnimationFinishDelegate.IsBound())
        {
            OnAnimationFinishDelegate.Broadcast(this, Animation);
        }
    }
}