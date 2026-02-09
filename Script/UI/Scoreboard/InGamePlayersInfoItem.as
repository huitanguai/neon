class UInGamePlayersInfoItem_as : UUserWidget
{
    UPROPERTY(BindWidget) 
    UCommonTextBlock TxtName;

    UPROPERTY(BindWidget) 
    UCommonTextBlock WholeGameDamageText;
    
    UPROPERTY(BindWidget) 
    UCommonTextBlock WholeGameKillsText;

    UPROPERTY(BindWidget) 
    UCommonTextBlock WholeGameDeathCount;

    UPROPERTY(BindWidget) 
    UCommonTextBlock WholeGameHealingText;

    UPROPERTY(BindWidget) 
    UImage ImgIconHaed;

    UPROPERTY(BindWidget) 
    UImage ImgSelfArrow;

    UPROPERTY(BindWidget)
    UOverlay FrameOffline;


    UPROPERTY(Category = "config")
    FSlateColor HighLighSlateColor;

    UPROPERTY(Category = "config")
    FSlateColor NormalSlateColor;

    UPROPERTY(Category = "Config")
    FLinearColor OfflineColor;

    void ShowWholeCountDataUI(const FWholeGameCountData &WholeGameCountData)
    {
        TxtName.SetText(FText::FromString(WholeGameCountData.PlayerName));
        TxtName.SetColorAndOpacity(WholeGameCountData.PlayerNameColor);

        ImgIconHaed.SetColorAndOpacity(WholeGameCountData.PlayerNameColor);

        WholeGameDamageText.SetText(FText::AsNumber(Math::RoundToInt(WholeGameCountData.WholeGameDamage),FNumberFormattingOptions()));
        WholeGameDamageText.SetColorAndOpacity(WholeGameCountData.bHighestWholeGameDamage ? HighLighSlateColor: NormalSlateColor);

        
        WholeGameKillsText.SetText(FText::AsNumber(WholeGameCountData.WholeGameKills,FNumberFormattingOptions()));
        WholeGameKillsText.SetColorAndOpacity(WholeGameCountData.bHighestWholeGameKills ? HighLighSlateColor: NormalSlateColor);

        
        WholeGameHealingText.SetText(FText::AsNumber(WholeGameCountData.WholeGameHealing,FNumberFormattingOptions()));
        WholeGameHealingText.SetColorAndOpacity(WholeGameCountData.bHighestWholeGameHealing ? HighLighSlateColor: NormalSlateColor);
        
        WholeGameDeathCount.SetText(FText::AsNumber(WholeGameCountData.DeathCount, FNumberFormattingOptions()));
        WholeGameDeathCount.SetColorAndOpacity(WholeGameCountData.bLowestDeathCount ? HighLighSlateColor: NormalSlateColor);

        APlayerController Controller =  GetOwningPlayer();
        if (!IsValid(Controller)) return;

        ALyraPlayerState PlayerState = Cast<ALyraPlayerState>(Controller.PlayerState);
		if (!IsValid(PlayerState)) return;

        if(PlayerState.GetPlayerUID() == WholeGameCountData.PlayerUID)
        {
            ImgSelfArrow.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        }
        else
        {
            ImgSelfArrow.SetVisibility(ESlateVisibility::Collapsed);
        }

        //设置队友离线显示
        Log(f"ShowWholeCountDataUI PlayerUID:{WholeGameCountData.PlayerUID}  bOffline:{WholeGameCountData.bOffline}");
        ViewUtil::SetActive(FrameOffline, WholeGameCountData.bOffline);
        if(WholeGameCountData.bOffline)
        {
            TxtName.SetColorAndOpacity(OfflineColor);
        }
    }
}