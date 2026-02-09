class UScoreboardListIItem_as : UUserWidget
{
    UPROPERTY(BindWidget) 
    UCommonTextBlock PlayerNameText;

    UPROPERTY(BindWidget) 
    UCommonTextBlock WholeGameKillsText;

    UPROPERTY(BindWidget) 
    UCommonTextBlock WholeGameDeathCount;

    UPROPERTY(BindWidget) 
    UCommonTextBlock WholeGameDamageText;

    UPROPERTY(BindWidget) 
    UCommonTextBlock WholeGameHealingText;

    UPROPERTY(BindWidget) 
    UCommonTextBlock WholeGameGainText;

    UPROPERTY(BindWidget) 
    UImage Icon_Self;

    UPROPERTY(BindWidget) 
    UImage mvp_tag_2;
    
    UPROPERTY(BindWidget) 
    UImage mvp_back_2;
    
    UPROPERTY(BindWidgetAnim) 
    UWidgetAnimation AnimOnStart;

    UPROPERTY(BindWidgetAnim) 
    UWidgetAnimation AnimOn_self;
    
    UPROPERTY(Category = "config")
    FSlateColor HighLighSlateColor;

    UPROPERTY(Category = "config")
    FSlateColor NormalSlateColor;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {

    }
    
    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        
    }

    void ShowWholeCountDataUI(const FWholeGameCountData &WholeGameCountData)
    {
        PlayerNameText.SetText(FText::FromString(WholeGameCountData.PlayerName));
        
        WholeGameDamageText.SetText(FText::AsNumber(Math::RoundToInt(WholeGameCountData.WholeGameDamage), FNumberFormattingOptions()));
        WholeGameDamageText.SetColorAndOpacity(WholeGameCountData.bHighestWholeGameDamage ? HighLighSlateColor: NormalSlateColor);

        WholeGameKillsText.SetText(FText::AsNumber(WholeGameCountData.WholeGameKills, FNumberFormattingOptions()));
        WholeGameKillsText.SetColorAndOpacity(WholeGameCountData.bHighestWholeGameKills ? HighLighSlateColor: NormalSlateColor);

        WholeGameHealingText.SetText(FText::AsNumber(Math::RoundToInt(WholeGameCountData.WholeGameHealing), FNumberFormattingOptions()));
        WholeGameHealingText.SetColorAndOpacity(WholeGameCountData.bHighestWholeGameHealing ? HighLighSlateColor: NormalSlateColor);

        WholeGameDeathCount.SetText(FText::AsNumber(WholeGameCountData.DeathCount, FNumberFormattingOptions()));
        WholeGameDeathCount.SetColorAndOpacity(WholeGameCountData.bLowestDeathCount ? HighLighSlateColor: NormalSlateColor);

        WholeGameGainText.SetText(FText::AsNumber(WholeGameCountData.WholeGameGetValue, FNumberFormattingOptions()));
        WholeGameDeathCount.SetColorAndOpacity(WholeGameCountData.bLowestDeathCount ? HighLighSlateColor: NormalSlateColor);


        if(WholeGameCountData.IsMVP)
        {
            mvp_tag_2.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
            PlayAnimation(AnimOnStart);
        }
        else
        {
            mvp_tag_2.SetVisibility(ESlateVisibility::Collapsed);
        }

        APlayerController Controller =  GetOwningPlayer();
        if (!IsValid(Controller)) return;

        ALyraPlayerState PlayerState = Cast<ALyraPlayerState>(Controller.PlayerState);
		if (!IsValid(PlayerState)) return;

        if(PlayerState.GetPlayerUID() == WholeGameCountData.PlayerUID)
        {
            PlayAnimation(AnimOn_self);
        }
        else
        {
            Icon_Self.SetRenderOpacity(0);
            mvp_back_2.SetRenderOpacity(0);
        }

    }
   
}