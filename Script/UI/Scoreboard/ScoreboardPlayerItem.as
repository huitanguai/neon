class UScoreboardPlayerItem_as : UUserWidget
{

    UPROPERTY(BindWidget) 
    UCommonTextBlock TxtName;

    UPROPERTY(BindWidget) 
    UCommonTextBlock TxtNumPoint;

    UPROPERTY(BindWidget) 
    UCommonTextBlock TxtNumGain;

    UPROPERTY(BindWidget) 
    UImage ImgIconHead;

    UPROPERTY(BindWidget) 
    UOverlay FrameMVP;

    UPROPERTY(BindWidget) 
    UOverlay FrameArrow;

    UPROPERTY(BindWidget) 
    UImage ImgIconSelf;

    UPROPERTY(BindWidget) 
    UImage ImgBgSelf;

    UPROPERTY(BindWidgetAnim) 
    UWidgetAnimation AnimMVP;

    UPROPERTY(BindWidgetAnim) 
    UWidgetAnimation AnimSelf;

    UPROPERTY(BindWidgetAnim) 
    UWidgetAnimation AnimLoop;

    void ShowWholeCountDataUI(const FWholeGameCountData &WholeGameCountData)
    {

        TxtName.SetText(FText::FromString(WholeGameCountData.PlayerName));
        
        TxtNumPoint.SetText(FText::AsNumber(Math::RoundToInt(WholeGameCountData.WholeGameDamage), FNumberFormattingOptions()));

        TxtNumGain.SetText(FText::AsNumber(Math::RoundToInt(WholeGameCountData.WholeGameGetValue), FNumberFormattingOptions()));

        ImgIconHead.SetColorAndOpacity(WholeGameCountData.PlayerNameColor);

        if(WholeGameCountData.IsMVP)
        {
            PlayAnimation(AnimMVP);
        }
        else
        {
            FrameMVP.SetRenderOpacity(0);
        }

        APlayerController Controller =  GetOwningPlayer();
        if (!IsValid(Controller)) return;

        ALyraPlayerState PlayerState = Cast<ALyraPlayerState>(Controller.PlayerState);
		if (!IsValid(PlayerState)) return;

        if(PlayerState.GetPlayerUID() == WholeGameCountData.PlayerUID)
        {
            FrameArrow.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
            ImgIconSelf.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
            ImgBgSelf.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
            UnbindAllFromAnimationFinished(AnimSelf);
            FWidgetAnimationDynamicEvent InDelegate;
            InDelegate.BindUFunction(this,n"OnPlayAnimSelf");
            BindToAnimationFinished(AnimSelf, InDelegate);
            PlayAnimation(AnimSelf);
        }
        else
        {
            FrameArrow.SetVisibility(ESlateVisibility::Collapsed);
            ImgIconSelf.SetVisibility(ESlateVisibility::Collapsed);
            ImgBgSelf.SetVisibility(ESlateVisibility::Collapsed);
            PlayAnimation(AnimLoop, 0, 0);
        }
    }

    UFUNCTION()
    void OnPlayAnimSelf()
    {
        UnbindAllFromAnimationFinished(AnimSelf);
        PlayAnimation(AnimLoop, 0, 0);
    }

}