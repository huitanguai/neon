UCLASS()
class UMiasmaTopBarHUD_as : UMiasmaTopBarHUD
{

    UPROPERTY(meta=(BindWidgetAnim),Transient)
    UWidgetAnimation ContentPanelIn;
    UPROPERTY(meta=(BindWidgetAnim),Transient)
    UWidgetAnimation AnimRed;
    UPROPERTY(meta=(BindWidgetAnim),Transient)
    UWidgetAnimation AnimRedStart;
    UPROPERTY(meta=(BindWidgetAnim),Transient)
    UWidgetAnimation AnimYellow;
    UPROPERTY(meta=(BindWidgetAnim),Transient)
    UWidgetAnimation AnimAlarm;
    UPROPERTY(meta=(BindWidgetAnim),Transient)
    UWidgetAnimation AnimNormal;
    UPROPERTY(meta=(BindWidgetAnim),Transient)
    UWidgetAnimation ContentPanelOut;
    UPROPERTY(BindWidget)
    UProgressBar ProgressBar01;
    UPROPERTY(BindWidget)
    UProgressBar ProgressBar02;
    UPROPERTY(BindWidget)
    UCanvasPanel ContentPanel;

    UPROPERTY(Category = "ProgressBarColor", Meta=(UIMin = "0.0", UIMax = "1.0", ClampMin = "0.0", ClampMax = "1.0"))
    float TestProgressBarPercent = 1.0f;
    UPROPERTY(Category = "ProgressBarColor")
    FLinearColor NormalColor;
    UPROPERTY(Category = "ProgressBarColor")
    float NormalPercent = 0.8f;
    UPROPERTY(Category = "ProgressBarColor")
    FLinearColor MidColor;
    UPROPERTY(Category = "ProgressBarColor")
    float MidPercent = 0.55f;
    UPROPERTY(Category = "ProgressBarColor")
    FLinearColor LowColor;
    UPROPERTY(Category = "ProgressBarColor")
    float LowPercent = 0.3f;
    //变化颜色所占的百分比(在临近进行切换百分比时，越小变化越快)
    UPROPERTY(Category = "ProgressBarColor")
    float ChangePercent = 0.05f;

    EMiasmaDefenceLevel MiasmaDState;


    void ChangeMiasmaDBarColor(float Percent)
    {
        if(Percent >= NormalPercent)
        {
            ProgressBar01.SetFillColorAndOpacity(NormalColor);
            ProgressBar02.SetFillColorAndOpacity(NormalColor);
        }
        else if(Percent >= MidPercent)
        {
            float Alpha = (Percent - MidPercent) / ChangePercent;
            Alpha = Alpha > 1 ? 1: Alpha;

            float Alpha1 = (Percent - MidPercent) / (NormalPercent - MidPercent);
            FLinearColor CurrentColor1 = Math::Lerp(MidColor, NormalColor, Alpha1);

            FLinearColor CurrentColor = Math::Lerp(MidColor, NormalColor, Alpha);
            ProgressBar01.SetFillColorAndOpacity(CurrentColor1);
            ProgressBar02.SetFillColorAndOpacity(CurrentColor1);
        }
        else if(Percent >= LowPercent)
        {
            float Alpha = (Percent - LowPercent) / ChangePercent;
            Alpha = Alpha > 1 ? 1: Alpha;

            float Alpha1 = (Percent - LowPercent) / (MidPercent - LowPercent);
            FLinearColor CurrentColor1 = Math::Lerp(LowColor, MidColor, Alpha1);

            FLinearColor CurrentColor = Math::Lerp(LowColor, MidColor, Alpha);
            ProgressBar01.SetFillColorAndOpacity(CurrentColor1);
            ProgressBar02.SetFillColorAndOpacity(CurrentColor1);
        }
        else 
        {
            ProgressBar01.SetFillColorAndOpacity(LowColor);
            ProgressBar02.SetFillColorAndOpacity(LowColor);
        }
    }

    void SetMiasmaDState(EMiasmaDefenceLevel State)
    {
        if(State == MiasmaDState) return;
        MiasmaDState = State;
        if(State == EMiasmaDefenceLevel::Normal)
        {
            StopAnimation(AnimYellow);
            StopAnimation(AnimAlarm);
        }
        else if(State == EMiasmaDefenceLevel::Mid)
        {
            StopAnimation(AnimAlarm);
            PlayAnimation(AnimYellow,0.0f,0);
        }
        else if(State == EMiasmaDefenceLevel::Low)
        {
            StopAnimation(AnimYellow);
            PlayAnimation(AnimAlarm,0.0f,0);
        }
        else if(State == EMiasmaDefenceLevel::Empty)
        {
            StopAnimation(AnimAlarm);
            PlayAnimation(AnimRedStart, 0.0f,1);
            PlayAnimation(AnimRed, 0.0f,0);
        }
    }

    
    UFUNCTION()
    void CloseUI()
    {
        //ViewUtil::Hide("WBP_Status_Miasama");
        //Hide();
    }

}

enum EMiasmaDefenceLevel
{
    None,
    Normal,
    Mid,
    Low,
    Empty,
}