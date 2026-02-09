class UNeonLargeMapUserWidget__BranchTask : UNeonLargeMapUserWidgetIconBase
{
    default IconScale = 0.8f;

    UPROPERTY(BindWidget)
    UButton BtnSelect;

    UPROPERTY(BindWidget)
    UImage ImgMissionIcon;

    UPROPERTY(BindWidget)
    UImage Img_Quality;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimComplete;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimRadar;

    UPROPERTY()
    TSubclassOf<UNeonLargeMapUserWidget_TaskInfo> TaskInfoClass;

    UNeonLargeMapUserWidget_TaskInfo TaskInfoUI;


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

        FWidgetAnimationDynamicEvent AnimCompleteDelegate;
        AnimCompleteDelegate.BindUFunction(this,n"OnAnimCompleteFinished");
        BindToAnimationFinished(AnimComplete,AnimCompleteDelegate);

        FWidgetAnimationDynamicEvent AnimRadarDelegate;
        AnimRadarDelegate.BindUFunction(this,n"OnAnimRadarFinished");
        BindToAnimationFinished(AnimRadar,AnimRadarDelegate);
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
        //擦除对应的红区
        UGameplayMessageSubsystem SubSystem = UGameplayMessageSubsystem::Get();
        if(SubSystem != nullptr)
        {
            FNeonMapRedZoneData Data;
            Data.TaskGuid = TaskGuid;
            SubSystem.BroadcastMessage(GameplayTags::Event_Map_RedZone_Erase,Data);
        }
    }

    UFUNCTION()
    void OnAnimRadarFinished()
    {
        UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"Large Map AnimRadarFinished  TaskID: " + TaskInfo.TaskId + " Task Name: " + TaskInfo.Name);
        //显示对应的红区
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
            UE_LOG(n"LogNeonMap",ELogVerbosity::Warning," LargeMap TaskData is null , cannot show task info.");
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

            if(LargeMapWnd.IsValid_())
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
                UE_LOG(n"LogNeonMap",ELogVerbosity::Warning,"UNeonLargeMapUserWidget__BranchTask LargeMapWnd is null , cannot show task info.");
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
            UE_LOG(n"LogNeonMap",ELogVerbosity::Warning,"UNeonLargeMapUserWidget__BranchTask LargeMapWnd is null , cannot Broadcast Hovered Event.");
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
            UE_LOG(n"LogNeonMap",ELogVerbosity::Warning,"UNeonLargeMapUserWidget__BranchTask LargeMapWnd is null , cannot Broadcast UnHovered Event.");
        }
    }

    UFUNCTION(BlueprintOverride)
    void UpdataTaskIcon()
    {
        SetImgBrush(TaskInfo.TaskIcon);
        SetCornerColor(TaskInfo.AwardColor);

        bool bTaskScanedByRadar = false;

        UNeonMapSubsystem MapSubsystem = UNeonMapSubsystem::Get();
        auto MapComponent = MapSubsystem.GetMapComponent();


        //判断当前POI是否被雷达扫描探测
        if(MapComponent == nullptr) return;
        auto ScanedInfos = MapComponent.ScanedInfoCache;

        //当前不存在被雷达扫描过的POI
        if (ScanedInfos.IsEmpty())
        {
            bTaskScanedByRadar = false;
        }
        else
        {
            for(auto Info : ScanedInfos)
            {
                if(Info.POIStatusMap.Contains(TaskGuid))
                {
                    bTaskScanedByRadar = true;
                }
            }
        }

        //如果当前POI是被雷达扫描出来的,当前不绘制红区
        if(bTaskScanedByRadar) return;

        UGameplayMessageSubsystem SubSystem = UGameplayMessageSubsystem::Get();
        if(SubSystem != nullptr)
        {
            FNeonMapRedZoneData Data;
            Data.TaskGuid = TaskGuid;
            SubSystem.BroadcastMessage(GameplayTags::Event_Map_RedZone_Draw,Data);
        }

    }

    private void SetImgBrush(UTexture2D Img)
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
    private void SetCornerColor(FLinearColor IconColor)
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
    private void RetrySetCornerColor()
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
            PlayAnimation(AnimComplete, 0.f, 1, EUMGSequencePlayMode::Forward, 1.f, false);
            SetTaskFinished(true);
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
            PlayAnimation(AnimComplete, 0.f, 1, EUMGSequencePlayMode::Forward, 1.f, false);
            SetTaskFinished(true);
            UE_LOG(n"LogNeonMap",ELogVerbosity::Log," LargeMap Play Complete Anim." + "TaskID: " + TaskInfo.TaskId + " TaskName: " + TaskInfo.Name);
        }
        else
        {
           System::SetTimerByName(this, n"RetryPlayCompleteAnim", 0.1f, false);
        }
    }

    UFUNCTION(BlueprintOverride)
    void PlayScanedAnim()
    {
        if(IsValid(AnimRadar))
        {
            PlayAnimation(AnimRadar, 0.f, 1, EUMGSequencePlayMode::Forward, 1.f, false);
            UE_LOG(n"LogNeonMap",ELogVerbosity::Log," LargeMap Play Radar Anim." + "TaskID: " + TaskInfo.TaskId + " TaskName: " + TaskInfo.Name);
        }
        else
        {
            System::SetTimerByName(this, n"PlayScanedAnim", 0.1f, false);
        }
    }
}
