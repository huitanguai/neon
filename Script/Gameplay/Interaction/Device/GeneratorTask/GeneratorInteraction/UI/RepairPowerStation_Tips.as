class URepairPowerStation_Tips : UUserWidget
{
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimStart;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimActive;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimLoop;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimOut;

    //0-error 1-active
    bool bIsActive = false;

    UFUNCTION(BlueprintOverride)
    void OnInitialized()
    {
        FWidgetAnimationDynamicEvent DevicePanelStartAnim;
        DevicePanelStartAnim.BindUFunction(this, n"OnDevicePanelStartAnimFinish");

        BindToAnimationFinished(AnimStart, DevicePanelStartAnim);
    }

    UFUNCTION()
    void OnDevicePanelStartAnimFinish()
    {
        PlayAnimation(AnimLoop,0,0);
    }

    //0-error 1-active
    void SetTipsState(bool IsActive)
    {
        if(bIsActive == IsActive) return;
        bIsActive = IsActive;
        if(bIsActive)
        {
            PlayAnimation(AnimActive);
            //PlayAnimation(AnimLoop,0,0);
        }
        else
        {
            //StopAllAnimations();
            PlayAnimationReverse(AnimActive);
        }
    }

    //AnimActive-->EMO_ProgressAnimType::Press
    void PlayAnimBy(const EMO_ProgressAnimType& InType)
    {
        if(InType == EMO_ProgressAnimType::Start)
            PlayAnimation(AnimStart); 
        else if(InType == EMO_ProgressAnimType::Press)
            PlayAnimation(AnimActive);
        else if(InType == EMO_ProgressAnimType::Out)
            PlayAnimation(AnimOut);
    }
};

