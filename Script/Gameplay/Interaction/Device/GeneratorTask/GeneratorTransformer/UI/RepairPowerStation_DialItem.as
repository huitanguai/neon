class URepairPowerStation_DialItem : UUserWidget
{
    UPROPERTY(BindWidget)
	private UCanvasPanel FrameSeleccted;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimRight;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimError;

    bool bIsStart = false;
    bool bIsRight;
    bool bIsError;

    UFUNCTION(BlueprintOverride)
    void OnInitialized()
    {
        FrameSeleccted.SetVisibility(ESlateVisibility::Hidden);
    }

    void ResetIcon()
    {
        FrameSeleccted.SetVisibility(ESlateVisibility::Hidden);
    }

    void SelectIcon()
    {
        FrameSeleccted.SetVisibility(ESlateVisibility::Visible);
    }

    void PlayAnimRight()
    {
        if(bIsStart) return;
        if(!bIsRight && !bIsError) return;
        PlayAnimation(AnimRight);
        bIsStart = true;
        bIsRight = true;
    }

    void PlayAnimError()
    {
        if(bIsStart) return;
        if(!bIsRight && !bIsError) return;
        PlayAnimation(AnimError);
        bIsStart = true;
        bIsError = true;
    }

    void ResetAnim()
    {
        if(!bIsStart) return;
        if(bIsStart)
        {
            PlayAnimationReverse(AnimRight);
        }
        else if(bIsError)
        {
            PlayAnimationReverse(AnimError);
        }
        bIsStart = false;
        bIsRight = false;
        bIsError = false;
    }
};