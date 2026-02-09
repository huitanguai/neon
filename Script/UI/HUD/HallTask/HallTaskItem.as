UCLASS()
class UHallTaskItem:UUserWidget
{
    int32 Index;
    UTaskData TaskData;
    TArray<FGameplayMessageListenerHandle> HandleList;

    UPROPERTY(BindWidget)
    UCommonTextBlock TxtTitle;

    UPROPERTY(BindWidget)
    UCommonActivatableWidgetSwitcher SwitchStage;

    UPROPERTY(BindWidget)
    UImage ImgNorHover;

    UPROPERTY(BindWidget)
    UImage ImgComHover;

    UPROPERTY(BindWidget)
    UImage Rect;

    UPROPERTY(BindWidget)
    UButton BtnTask;

    UPROPERTY(BindWidget)
    UCanvasPanel VX_FrameClickd;

    UPROPERTY(BindWidget)
    UCanvasPanel FrameReceive;


    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimHover;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimClickd;

    UHallTaskDetailTip HallTaskDetailTip;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        //HandleList.Add(UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_HallTask_TaskReward,this,n"HallTaskReward",FHallTaskMsg()));
        HandleList.Add(UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_HallTask_TaskFinish,this,n"HallTaskFinish",FHallTaskMsg()));
        BtnTask.OnPressed.AddUFunction(this,n"GetTaskAward");
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        UGameplayMessageSubsystem GPMSubSystem = UGameplayMessageSubsystem::Get();
        if(IsValid(GPMSubSystem))
        {
            for(auto KeyValue : HandleList)
            {
                UGameplayMessageSubsystem::Get().UnregisterListener(KeyValue);
            }
        }
        HandleList.Empty();
        BtnTask.OnPressed.Unbind(this,n"GetTaskAward");
    }

    UFUNCTION()
    void GetTaskAward()
    {
        if(TaskData.ServerData.TaskStatus == UProtoETaskStatus::Completed())
        {
            UTaskMgr::Get().SendTaskRewardReq(TaskData.TaskId);
        }
        PlayAnimation(AnimClickd);
    }

    UFUNCTION(BlueprintOverride)
    void OnMouseEnter(FGeometry InGeometry, FPointerEvent InMouseEvent)
    {
        ViewUtil::SetActive(ImgNorHover,true);
        ViewUtil::SetActive(ImgComHover,true);

        if(BagUtil::TouchInWidget(Rect,InMouseEvent))
        {
            CreateHallTaskDetailTip();
        }

        ShowTitleColor(true);
        PlayAnimation(AnimHover);

    }

    void ShowTitleColor(bool bMouseEnter)
    {
        if(TaskData.ServerData.TaskStatus == UProtoETaskStatus::Completed())
        {
            // 完成
            if(bMouseEnter)
            {
                TxtTitle.SetColorAndOpacity(FSlateColor(FColor::FromHex("#FFFFFFFF")));
            }else
            {
                TxtTitle.SetColorAndOpacity(FSlateColor(FColor::FromHex("#040507FF")));
            }
            
        }else
        {
            // 进行中
            if(bMouseEnter)
            {
                TxtTitle.SetColorAndOpacity(FSlateColor(FColor::FromHex("#040507FF")));
            }else
            {
                TxtTitle.SetColorAndOpacity(FSlateColor(FColor::FromHex("#040507FF")));
            }
            
        }
    }

    void CreateHallTaskDetailTip()
    {
        auto WndMgr = UNeonClientSysMgr::Get().GameMainWndMgr;
        auto CreatedWndData = WndMgr.GetOrCreateWndData(n"HallTaskDetailTip");
        auto WndData = Cast<UHallTaskDetailTipWndData>(CreatedWndData);
        WndData.TaskData = TaskData;

        FOnFinishAsyncCreateAndShowGameMainWnd BackCreate;
        BackCreate.BindUFunction(this,n"BackHallTaskDetailTip");
        ViewUtil::ShowWndBack(n"HallTaskDetailTip",BackCreate);
    }

    UFUNCTION()
    void BackHallTaskDetailTip(UWndBase NewWndObject)
    {
        HallTaskDetailTip = Cast<UHallTaskDetailTip>(NewWndObject);
    }

    UFUNCTION(BlueprintOverride)
    void OnMouseLeave(FPointerEvent InMouseEvent)
    {
        ViewUtil::SetActive(ImgNorHover,false);
        ViewUtil::SetActive(ImgComHover,false);
        ViewUtil::SetActive(VX_FrameClickd,false);
        HideHallTaskDetailTip();
        ShowTitleColor(false);
        PlayAnimation(AnimHover,1,1,EUMGSequencePlayMode::Reverse);
        
    }

    UFUNCTION(BlueprintOverride)
    FEventReply OnMouseMove(FGeometry InGeometry, FPointerEvent InMouseEvent)
    {
        FEventReply BackData;
        if(BagUtil::TouchInWidget(Rect,InMouseEvent))
        {
            if(HallTaskDetailTip != nullptr)
            {
                FVector2D CurPosition = BagUtil::GetViewportPosition(InGeometry,InMouseEvent);
                FVector2D NewPosition = FVector2D(CurPosition.X + 50,CurPosition.Y);
                HallTaskDetailTip.SetPosition(NewPosition);
            }else
            {
                CreateHallTaskDetailTip();
            }
        }else
        {
            HideHallTaskDetailTip();
        }

        if(BagUtil::TouchInWidget(FrameReceive,InMouseEvent))
        {
            ViewUtil::SetActive(VX_FrameClickd,true);
        }else
        {
            ViewUtil::SetActive(VX_FrameClickd,false);
        }
        
        return BackData;
    }

    void SetData(int32 M_Index ,UTaskData M_TaskData)
    {
        Index = M_Index;
        TaskData = M_TaskData;
        TxtTitle.SetText(TaskData.GetTaskName());
        ViewUtil::SetActive(ImgNorHover,false);
        ViewUtil::SetActive(ImgComHover,false);
        ShowAwardClip();
        ShowTitleColor(false);
    }

    void ShowAwardClip()
    {
        if(TaskData.ServerData.TaskStatus == UProtoETaskStatus::Completed())
        {
            // // 完成
            SwitchStage.SetActiveWidgetIndex(1);
            ViewUtil::SetActive(VX_FrameClickd,false);

        }else if(TaskData.ServerData.TaskStatus == UProtoETaskStatus::Rewarded())
        {
            //已领
        }else
        {
            // 进行中
            SwitchStage.SetActiveWidgetIndex(0);
        }
    }


    // UFUNCTION()
    // void HallTaskReward(FGameplayTag GameTag, FHallTaskMsg Msg)
    // {
    //     ShowAwardClip();
    // }

    UFUNCTION()
    void HallTaskFinish(FGameplayTag GameTag, FHallTaskMsg Msg)
    {
        ShowAwardClip();
    }

    void HideHallTaskDetailTip()
    {
        ViewUtil::HideWnd(n"HallTaskDetailTip");
        HallTaskDetailTip = nullptr;
    }


}