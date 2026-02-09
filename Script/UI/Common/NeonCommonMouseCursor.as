class UNeonCommonMouseCursor : UUserWidget
{
    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimSelected;

    UFUNCTION()
    void PlaySelectedAnim()
    {
        PlayAnimation(AnimSelected, 0.f, 1, EUMGSequencePlayMode::Forward, 1.f, false);
    }

    UFUNCTION()
    void PlayUnselectedAnim()
    {
        PlayAnimation(AnimSelected, 0.f, 1, EUMGSequencePlayMode::Reverse, 1.f, false);
    }

}