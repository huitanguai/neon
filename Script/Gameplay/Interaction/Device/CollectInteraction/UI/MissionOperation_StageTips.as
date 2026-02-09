struct FMO_StageTipsData
{
    TArray<FGameplayTag> KeyTags;
    FText TxtTitle;
    UUserWidget ParentUI = nullptr;
}

class UMissionOperation_StageTips : UNeonCommonUserWidgetBase
{
    UPROPERTY(BindWidget)
    UOverlay FrameTitle;
    UPROPERTY(BindWidget)
    UCommonTextBlock TxtTitle;
    UPROPERTY(BindWidget)
    UCommonTextBlock TxtTips;
    UPROPERTY(BindWidget)
    UCommonTextBlock TxtTipsTitle;
    UPROPERTY(BindWidget)
    UImage ImgBtnA;
    UPROPERTY(BindWidget)
    UImage ImgBtnS;
    UPROPERTY(BindWidget)
    UImage ImgBtnW;
    UPROPERTY(BindWidget)
    UImage ImgBtnD;

    UPROPERTY(BindWidgetAnim, Transient)
	UWidgetAnimation AnimError;

    UPROPERTY()
    TMap<FGameplayTag, FText> KeyDic;

    void SetData(FMO_StageTipsData InData)
    {
        ViewUtil::SetActive(ImgBtnA, false);
        ViewUtil::SetActive(ImgBtnS, false);
        ViewUtil::SetActive(ImgBtnW, false);
        ViewUtil::SetActive(ImgBtnD, false);
        for(auto& Tmp : InData.KeyTags)
        {
            if(Tmp == GameplayTags::InputTag_Interact_Device_W)
                ViewUtil::SetActive(ImgBtnW, true);
            else if(Tmp == GameplayTags::InputTag_Interact_Device_A)
                ViewUtil::SetActive(ImgBtnA, true);
            else if(Tmp == GameplayTags::InputTag_Interact_Device_S)
                ViewUtil::SetActive(ImgBtnS, true);
            else if(Tmp == GameplayTags::InputTag_Interact_Device_D)
                ViewUtil::SetActive(ImgBtnD, true);
        }

        UResourceCollection_Main RC_Main = IsValid(InData.ParentUI) ? Cast<UResourceCollection_Main>(InData.ParentUI) : nullptr;
        ViewUtil::SetActive(FrameTitle, !IsValid(RC_Main));
        
        ViewUtil::SetActive(TxtTipsTitle, !InData.KeyTags.IsEmpty());
        
        if(!InData.TxtTitle.IsEmpty())
        {
            TxtTitle.SetText(InData.TxtTitle);
        }
    }

    void PlayAnimError()
    {
        TxtTitle.SetText(NeonL10N::GetCodeText("CalibrateError"));
        FWidgetAnimationDynamicEvent InDelegate;
        UnbindAllFromAnimationFinished(AnimError);
        InDelegate.BindUFunction(this, n"OnAnimErrorFinish");
        BindToAnimationFinished(AnimError, InDelegate);
        PlayAnimation(AnimError);
    }

    UFUNCTION()
    void OnAnimErrorFinish()
    {
        TxtTitle.SetText(NeonL10N::GetCodeText("CalibrateInProgress"));
    }
}