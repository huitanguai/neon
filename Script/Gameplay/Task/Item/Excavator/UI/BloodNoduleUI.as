class UBloodNoduleUI : UWndBase
{
    UCommonTextBlock TxtTitle;

    UProgressBar ProgressBar1;
    UProgressBar ProgressBar2;
    UProgressBar ProgressBar3;

    UFUNCTION(BlueprintOverride)
    void OnCreated()
    {
        TxtTitle = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtTitle"));
        ProgressBar1 = Cast<UProgressBar>(UMGWidget.FindChildWidget(n"ProgressBar1"));
        ProgressBar2 = Cast<UProgressBar>(UMGWidget.FindChildWidget(n"ProgressBar2"));
        ProgressBar3 = Cast<UProgressBar>(UMGWidget.FindChildWidget(n"ProgressBar3"));

    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        
    }

    void UpdateHealth(int32 CurStage,float32 CurHealth ,float32 TatolHealth)
    {
        float32 Rate = CurHealth/TatolHealth;
        if(CurStage == 0)
        {
            ProgressBar1.SetPercent(Rate);
            ProgressBar2.SetPercent(1);
            ProgressBar3.SetPercent(1);
        }else if(CurStage == 1)
        {
            ProgressBar1.SetPercent(0);
            ProgressBar2.SetPercent(Rate);
            ProgressBar3.SetPercent(1);
        }else
        {
            ProgressBar1.SetPercent(0);
            ProgressBar2.SetPercent(0);
            ProgressBar3.SetPercent(Rate);
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {

    }
    
}