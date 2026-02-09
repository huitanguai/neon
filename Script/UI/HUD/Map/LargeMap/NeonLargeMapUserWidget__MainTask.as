class UNeonLargeMapUserWidget__MainTask : UNeonLargeMapUserWidgetIconBase
{

    UPROPERTY(BindWidget)
    UButton BtnSelect;

    UPROPERTY(BindWidget)
    UImage ImgMissionIcon;

    UPROPERTY(BindWidget)
    UImage Img_Quality;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimStart;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimFront;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimComplete;

    UPROPERTY()
    TSubclassOf<UNeonLargeMapUserWidget_TaskInfo> TaskInfoClass;

    UNeonLargeMapUserWidget_TaskInfo TaskInfoUI;

    FWidgetAnimationDynamicEvent AnimCompleteDelegate;

    FWidgetAnimationDynamicEvent AnimStartDelegate;

    bool bStartAnimFinished = false;

    bool bStartAnimStarted = false;

    bool bLockAnimPlayed = false;

    FLinearColor TempImgColor;
    FLinearColor TempCornerColor;
    UTexture2D  TempImgTex;
    FTimerHandle ImgBrushHandle;
    FTimerHandle ImgColorHandle;


    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        Super::Construct();
        BtnSelect.OnHovered.AddUFunction(this,n"OnBtnSelectHovered");
        BtnSelect.OnUnhovered.AddUFunction(this,n"OnBtnSelectUnhovered");
        
        AnimCompleteDelegate.BindUFunction(this,n"OnAnimCompleteFinished");
        BindToAnimationFinished(AnimComplete,AnimCompleteDelegate);

        AnimStartDelegate.BindUFunction(this,n"OnAnimStartFinished");
        BindToAnimationFinished(AnimStart,AnimStartDelegate);

    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        System::ClearAndInvalidateTimerHandle(ImgBrushHandle);
        System::ClearAndInvalidateTimerHandle(ImgColorHandle);
    }

    UFUNCTION()
    void OnAnimCompleteFinished()
    {
        UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"Large Map AnimCompleteFinished  TaskID: " + TaskInfo.TaskId + " Task Name: " + TaskInfo.Name);
        SetCompleteAnimFinished(true);
        UGameplayMessageSubsystem SubSystem = UGameplayMessageSubsystem::Get();
        if(SubSystem != nullptr)
        {
            FNeonMapRedZoneData Data;
            Data.TaskGuid = TaskGuid;
            SubSystem.BroadcastMessage(GameplayTags::Event_Map_RedZone_Erase,Data);
        }
    }

    UFUNCTION()
    void OnAnimStartFinished()
    {
        UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"Large Map AnimStartFinished  TaskID: " + TaskInfo.TaskId + " Task Name: " + TaskInfo.Name);
        bStartAnimFinished = true;
        UGameplayMessageSubsystem SubSystem = UGameplayMessageSubsystem::Get();
        if(SubSystem != nullptr)
        {
            FNeonMapRedZoneData Data;
            Data.TaskGuid = TaskGuid;
            SubSystem.BroadcastMessage(GameplayTags::Event_Map_RedZone_Draw,Data);
        }
    }

    UFUNCTION()
    void OnBtnSelectHovered()
    {
        UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"LargeMap Hover BtnSelect");
        if(!TaskInfo.IsValid())
        {
            UE_LOG(n"LogNeonMap",ELogVerbosity::Warning," LargeMap TaskInfo is null , cannot show task info.");
            return;
        }

        if(GetTaskFinished())
        {
            UE_LOG(n"LogNeonMap",ELogVerbosity::Log," LargeMap Task is finished, cannot show task info.");
            return;
        }

        UE_LOG(n"LogNeonMap",ELogVerbosity::Log," TaskID: " + TaskInfo.TaskId + " TaskName: " + TaskInfo.Name + " TaskDesc: " + TaskInfo.TaskDesc +  " TaskDifficulty: " + TaskInfo.TaskDiff);
        if(TaskInfoUI == nullptr)
        {
            TaskInfoUI = Cast<UNeonLargeMapUserWidget_TaskInfo>(NewObject(this,TaskInfoClass));

            if(LargeMapWnd != nullptr)
            {
                LargeMapWnd.LargeMapWidget.Canvas_TaskInfo.AddChild(TaskInfoUI);

                UCanvasPanelSlot TaskInfoUISlot = WidgetLayout::SlotAsCanvasSlot(TaskInfoUI);
                TaskInfoUISlot.SetAnchors(FAnchors(0.5f,0.5f,0.5f,0.5f));
                TaskInfoUISlot.SetSize(FVector2D(816.f, 236.f));
                TaskInfoUISlot.SetAlignment(FVector2D(0.5f, 0.5f));
                TaskInfoUI.SetTaskInfo(TaskInfo); //当前控件已经存储数据，不需要再次查询
            }
            else
            {
                UE_LOG(n"LogNeonMap",ELogVerbosity::Warning,"UNeonLargeMapUserWidget__MainTask LargeMapWnd is null , cannot show task info.");
            }

            auto Transform = GetRenderTransform();
            UE_LOG(n"LogNeonMap",ELogVerbosity::Log," Transform.Translation: " + (Transform.Translation + FVector2D(458.f,75.f)));
            TaskInfoUI.SetRenderTranslation(Transform.Translation + FVector2D(458.f,75.f));
        }
        else
        {
            auto Transform = GetRenderTransform();
            UE_LOG(n"LogNeonMap",ELogVerbosity::Log," Transform.Translation: " + (Transform.Translation + FVector2D(458.f,75.f)));
            TaskInfoUI.SetRenderTranslation(Transform.Translation + FVector2D(458.f,75.f));
            ViewUtil::SetActive(TaskInfoUI,true);
        }

        TaskInfoUI.PlayOpenAnim();

        //广播Hover事件
        if(LargeMapWnd != nullptr)
        {
            LargeMapWnd.OnMapItemHoveredEvent.Broadcast(this);
        }
        else
        {
            UE_LOG(n"LogNeonMap",ELogVerbosity::Warning,"UNeonLargeMapUserWidget__MainTask LargeMapWnd is null , cannot Broadcast Hovered Event.");
        }
    }

    UFUNCTION()
    void OnBtnSelectUnhovered()
    {
        UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"LargeMap Unhover BtnSelect");
        if(GetTaskFinished())
        {
            return;
        }

        if (TaskInfoUI != nullptr)
        {
            TaskInfoUI.PlayCloseAnim();
        }

        //广播Hover事件
        if(LargeMapWnd != nullptr)
        {
            LargeMapWnd.OnMapItemUnHoveredEvent.Broadcast(this);
        }
        else
        {
            UE_LOG(n"LogNeonMap",ELogVerbosity::Warning,"UNeonLargeMapUserWidget__MainTask LargeMapWnd is null , cannot Broadcast UnHovered Event.");
        }
    }

    UFUNCTION(BlueprintOverride)
    void UpdataTaskIcon()
    {
        SetImgBrush(TaskInfo.TaskIcon);
        SetCornerColor(TaskInfo.AwardColor);
    }


    UFUNCTION()
    void SetImgBrush(UTexture2D Img)
    {
        if(IsValid(ImgMissionIcon))
        {
            ImgMissionIcon.SetBrushFromTexture(Img);
        }
        else
        {
            TempImgTex = Img;
            ImgBrushHandle = System::SetTimerByName(this, n"RetrySetImgBrush", 0.1f, false);
        }
    }

    
    UFUNCTION()
    void RetrySetImgBrush()
    {
        if(IsValid(ImgMissionIcon))
        {
            ImgMissionIcon.SetBrushFromTexture(TempImgTex);
        }
    }


    UFUNCTION()
    void SetImgColor(FLinearColor IconColor)
    {
        // if(IsValid(ImgMissionIcon))
        // {
        //     ImgMissionIcon.SetColorAndOpacity(IconColor);
        // }
        // else
        // {
        //     TempImgColor = IconColor;
        //     ImgBrushHandle = System::SetTimerByName(this, n"RetrySetImgColor", 0.1f, false);
        // }
    }


    UFUNCTION()
    void RetrySetImgColor()
    {
        if(IsValid(ImgMissionIcon))
        {
            ImgMissionIcon.SetColorAndOpacity(TempImgColor);
        }
    }

    UFUNCTION()
    void SetCornerColor(FLinearColor IconColor)
    {
        if(IsValid(Img_Quality))
        {
            Img_Quality.SetColorAndOpacity(IconColor);
        }
        else
        {
            TempCornerColor = IconColor;
            System::SetTimerByName(this, n"RetrySetCornerColor", 0.1f, false);
        }
    }


    UFUNCTION()
    void RetrySetCornerColor()
    {
        if(IsValid(Img_Quality))
        {
            Img_Quality.SetColorAndOpacity(TempCornerColor);
        }
    }

    UFUNCTION()
    void PlayCompleteAnim()
    {
        if(IsValid(AnimComplete))
        {
            SetTaskFinished(true);
            PlayAnimation(AnimComplete, 0.f, 1, EUMGSequencePlayMode::Forward, 1.f, false);
            UE_LOG(n"LogNeonMap",ELogVerbosity::Log," LargeMap Play Complete Anim." + "TaskID: " + TaskInfo.TaskId + " TaskName: " + TaskInfo.Name);
        }
        else
        {
            System::SetTimerByName(this, n"RetryPlayCompleteAnim", 0.1f, false);
        }
    }
    
    UFUNCTION()
    void RetryPlayCompleteAnim()
    {
        if(IsValid(AnimComplete))
        {
            SetTaskFinished(true);
            PlayAnimation(AnimComplete, 0.f, 1, EUMGSequencePlayMode::Forward, 1.f, false);
            UE_LOG(n"LogNeonMap",ELogVerbosity::Log," LargeMap Play Complete Anim." + "TaskID: " + TaskInfo.TaskId + " TaskName: " + TaskInfo.Name);
        }
        else
        {
           System::SetTimerByName(this, n"RetryPlayCompleteAnim", 0.1f, false);
        }
    }


    UFUNCTION()
    void PlayStartAnim()
    {
        if(IsValid(AnimStart))
        {
            bStartAnimStarted = true;
            PlayAnimation(AnimFront, 0.f, 1, EUMGSequencePlayMode::Reverse, 1.25f, false);
            PlayAnimation(AnimStart, 0.f, 1, EUMGSequencePlayMode::Forward, 1.f, false);
            UE_LOG(n"LogNeonMap",ELogVerbosity::Log," LargeMap Play Start Anim." + "TaskID: " + TaskInfo.TaskId + " TaskName: " + TaskInfo.Name);
        }
        else
        {
            System::SetTimerByName(this, n"RetryPlayStartAnim", 0.1f, false);
        }
    }
    
    UFUNCTION()
    void RetryPlayStartAnim()
    {
        if(IsValid(AnimStart))
        {
            bStartAnimStarted = true;
            PlayAnimation(AnimFront, 0.f, 1, EUMGSequencePlayMode::Reverse, 1.25f, false);
            PlayAnimation(AnimStart, 0.f, 1, EUMGSequencePlayMode::Forward, 1.f, false);
            UE_LOG(n"LogNeonMap",ELogVerbosity::Log," LargeMap Play Start Anim." + "TaskID: " + TaskInfo.TaskId + " TaskName: " + TaskInfo.Name);
        }
        else
        {
           System::SetTimerByName(this, n"RetryPlayStartAnim", 0.1f, false);
        }
    }

    UFUNCTION()
    void PlayAnimLock()
    {
        if(IsValid(AnimFront))
        {
            bLockAnimPlayed = true;
            PlayAnimation(AnimFront, 0.f, 1, EUMGSequencePlayMode::Forward, 1.25f, false);
            UE_LOG(n"LogNeonMap",ELogVerbosity::Log," LargeMap Play Start Anim." + "TaskID: " + TaskInfo.TaskId + " TaskName: " + TaskInfo.Name);
        }
        else
        {
           System::SetTimerByName(this, n"PlayAnimLock", 0.1f, false);
        }
    }
}