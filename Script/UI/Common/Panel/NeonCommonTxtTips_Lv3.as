class UNeonCommonTxtTips_Lv3 : UWndBase
{
    private URichTextBox TxtTips;

    UWidgetAnimation AnimFadeinout;

    UWidgetAnimation AnimMove01;
    
    UWidgetAnimation AnimMove02;

    UWidgetAnimation AnimMoveReset;
    // 记录上移次数（0/1/2）
    private int32 MoveCount = 0;

    UFUNCTION(BlueprintOverride)
    void OnCreated()
    {
        TxtTips = Cast<URichTextBox>(UMGWidget.FindChildWidget(n"TxtTips"));
        AnimFadeinout = UMGWidget.GetAnimationByName(n"AnimFadeinout");
        AnimMove01 = UMGWidget.GetAnimationByName(n"AnimMove01");
        AnimMove02 = UMGWidget.GetAnimationByName(n"AnimMove02");
        AnimMoveReset = UMGWidget.GetAnimationByName(n"AnimMoveReset");
    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        PlayUIAnimation(n"AnimFadeinout");
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        PlayUIAnimation(n"AnimMoveReset");

        MoveCount = 0; // 重置计数
    }

    UFUNCTION()
    void SetTipsText(FText InText)
    {
        if(IsValid(TxtTips))
        {
            TxtTips.SetText(InText);
        }
    }
    
    UFUNCTION()
    void PlayMoveUpAnimation()
    {
        if (MoveCount == 0)
        {
            PlayUIAnimation(n"AnimMove01");
            MoveCount = 1;
        }
        else if (MoveCount == 1)
        {
            PlayUIAnimation(n"AnimMove02");
            MoveCount = 2;
        }
        else
        {
            Hide(); // 第三次直接隐藏
        }
    }

    float GetMaxTipsMoveUpDuration()
    {
        float MoveUpDuration = AnimMove01.GetEndTime();
        float MoveUpDuration02 = AnimMove02.GetEndTime();
        return Math::Max(MoveUpDuration, MoveUpDuration02);
    }

    // 富文本好像没有直接设置颜色和透明度的方法，先注释掉
    // UFUNCTION()
    // void SetTipsTextColor(FLinearColor InColor)
    // {
    //     if(IsValid(TxtTips))
    //     {
    //         TxtTips.SetColorAndOpacity(InColor);
    //     }
    // }
}