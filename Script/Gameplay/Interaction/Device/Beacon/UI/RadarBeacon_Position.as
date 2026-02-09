class URadarBeacon_Position : UUserWidget
{
    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimStart;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimOut;

    void PlayStartAnim()
    {
        PlayAnimation(AnimStart);
    }

    void PlayOutAnim()
    {
        PlayAnimation(AnimOut);
    }
}