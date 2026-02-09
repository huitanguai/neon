event void FCommonLongClickState(const bool bIsPress);
event void FCommonLongClickUpdateProgress(const float CurLongTime);
event void FCommonLongClickComplete();
event void FCommonLongClickFail();

UENUM(Meta=(Displayname="动画类型"))
enum EBtnLongPressAnimType
{
    SequenceAnim    UMETA(Displayname="UMG 动画"),
    ProceduralAnim  UMETA(Displayname="程序动画(目前仅支持控制材质参数)"),
}

class ULongPressBtn : UCommonBackBtn
{
    // UPROPERTY(BindWidget)
    // UCommonBackBtn GroupBtn;

    UPROPERTY(BindWidget)
    UImage ImgBar;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LongView", Meta = (AllowPrivateAccess = "true", DisplayPriority = 0))
	private FMargin ImgBarPadding;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LongView", Meta = (AllowPrivateAccess = "true", DisplayPriority = 0))
	private FSlateBrush ImgBarBrush;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LongView|Anim", Meta = (AllowPrivateAccess = "true"))
    private EBtnLongPressAnimType AnimType;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LongView|Mat", Meta = (AllowPrivateAccess = "true", ToolTip = "材质控制"))
	private bool bIsMaterialBar = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LongView|Mat", Meta = (AllowPrivateAccess = "true", EditCondition=bIsMaterialBar, ToolTip = "控制材质背景色的参数名"))
    private FString MaterialBarBgColorParamName;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LongView|Mat", Meta = (AllowPrivateAccess = "true", EditCondition=bIsMaterialBar, ToolTip = "控制材质背景色的颜色值"))
    private FLinearColor MaterialBarBgColor;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LongView|Mat", Meta = (AllowPrivateAccess = "true", EditCondition=bIsMaterialBar, ToolTip = "控制材质颜色的参数名"))
    private FString MaterialBarColorParamName;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LongView|Mat", Meta = (AllowPrivateAccess = "true", EditCondition=bIsMaterialBar, ToolTip = "控制材质颜色的颜色值"))
    private FLinearColor MaterialBarColor;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LongView|Anim", Meta = (AllowPrivateAccess = "true", EditCondition="AnimType==EBtnLongPressAnimType::ProceduralAnim", ToolTip = "动画持续时间"))
	private int32 LongPressDuration = 1;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LongView|Anim", Meta = (AllowPrivateAccess = "true", EditCondition="AnimType==EBtnLongPressAnimType::ProceduralAnim", ToolTip = "控制材质进度的参数名"))
    private FString MaterialBarProgressParamName;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LongView|Anim", Meta = (AllowPrivateAccess = "true", EditCondition="AnimType==EBtnLongPressAnimType::ProceduralAnim", ToolTip = "中途失败时动画是否进行倒放"))
    private bool bIsIncompleteReversePlayback = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LongView|Anim", Meta = (AllowPrivateAccess = "true", EditCondition="AnimType==EBtnLongPressAnimType::SequenceAnim", ToolTip = "中途失败时动画是否进行倒放"))
    private FString SequenceName;

    private bool bIsLongPressing;
    private bool bIsLongFail;
    private FTimerHandle ProgressUpdateTimerHandle;
    private float CurrentHoldTime;
    private float LastProgressValue;
    private float ProgressUpdateInterval = 0.016f;
    private float ReverseSpeedMultiplier = 2;
    private int32 CurProgressValue = 0;
    private UWidgetAnimation LongPressAnimIns;
    private FWidgetAnimationDynamicEvent AnimFinishedDelegate;

    FCommonLongClickState CommonLongClickState;
    FCommonLongClickUpdateProgress CommonLongClickUpdateProgress;
    FCommonLongClickComplete CommonLongClickComplete;
    FCommonLongClickFail CommonLongClickFail;


    UFUNCTION(BlueprintOverride)
    void PreConstruct(bool IsDesignTime)
    {
        Super::PreConstruct(IsDesignTime);
        InitMatColor();
        InitImgPosAndSize();
    }

    UFUNCTION(BlueprintOverride)
	void Construct()
	{
        Super::Construct();
		Button.OnPressed.AddUFunction(this, n"OnBtnPressed");
        Button.OnReleased.AddUFunction(this, n"OnBtnUnlockReleased");
        if(AnimType == EBtnLongPressAnimType::SequenceAnim)
        {
            LongPressAnimIns = NeonMisc::GetWidgetAnimByName(this, FName(SequenceName));
            AnimFinishedDelegate.BindUFunction(this, n"OnLongPressAnimFinished");
        }
	}

	UFUNCTION(BlueprintOverride)
	void Destruct()
	{
        Super::Destruct();
		Button.OnPressed.Unbind(this, n"OnBtnPressed");
        Button.OnReleased.Unbind(this, n"OnBtnUnlockReleased");

        ClearTimerHandle();
	}

    private void InitMatColor()
    {
        UMaterialInstanceDynamic MatInsDynamic = ImgBar.GetDynamicMaterial();
        if(IsValid(MatInsDynamic))
        {
            MatInsDynamic.SetVectorParameterValue(FName(MaterialBarBgColorParamName), MaterialBarBgColor);
            MatInsDynamic.SetVectorParameterValue(FName(MaterialBarColorParamName), MaterialBarColor);
        }
    }

    private void InitImgPosAndSize()
    {
        //UCanvasPanelSlot CPSlot = WidgetLayout::SlotAsCanvasSlot(ImgBar);
        UOverlaySlot CPSlot = Cast<UOverlaySlot>(ImgBar.Slot);
        if(IsValid(CPSlot))
        {
            CPSlot.SetPadding(ImgBarPadding);
        }
        ImgBar.SetBrush(ImgBarBrush);
    }

    UFUNCTION()
    void OnBtnPressed()
    {
        if(!bIsLongPressing/** && CurProgressValue == 0 */)
        {
            StartLongPress();
            CommonLongClickState.Broadcast(true);
        }
    }

    UFUNCTION()
    void OnBtnUnlockReleased()
    {
        if(bIsLongPressing)
        {
            StopLongPress(false);
            CommonLongClickState.Broadcast(false);
        }
    }

    private void StartLongPress()
    {
		ResetData();
		bIsLongPressing = true;
		switch (AnimType)
		{
			case EBtnLongPressAnimType::SequenceAnim:
                PlayLongPressSequence();
				break;
			case EBtnLongPressAnimType::ProceduralAnim:
				ProgressUpdateTimerHandle = System::SetTimerByName(this, n"UpdateBarTimer", ProgressUpdateInterval, true);
				break;
            default:
                break;
		}
	}

    private void PlayLongPressSequence()
    {
        if(IsValid(LongPressAnimIns))
        {
            UnbindAllFromAnimationFinished(LongPressAnimIns);
            BindToAnimationFinished(LongPressAnimIns, AnimFinishedDelegate);
            PlayAnimation(LongPressAnimIns);
        }
    }

    UFUNCTION()
    void OnLongPressAnimFinished()
    {
        CommonLongClickComplete.Broadcast();
    }

	UFUNCTION()
	void UpdateBarTimer()
    {
        if(bIsLongFail)
        {
            CurrentHoldTime -= (ProgressUpdateInterval * ReverseSpeedMultiplier);
            if(CurrentHoldTime <= 0)
            {
                ClearTimerHandle();
                SetResultProgressValue(0);
            }
        }
        else
        {
            CurrentHoldTime += ProgressUpdateInterval;
        }
    
        float Progress = Math::Clamp(CurrentHoldTime / LongPressDuration, 0.f, 1.f);
        if(Math::Abs(Progress - LastProgressValue) >= 0.01f || Progress >= 1.f)
        {
            LastProgressValue = Progress;
            UpdateProgressVisual(Progress);
            CommonLongClickUpdateProgress.Broadcast(Progress);
        }
        
        if(Progress >= 1.0f && !bIsLongFail)
        {
            StopLongPress(true);
        }
    }

    void SetResultProgressValue(const int32 Progress)
    {
        CurProgressValue = Math::Clamp(Progress, 0, 1);
        UpdateProgressVisual(CurProgressValue);
    }

    private void UpdateProgressVisual(const float InProgress)
	{
		if (AnimType == EBtnLongPressAnimType::ProceduralAnim)
		{
			UMaterialInstanceDynamic MatInsDynamic = ImgBar.GetDynamicMaterial();
			if (IsValid(MatInsDynamic))
			{
				MatInsDynamic.SetScalarParameterValue(FName(MaterialBarProgressParamName), InProgress);
			}
		}
		else
		{
			SetAnimationCurrentTime(LongPressAnimIns, InProgress);
		}
	}

	private void StopLongPress(const bool bIsComplete)
    {
        if(!bIsLongPressing) return;

        bIsLongPressing = false;

        switch (AnimType)
		{
			case EBtnLongPressAnimType::SequenceAnim:
                if(IsValid(LongPressAnimIns))
                {
                    UnbindAllFromAnimationFinished(LongPressAnimIns);
                    StopAnimation(LongPressAnimIns);
                    SetResultProgressValue(bIsComplete ? 1 : 0);
                }
				break;
			case EBtnLongPressAnimType::ProceduralAnim:
				StopLongPressByProceduralAnim(bIsComplete);
				break;
            default:
                break;
		}

        if(bIsComplete)
        {
            CommonLongClickComplete.Broadcast();
        }
        else
        {
            CommonLongClickFail.Broadcast();
        }
    }

    private void StopLongPressByProceduralAnim(const bool bIsComplete)
    {
        if(bIsComplete || !bIsIncompleteReversePlayback)
        {
            ResetData();
        }
        bIsLongFail = !bIsComplete;
        if(bIsComplete)
        {
            SetResultProgressValue(1);
        }
        else if(!bIsIncompleteReversePlayback)
        {
           SetResultProgressValue(0);
        }
    }

    private void ClearTimerHandle()
    {
        System::ClearAndInvalidateTimerHandle(ProgressUpdateTimerHandle);
    }

    private void ResetData()
    {
        ClearTimerHandle();
        bIsLongFail = false;
        CurrentHoldTime = 0.f;
        LastProgressValue = 0.f;
    }
}