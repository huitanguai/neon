
class UNeonCommontCountdownTipsWidget : UWndBase
{
    private URichTextBox TxtTips;

    private FTimerHandle CountdownHandle;

    float RemainingSeconds = 0;

    float TickInterval = 1.0f;

    FText ReconnectCountDownText;
    
    private bool bFirstShow = false;

    UFUNCTION(BlueprintOverride)
    private void OnCreated()
    {
        TxtTips = Cast<URichTextBox>(UMGWidget.FindChildWidget(n"TxtTips"));
    }

    UFUNCTION(BlueprintOverride)
    private void OnShow()
    {
        if(!bFirstShow){

            bFirstShow = true;
            auto ThisWndData = Cast<UCommonCountdownTipsWndData>(WndData);
            if(ThisWndData != nullptr)
            {
                StartCountdown(ThisWndData.TipsText,ThisWndData.DuringTimeSec);
            }
            else
            {
                Error(f"窗口对象:{WndLogTag}没有绑定数据对象");
            }
        }    
    }

    UFUNCTION(BlueprintOverride)
    private void OnHide()
    {
        System::ClearAndInvalidateTimerHandle(CountdownHandle);
    }

    UFUNCTION(BlueprintOverride)
    private void OnPreDestroy()
    {

    }

    UFUNCTION(BlueprintCallable)
    void StartCountdown(const FText& TipsText, float InRemainingSeconds)
    {
        System::ClearAndInvalidateTimerHandle(CountdownHandle);
        
        ReconnectCountDownText = TipsText;
        RemainingSeconds = Math::Max(InRemainingSeconds, 0);
        UpdateDisplay();
        if (RemainingSeconds <= 0)
        {
            return;
        }

        // // Looping timer so we can pause/unpause via handle.
        CountdownHandle = System::SetTimerByName(this, n"HandleCountdownTick", TickInterval, true);
    }

    UFUNCTION()
    private void HandleCountdownTick()
    {
        if (!System::IsTimerActiveHandle(CountdownHandle))
        {
            return;
        }

        RemainingSeconds = Math::Max(RemainingSeconds - 1, 0);
        if (RemainingSeconds <= 0)
        {
            if(ViewUtil::IsShowWnd(GameMainWndName::CommontCountdownTips))
            {
                Hide();
                return;
            }
        }

        UpdateDisplay();
    }
    
    UFUNCTION()
    private void UpdateDisplay()
    {
        FText CountdownText = FText::Format(ReconnectCountDownText, RemainingSeconds);
        TxtTips.SetText(CountdownText);
    }
    
}
