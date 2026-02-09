class UNeonLargeMapUserWidget_TaskInfo : UNeonLargeMapUserWidgetIconBase
{

    //Bind

    UPROPERTY(BindWidget)
    UCommonTextBlock TxtTitle;

    UPROPERTY(BindWidget)
    UCommonTextBlock TxtDetail;

    UPROPERTY(BindWidget)
    UImage ImgPicture;

    UPROPERTY(BindWidget)
    UNImage ImgStart1;

    UPROPERTY(BindWidget)
    UNImage ImgStart2;

    UPROPERTY(BindWidget)
    UNImage ImgStart3;

    UPROPERTY(BindWidget)
    UNImage ImgStart4;

    UPROPERTY(BindWidget)
    UNImage ImgStart5;

    UPROPERTY(BindWidget)
    UOverlay FrameReward;

    UPROPERTY(BindWidget)
    URichTextBlock TxtReward;

    UPROPERTY(BindWidget)
    UOverlay FrameDifficulty;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimOpen;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimClose;

    private TArray<UNImage> ImgDifficulty;

    private bool bOpening = false;
    private bool bClosing = false;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        Super::Construct();
        
        ImgDifficulty.Empty();
        ImgDifficulty.Add(ImgStart1);
        ImgDifficulty.Add(ImgStart2);
        ImgDifficulty.Add(ImgStart3);
        ImgDifficulty.Add(ImgStart4);
        ImgDifficulty.Add(ImgStart5);
    }

    void SetTaskInfo(FNeonMapTaskInfo Info)
    {
        TaskInfo = Info;
        RetryUpdateTaskInfo();
    }

    UFUNCTION()
    void RetryUpdateTaskInfo()
    {
        if(IsValid(TxtTitle) && IsValid(TxtDetail))
        {
            TxtTitle.SetText(TaskInfo.Name);
            TxtDetail.SetText(TaskInfo.TaskDesc);

            TaskStateTreeType::ETaskDifficulty difficulty = TaskInfo.TaskDiff;
            for (int i = 0; i < ImgDifficulty.Num(); i++)
            {
                ImgDifficulty[i].SetCurrentIndex(TaskStateTreeType::ETaskDifficulty(i) < difficulty ? 1 : 0);
            }

            if(TaskInfo.AwardDesc.IsEmpty())
            {
                FrameReward.SetVisibility(ESlateVisibility::Collapsed);
            }
            else
            {
                FrameReward.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
                TxtReward.SetText(TaskInfo.AwardDesc);
                TxtReward.SetDefaultColorAndOpacity(TaskInfo.AwardColor);
            }

            if (IsValid(TaskInfo.TaskPreviewPicture.Get()))
            {
                ImgPicture.SetBrushFromTexture(TaskInfo.TaskPreviewPicture.Get());
            }
        }
        else
        {
            System::SetTimerByName(this, n"RetryUpdateTaskInfo", 0.1f, false);
        }
    }

    void PlayOpenAnim()
    {
        bOpening = true;
        bClosing = false;
        FlushAnimations();
        if(IsValid(AnimOpen))
        {
            PlayAnimation(AnimOpen, 0.0f, 1, EUMGSequencePlayMode::Forward, 1.0f, false);
        }
    }

    void PlayCloseAnim()
    {
        bClosing = true;
        bOpening = false;
        if (IsAnimationPlaying(AnimOpen))
        {
            PauseAnimation(AnimOpen);
        }
        if(IsValid(AnimClose))
        {
            PlayAnimation(AnimClose, 0.0f, 1, EUMGSequencePlayMode::Forward, 1.0f, true);
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnAnimationFinished(const UWidgetAnimation Animation)
    {
        if (Animation == AnimOpen && bOpening)
        {
            ViewUtil::SetActive(this, true);
        }
        if (Animation == AnimClose && bClosing)
        {
            ViewUtil::SetActive(this, false);
        }
    }
}