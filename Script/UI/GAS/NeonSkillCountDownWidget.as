UCLASS()
class UNeonSkillCountDownWidget : UUserWidget
{
    // 倒计时持续时间
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Config")
    float CountDownDuration = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Config")
    float UpdateFreq = 0.2f;

    UPROPERTY(BindWidget)
    UCommonTextBlock CoolDownText;

    FTimerHandle CountDownHandler;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        SetShowText(0);
    }

    void InitTimer(float InDuration)
    {
        CountDownDuration = InDuration;
        SetShowText(Math::RoundToInt(CountDownDuration));

        CountDownHandler = System::SetTimerByName(this, n"UpdateCountDown", UpdateFreq, true);
    }

    UFUNCTION()
    void UpdateCountDown()
    {
        CountDownDuration -= UpdateFreq;
        if (CountDownDuration >= 0.0f)
        {
            int iTime = Math::RoundToInt(CountDownDuration);
            SetShowText(iTime);
        }
        else
        {
            System::ClearAndInvalidateTimerHandle(CountDownHandler);
        }
    }

    void SetShowText(int InTime)
    {
        if (IsValid(CoolDownText))
        {
            CoolDownText.SetText(FText::FromString(f"{InTime}"));
        }
    }
}