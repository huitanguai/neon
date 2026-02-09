
UCLASS(Blueprintable)
class UWBP_EvacuateStation_Panel_As : UUMGExtUserWidget
{
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimStageStart1;

    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimStageStart2;
    
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimStageStart3;

    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimOut;
    
    UPROPERTY(BindWidgetOptional)
    UUserWidget WBP_BG;

    UPROPERTY(BindWidgetOptional,BlueprintReadWrite)
    UMissionCom_StartTitle WBP_MissionCom_StartTitle;

    UPROPERTY(BindWidgetOptional)
    UMissionCom_Authentication_Start WBP_MissionCom_Authentication_Start;

    UPROPERTY(BindWidgetOptional)
    UCanvasPanel FrameSlider;

    UPROPERTY(BindWidgetOptional)
    UCanvasPanel FrameSurface;

    UPROPERTY(BindWidgetOptional)
    UCanvasPanel FrameBtn;

    UPROPERTY(BindWidgetOptional)
    UMissionCom_ConfirmBtn WBP_MissionCom_ConfirmBtn;

    private bool bAuthSequencePlaying = false;
    private FString Stage2TitleTextKey;
    private FString Stage2TaskTextKey;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        SetShowTitle(true);
    }

    UFUNCTION()
    void SetShowTitle(bool bShow)
    {
        if(IsValid(WBP_MissionCom_StartTitle))
            WBP_MissionCom_StartTitle.SetVisibility(bShow ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
        if(IsValid(FrameBtn))
            FrameBtn.SetVisibility(bShow ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);

        if(IsValid(WBP_MissionCom_Authentication_Start))
            WBP_MissionCom_Authentication_Start.SetVisibility(bShow ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
        if(IsValid(WBP_BG))
            WBP_BG.SetVisibility(bShow ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
        if(IsValid(FrameSlider))
            FrameSlider.SetVisibility(bShow ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
        if(IsValid(FrameSurface))
            FrameSurface.SetVisibility(bShow ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
    }

    UFUNCTION()
    void SetStage2TitleKeys(FString InTitleTextKey, FString InTaskTextKey)
    {
        Stage2TitleTextKey = InTitleTextKey;
        Stage2TaskTextKey = InTaskTextKey;
    }

    UFUNCTION()
    void ApplyStage2TitleAndProgress(FString InProgressRaw)
    {
        if(!IsValid(WBP_MissionCom_StartTitle))
            return;
        if(Stage2TitleTextKey.IsEmpty() && Stage2TaskTextKey.IsEmpty())
            return;

        WBP_MissionCom_StartTitle.SetTitleByTextId(Stage2TitleTextKey, Stage2TaskTextKey, InProgressRaw);
    }

    UFUNCTION()
    void SetStage2ProgressOnly(FString InProgressRaw)
    {
        if(!IsValid(WBP_MissionCom_StartTitle))
            return;
        WBP_MissionCom_StartTitle.SetProgressNumRaw(InProgressRaw);
    }

    UFUNCTION()
    void PlayAuthenticationSequence(FWidgetAnimationDynamicEvent InPanelOutFinishedDelegate)
    {
        bAuthSequencePlaying = true;

        //SetShowTitle(false);
        if(IsValid(WBP_MissionCom_Authentication_Start))
            WBP_MissionCom_Authentication_Start.SetVisibility(ESlateVisibility::Visible);
        if(IsValid(FrameBtn))
            FrameBtn.SetVisibility(ESlateVisibility::Collapsed);
        if(IsValid(FrameSurface))
            FrameSurface.SetVisibility(ESlateVisibility::Visible);

        ApplyStage2TitleAndProgress("1/3");

        if(IsValid(WBP_MissionCom_Authentication_Start))
        {
            WBP_MissionCom_Authentication_Start.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
            StartAuthStartThenLoop();
        }

        if(IsValid(AnimStageStart1))
            UnbindAllFromAnimationFinished(AnimStageStart1);
        if(IsValid(AnimStageStart2))
            UnbindAllFromAnimationFinished(AnimStageStart2);
        if(IsValid(AnimStageStart3))
            UnbindAllFromAnimationFinished(AnimStageStart3);
        if(IsValid(AnimOut))
            UnbindAllFromAnimationFinished(AnimOut);

        if(IsValid(AnimStageStart1))
        {
            FWidgetAnimationDynamicEvent Delegate;
            Delegate.BindUFunction(this, n"OnAnimStageStart1Finished");
            BindToAnimationFinished(AnimStageStart1, Delegate);
        }

        if(IsValid(AnimStageStart2))
        {
            FWidgetAnimationDynamicEvent Delegate;
            Delegate.BindUFunction(this, n"OnAnimStageStart2Finished");
            BindToAnimationFinished(AnimStageStart2, Delegate);
        }

        if(IsValid(AnimStageStart3))
        {
            FWidgetAnimationDynamicEvent Delegate;
            Delegate.BindUFunction(this, n"OnAnimStageStart3Finished");
            BindToAnimationFinished(AnimStageStart3, Delegate);
        }

        UWidgetAnimation EndAnim = nullptr;
        if(IsValid(AnimOut))
            EndAnim = AnimOut;
        else if(IsValid(AnimStageStart3))
            EndAnim = AnimStageStart3;
        else if(IsValid(AnimStageStart2))
            EndAnim = AnimStageStart2;
        else if(IsValid(AnimStageStart1))
            EndAnim = AnimStageStart1;

        if(IsValid(EndAnim))
            BindToAnimationFinished(EndAnim, InPanelOutFinishedDelegate);

        if(IsValid(AnimOut))
        {
            FWidgetAnimationDynamicEvent InternalOutDelegate;
            InternalOutDelegate.BindUFunction(this, n"OnAnimStageOutFinished_Internal");
            BindToAnimationFinished(AnimOut, InternalOutDelegate);
        }

        if(IsValid(AnimStageStart1))
        {
            PlayAnimation(AnimStageStart1);
        }
        else if(IsValid(AnimStageStart2))
        {
            PlayAnimation(AnimStageStart2);
        }
        else if(IsValid(AnimStageStart3))
        {
            PlayAnimation(AnimStageStart3);
        }
        else if(IsValid(AnimOut))
        {
            StartPanelOutAndAuthOut();
        }
        else
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Warning, f"{GetName()}::PlayAuthenticationSequence no animation bound");
            bAuthSequencePlaying = false;
        }
    }

    UFUNCTION()
    void OnAnimStageStart1Finished()
    {
        if(IsValid(AnimStageStart1))
            UnbindAllFromAnimationFinished(AnimStageStart1);

        SetStage2ProgressOnly("2/3");

        if(IsValid(AnimStageStart2))
            PlayAnimation(AnimStageStart2);
        else
            OnAnimStageStart2Finished();
    }

    UFUNCTION()
    void OnAnimStageStart2Finished()
    {
        if(IsValid(AnimStageStart2))
            UnbindAllFromAnimationFinished(AnimStageStart2);

        if(IsValid(AnimStageStart3))
            PlayAnimation(AnimStageStart3);
        else
            OnAnimStageStart3Finished();
    }

    UFUNCTION()
    void OnAnimStageStart3Finished()
    {
        if(IsValid(AnimStageStart3))
            UnbindAllFromAnimationFinished(AnimStageStart3);

        SetStage2ProgressOnly("3/3");

        StartPanelOutAndAuthOut();
    }

    private void StartPanelOutAndAuthOut()
    {
        if(IsValid(WBP_MissionCom_Authentication_Start))
            WBP_MissionCom_Authentication_Start.PlayAnimBy(EMO_ProgressAnimType::Out);

        if(IsValid(AnimOut))
            PlayAnimation(AnimOut);
        else
            OnAnimStageOutFinished_Internal();
    }

    UFUNCTION()
    void OnAnimStageOutFinished_Internal()
    {
        if(IsValid(AnimOut))
            UnbindAllFromAnimationFinished(AnimOut);

        if(IsValid(WBP_MissionCom_Authentication_Start))
        {
            WBP_MissionCom_Authentication_Start.UnbindAllFromAnimFinishedBy(EMO_ProgressAnimType::Start);
            WBP_MissionCom_Authentication_Start.UnbindAllFromAnimFinishedBy(EMO_ProgressAnimType::Refresh);
            WBP_MissionCom_Authentication_Start.UnbindAllFromAnimFinishedBy(EMO_ProgressAnimType::Out);
        }

        bAuthSequencePlaying = false;
    }

    private void StartAuthStartThenLoop()
    {
        if(!IsValid(WBP_MissionCom_Authentication_Start))
            return;

        WBP_MissionCom_Authentication_Start.UnbindAllFromAnimFinishedBy(EMO_ProgressAnimType::Start);

        FWidgetAnimationDynamicEvent Delegate;
        Delegate.BindUFunction(this, n"OnAuthStartAnimFinished_Internal");
        WBP_MissionCom_Authentication_Start.BindToAnimFinishedBy(EMO_ProgressAnimType::Start, Delegate);
        WBP_MissionCom_Authentication_Start.PlayAnimBy(EMO_ProgressAnimType::Start);
    }

    UFUNCTION()
    void OnAuthStartAnimFinished_Internal()
    {
        if(!IsValid(WBP_MissionCom_Authentication_Start))
            return;

        WBP_MissionCom_Authentication_Start.UnbindAllFromAnimFinishedBy(EMO_ProgressAnimType::Start);
        WBP_MissionCom_Authentication_Start.PlayLoopAnim();
    }

    UFUNCTION()
    void SetShowSurface(bool bShow)
    {
        if(IsValid(FrameSurface))
            FrameSurface.SetVisibility(bShow ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    }

    UFUNCTION(BlueprintEvent)
    void SetTitle(FString TxtTitle,FString TxtTask,FString TxtProgressNum)
    {
        
    }
}
