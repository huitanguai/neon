class UTaskTips3 : UTaskTipsBase
{
    UPROPERTY(BindWidget)
    UTextBlock TxtTitle;

    UPROPERTY(BindWidget)
    UOverlay FrameDeco;

    UPROPERTY(BindWidget)
    UHorizontalBox HBoxTitle;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimInStart;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimInOut;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimLoop;

    UPROPERTY()
    UTaskData TaskData;

    UFUNCTION(BlueprintOverride)
    private void OnCreated()
    {
        TxtTitle = Cast<UTextBlock>(UMGWidget.FindChildWidget(n"TxtTitle"));
        FrameDeco = Cast<UOverlay>(UMGWidget.FindChildWidget(n"FrameDeco"));
        HBoxTitle = Cast<UHorizontalBox>(UMGWidget.FindChildWidget(n"HBoxTitle"));

        AnimInStart = UMGWidget.GetAnimationByName(n"AnimInStart");
        AnimInOut = UMGWidget.GetAnimationByName(n"AnimInOut");
        AnimLoop = UMGWidget.GetAnimationByName(n"AnimLoop");
    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        Super::OnShow();
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        Super::OnHide();
    }

    UFUNCTION()
    void SetData(UTaskData InTaskData)
    {
        TaskData = InTaskData;
        if(TaskData != nullptr)
        {
            FText TaskStr = FText::Format(NeonL10N::GetCodeText("MissionComplete"), TaskData.GetTaskName());
            TxtTitle.SetText(TaskStr);
            // TODO: 
            // if(TaskData.bMannualHide)
            //     DelayFuc();
            //ChangeTipColor(TaskData.Color);
            DelayFuc();
        }
        ChangeTipColor(FSlateColor(FLinearColor(1, 1, 1, 1)));
        
        PlayUIAnimation(n"AnimInStart", 1, EUMGSequencePlayMode::Forward);
        // PlayAnimation(AnimInStart, 0, 1, EUMGSequencePlayMode::Forward, 1);
        UAkAudioEvent Event = Cast<UAkAudioEvent>(LoadObject(this, "/Game/WwiseAudio/Events/Default_Work_Unit/UI/ui_side_finish.ui_side_finish"));
        AkGameplay::PostEvent(Event, UMGWidget.GetOwningPlayer(), 0);
    }

    UFUNCTION(BlueprintOverride)
    void SetData_ST(TaskStateTreeType::UTaskData_ST InTaskData)
    {
        Super::SetData_ST(InTaskData);

        // 2. 清理所有延迟函数
        System::ClearTimer(this, "AnimInOut_Delay");
        System::ClearTimer(this, "Hide_Delay");

        if(TaskData_ST != nullptr)
        {
            FText TaskStr = InTaskData.TaskConfig.TaskEndBannerContentDesc.IsEmpty() ? FText::Format(NeonL10N::GetCodeText("MissionComplete"), TaskData_ST.TaskConfig.Name) : InTaskData.TaskConfig.TaskEndBannerContentDesc;
            TxtTitle.SetText(TaskStr);
            // TODO: 
            // if(TaskData.bMannualHide)
            //     DelayFuc();
            //ChangeTipColor(TaskData.Color);
            DelayFuc();
        }
        ChangeTipColor(FSlateColor(FLinearColor(1, 1, 1, 1)));
        
        PlayUIAnimation(n"AnimInStart", 1, EUMGSequencePlayMode::Forward);
        // PlayAnimation(AnimInStart, 0, 1, EUMGSequencePlayMode::Forward, 1);
        // UAkAudioEvent Event = Cast<UAkAudioEvent>(LoadObject(this, "/Game/WwiseAudio/Events/Default_Work_Unit/UI/ui_side_finish.ui_side_finish"));
        // AkGameplay::PostEvent(Event, GetOwningPlayer(), 0);
    }

    UFUNCTION()
    void DelayFuc()
    {
        System::SetTimer(this, "AnimInOut_Delay", 5, false);
        System::SetTimer(this, "Hide_Delay", 6.5f, false);
    }

    UFUNCTION()
    void AnimInOut_Delay()
    {
        System::ClearTimer(this,f"AnimInOut_Delay");
        PlayUIAnimation(n"AnimInOut", 1, EUMGSequencePlayMode::Forward);
        // PlayAnimation(AnimInOut, 0, 1, EUMGSequencePlayMode::Forward, 1);
    }

    UFUNCTION(BlueprintOverride)
    void Hide_Delay()
    {
        System::ClearTimer(this,f"Hide_Delay");
        Super::Hide_Delay();
    }

    UFUNCTION()
    void ChangeTipColor(FSlateColor InColor)
    {
        FSlateColor TargetColor = InColor;

        TArray<UWidget> FrameChildren = FrameDeco.GetAllChildren();
        for(UWidget Child : FrameChildren)
        {
            UImage ImgChild = Cast<UImage>(Child);
            UTextBlock TextChild = Cast<UTextBlock>(Child);
            UPanelWidget PanelChild = Cast<UPanelWidget>(Child);
            if(ImgChild != nullptr)
                ImgChild.SetColorAndOpacity(TargetColor.SpecifiedColor);
            else if(TextChild != nullptr)
                TextChild.SetColorAndOpacity(TargetColor);
            else if(PanelChild != nullptr)
            {
                TArray<UWidget> GrandChildren = PanelChild.GetAllChildren();
                for(UWidget GChild : GrandChildren)
                {
                    UImage ImgGChild = Cast<UImage>(GChild);
                    UTextBlock TextGChild = Cast<UTextBlock>(GChild);
                    if(ImgChild != nullptr)
                        ImgChild.SetColorAndOpacity(TargetColor.SpecifiedColor);
                    else if(TextGChild != nullptr)
                        TextGChild.SetColorAndOpacity(TargetColor);
                }
            }
        }

        TArray<UWidget> HoxChildren = HBoxTitle.GetAllChildren();
        for(UWidget Child : HoxChildren)
        {
            UImage ImgChild = Cast<UImage>(Child);
            UTextBlock TextChild = Cast<UTextBlock>(Child);
            UPanelWidget PanelChild = Cast<UPanelWidget>(Child);
            if(ImgChild != nullptr)
                ImgChild.SetColorAndOpacity(TargetColor.SpecifiedColor);
            else if(TextChild != nullptr)
                TextChild.SetColorAndOpacity(TargetColor);
            else if(PanelChild != nullptr)
            {
                TArray<UWidget> GrandChildren = PanelChild.GetAllChildren();
                for(UWidget GChild : GrandChildren)
                {
                    UImage ImgGChild = Cast<UImage>(GChild);
                    UTextBlock TextGChild = Cast<UTextBlock>(GChild);
                    if(ImgChild != nullptr)
                        ImgChild.SetColorAndOpacity(TargetColor.SpecifiedColor);
                    else if(TextGChild != nullptr)
                        TextGChild.SetColorAndOpacity(TargetColor);
                }
            }
        }
    }
}