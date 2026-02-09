
UCLASS()
class UWBP_EvacuateStation_ReturnRoute_Panel_AS : UUMGExtUserWidget
{
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimStageStart1;

    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimStageStart2;

    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimOut;

    UPROPERTY(BindWidgetOptional)
    UUserWidget WBP_BG;

    UPROPERTY(BindWidgetOptional)
    UMissionCom_StartTitle WBP_MissionCom_StartTitle;

    UPROPERTY(BindWidgetOptional)
    UCanvasPanel FrameReturnRoute_1;

    UPROPERTY(BindWidgetOptional)
    UCanvasPanel FrameReturnRoute_2;

    UPROPERTY(BindWidgetOptional)
    UCanvasPanel FrameBtn;

    UPROPERTY(BindWidgetOptional)
    UMissionCom_ConfirmBtn WBP_MissionCom_ConfirmBtn;

    private bool bReturnRouteSequencePlaying = false;
    private FString TitleTextKey;
    private FString TaskTextKey1;
    private FString TaskTextKey2;

    UFUNCTION()
    void SetShowTitle()
    {
        if(IsValid(WBP_MissionCom_StartTitle))
            WBP_MissionCom_StartTitle.SetVisibility(ESlateVisibility::Visible);
        if(IsValid(FrameBtn))
            FrameBtn.SetVisibility(ESlateVisibility::Visible);

        if(IsValid(FrameReturnRoute_1))
            FrameReturnRoute_1.SetVisibility(ESlateVisibility::Collapsed);
        if(IsValid(FrameReturnRoute_2))
            FrameReturnRoute_2.SetVisibility(ESlateVisibility::Collapsed);
    }

    UFUNCTION()
    void SetShowTitleEx(bool bShowConfirmBtn)
    {
        if(IsValid(WBP_MissionCom_StartTitle))
            WBP_MissionCom_StartTitle.SetVisibility(ESlateVisibility::Visible);
        if(IsValid(FrameBtn))
            FrameBtn.SetVisibility(bShowConfirmBtn ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);

        if(IsValid(FrameReturnRoute_1))
            FrameReturnRoute_1.SetVisibility(ESlateVisibility::Collapsed);
        if(IsValid(FrameReturnRoute_2))
            FrameReturnRoute_2.SetVisibility(ESlateVisibility::Collapsed);
    }

    UFUNCTION()
    void SetTitleKeys(FString InTitleTextKey, FString InTaskTextKey1, FString InTaskTextKey2)
    {
        TitleTextKey = InTitleTextKey;
        TaskTextKey1 = InTaskTextKey1;
        TaskTextKey2 = InTaskTextKey2;
    }

    UFUNCTION()
    void ApplyTitleStage1()
    {
        if(!IsValid(WBP_MissionCom_StartTitle))
            return;
        WBP_MissionCom_StartTitle.SetTitleByTextId(TitleTextKey, TaskTextKey1, "1/2");
    }

    UFUNCTION()
    void ApplyTitleStage2()
    {
        if(!IsValid(WBP_MissionCom_StartTitle))
            return;
        WBP_MissionCom_StartTitle.SetTitleByTextId(TitleTextKey, TaskTextKey2, "2/2");
    }

    UFUNCTION()
    void SetConfirmVisible(bool bVisible)
    {
        if(IsValid(FrameBtn))
            FrameBtn.SetVisibility(bVisible ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    }

    UFUNCTION()
    void SetReturnRouteFramesVisible(bool bVisible)
    {
        ESlateVisibility TargetVisibility = bVisible ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed;
        if(IsValid(FrameReturnRoute_1))
            FrameReturnRoute_1.SetVisibility(TargetVisibility);
        if(IsValid(FrameReturnRoute_2))
            FrameReturnRoute_2.SetVisibility(TargetVisibility);
    }

    UFUNCTION()
    void PlayEnterAnim(FWidgetAnimationDynamicEvent InEnterFinishedDelegate)
    {
        if(IsValid(AnimStageStart1))
            UnbindAllFromAnimationFinished(AnimStageStart1);

        if(IsValid(AnimStageStart1))
        {
            BindToAnimationFinished(AnimStageStart1, InEnterFinishedDelegate);
            PlayAnimation(AnimStageStart1);
        }
        else
        {
            InEnterFinishedDelegate.ExecuteIfBound();
        }
    }

    UFUNCTION()
    void PlayExitSequence(FWidgetAnimationDynamicEvent InOutFinishedDelegate)
    {
        bReturnRouteSequencePlaying = true;

        if(IsValid(FrameReturnRoute_1))
            FrameReturnRoute_1.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        if(IsValid(FrameReturnRoute_2))
            FrameReturnRoute_2.SetVisibility(ESlateVisibility::SelfHitTestInvisible);

        if(IsValid(AnimStageStart2))
            UnbindAllFromAnimationFinished(AnimStageStart2);
        if(IsValid(AnimOut))
            UnbindAllFromAnimationFinished(AnimOut);

        if(IsValid(AnimStageStart2))
        {
            FWidgetAnimationDynamicEvent Delegate;
            Delegate.BindUFunction(this, n"OnReturnRouteAnimStart2Finished");
            BindToAnimationFinished(AnimStageStart2, Delegate);
        }

        UWidgetAnimation EndAnim = nullptr;
        if(IsValid(AnimOut))
            EndAnim = AnimOut;
        else if(IsValid(AnimStageStart2))
            EndAnim = AnimStageStart2;

        if(IsValid(EndAnim))
            BindToAnimationFinished(EndAnim, InOutFinishedDelegate);

        if(IsValid(AnimOut))
        {
            FWidgetAnimationDynamicEvent InternalOutDelegate;
            InternalOutDelegate.BindUFunction(this, n"OnReturnRouteAnimOutFinished_Internal");
            BindToAnimationFinished(AnimOut, InternalOutDelegate);
        }

        if(IsValid(AnimStageStart2))
            PlayAnimation(AnimStageStart2);
        else
            StartReturnRouteOut();
    }

    UFUNCTION()
    private void OnReturnRouteAnimStart2Finished()
    {
        if(IsValid(AnimStageStart2))
            UnbindAllFromAnimationFinished(AnimStageStart2);

        StartReturnRouteOut();
    }

    private void StartReturnRouteOut()
    {
        if(IsValid(AnimOut))
            PlayAnimation(AnimOut);
        else
            OnReturnRouteAnimOutFinished_Internal();
    }

    UFUNCTION()
    private void OnReturnRouteAnimOutFinished_Internal()
    {
        if(IsValid(AnimOut))
            UnbindAllFromAnimationFinished(AnimOut);

        bReturnRouteSequencePlaying = false;
    }

    UFUNCTION(BlueprintEvent)
    void SetTitle(FString TxtTitle, FString TxtTask, FString TxtProgressNum)
    {
        
    }
}
