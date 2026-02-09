class UTroubleGridCell : UUserWidget
{
    UPROPERTY(BindWidget)
    UCommonVisibilitySwitcher SwitcherStage;

    UPROPERTY(BindWidgetAnim, Transient)
	UWidgetAnimation AnimStart;
    UPROPERTY(BindWidgetAnim, Transient)
	UWidgetAnimation AnimLink;
    UPROPERTY(BindWidgetAnim, Transient)
	UWidgetAnimation AnimComplete;
    UPROPERTY(BindWidgetAnim, Transient)
	UWidgetAnimation AnimError;

    void UpdateCell(EGridCellType InType)
    {
        if(InType == EGridCellType::Block)
            SwitcherStage.SetActiveWidgetIndex(2);
        else if(InType == EGridCellType::Path || InType == EGridCellType::Player)
            SwitcherStage.SetActiveWidgetIndex(1);
        else if(InType == EGridCellType::Empty || InType == EGridCellType::Start || InType == EGridCellType::End)
            SwitcherStage.SetActiveWidgetIndex(0);
    }

    void PlayAnimStart()
    {
        PlayAnimation(AnimStart);
        Log(f"{GetName()} Play AnimStart");
    }

    void PlayAnimLink()
    {
        PlayAnimation(AnimLink);
        Log(f"{GetName()} Play AnimLink");
    }

    void PlayAnimComplete()
    {
        PlayAnimation(AnimComplete);
        Log(f"{GetName()} Play AnimComplete");
    }

    void PlayAnimError()
    {
        PlayAnimation(AnimError);
        Log(f"{GetName()} Play AnimError");
    }
}