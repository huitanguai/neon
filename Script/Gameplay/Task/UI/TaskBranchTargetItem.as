UCLASS()
class UTaskBranchTargetItem:UUserWidget
{
    UPROPERTY(BindWidget)
    UCommonTextBlock Txt_TaskProgress;

    UPROPERTY(BindWidget)
    UProgressBar BarTaskProgress;

    UPROPERTY(BindWidget)
    USizeBox FrameProgressBar;

    void SetTargetStr(FText FTargetStr)
    {
        Txt_TaskProgress.SetText(FTargetStr);
    }

    void SetTaskProgress(float Rate)
    {
        BarTaskProgress.SetPercent(Rate);
    }

    void SetTaskProgressVisible(bool bVisible)
    {
        ViewUtil::SetActive(BarTaskProgress, bVisible);
        ViewUtil::SetActive(FrameProgressBar, bVisible);
    }

}