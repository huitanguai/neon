class URepairPowerStation_Worning : UUserWidget
{
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimStart;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimLoop;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimOut;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        UnbindAllFromAnimationFinished(AnimOut);
        FWidgetAnimationDynamicEvent InDelegate;
        InDelegate.BindUFunction(this, n"OnAnimStartFinish");
        BindToAnimationFinished(AnimStart, InDelegate);
    }

    UFUNCTION()
    void OnAnimStartFinish()
    {
        PlayAnimation(AnimLoop);
    }

    //AnimLoop-->EMO_ProgressAnimType::Press
    void PlayAnimBy(const EMO_ProgressAnimType& InType)
    {
        if(InType == EMO_ProgressAnimType::Start)
            PlayAnimation(AnimStart); 
        else if(InType == EMO_ProgressAnimType::Press)
            PlayAnimation(AnimLoop);
        else if(InType == EMO_ProgressAnimType::Out)
            PlayAnimation(AnimOut);
    }

};