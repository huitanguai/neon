class UNeonMapPointMarkerTips : UIndicatorUserWidget
{

    UPROPERTY(BindWidget)
    UImage ImgIcon;//标记Icon

    UPROPERTY(BindWidget)
    UCommonTextBlock TxtDistance;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimStart;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimOut;

    TSoftObjectPtr<UNeonMapMarkerManager> MarkMgr = nullptr;


    UFUNCTION(BlueprintOverride)
    void BindIndicator(UIndicatorDescriptor Indicator)
    {
        ResetAnims();
        AGameStateBase GameState = Gameplay::GetGameState();
        if(IsValid(GameState))
        {
           TArray<UScriptNeonMapComponent> MapComponents = LyraSystem::FindComponentsByClass(GameState,UScriptNeonMapComponent,true);
            if(MapComponents.Num() > 0)
            {
                MarkMgr = MapComponents[0].MapMarkerMgr;
            }
        }

        if(MarkMgr.Get().IsValid_())
        {
            MarkMgr.Get().OnCreateIndicatorWidget(Indicator,this);
        }
    }

    UFUNCTION(BlueprintOverride)
    void UnbindIndicator(const UIndicatorDescriptor Indicator)
    {

        PlayOutAnim();

        if(MarkMgr.Get().IsValid_())
        {
            MarkMgr.Get().OnRemoveIndicatorWidget(Indicator,this);
        }

        MarkMgr = nullptr;

        ResetAnims();
    }

    void PlayStartAnim()
    {
        PlayAnimation(AnimStart);
    }

    void PlayOutAnim()
    {
        PlayAnimation(AnimOut);
    }

    void SetWidgetColor(FLinearColor InColor)
    {
        ImgIcon.SetColorAndOpacity(InColor);
    }

    void SetDistanceText(FString InText)
    {
        TxtDistance.SetText(FText::FromString(InText));
    }

    void ResetAnims()
    {
        PlayAnimation(AnimStart, 0.f, 1, EUMGSequencePlayMode::Reverse, 10.f, false);
        PlayAnimation(AnimOut, 0.f, 1, EUMGSequencePlayMode::Reverse, 10.f, false);
    }

}