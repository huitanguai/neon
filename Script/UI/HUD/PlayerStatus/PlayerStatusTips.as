struct FPlayerStatusData
{
    UPROPERTY()
    FText PlayerName;
    UPROPERTY()
    FText PlayerStatus;

    FPlayerStatusData(FText InPlayerName, FText InPlayerStatus)
    {
        PlayerName = InPlayerName;
        PlayerStatus = InPlayerStatus;
    }
}

class UPlayerStatusTips : UUserWidget
{
    UPROPERTY(BindWidget)
    UPlayerStatusTipItem WBP_Tips_StatusTipsList_Item1;

    UPROPERTY(BindWidget)
    UPlayerStatusTipItem WBP_Tips_StatusTipsList_Item2;

    UPROPERTY(BindWidget)
    UPlayerStatusTipItem WBP_Tips_StatusTipsList_Item3;

    const int32 MAX_TIPS_SLOTS = 3;
    const int32 INDEX_NONE = -1;

    // 插槽数据
    private TArray<UPlayerStatusTipItem> TipsWidgetArray;

    // 计时器句柄
    private TArray<FTimerHandle> TimerHandles;

    // 延迟队列与状态
    private TArray<FPlayerStatusData> PendingTipsQueue;

    private float TipsDuration = 3.f;

    private const FName _TickTag_MoveTipsUp = n"MoveTipsUp"; 

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        // 初始化插槽数据
        TipsWidgetArray.SetNum(MAX_TIPS_SLOTS);
        TipsWidgetArray[0] = WBP_Tips_StatusTipsList_Item1;
        TipsWidgetArray[1] = WBP_Tips_StatusTipsList_Item2;
        TipsWidgetArray[2] = WBP_Tips_StatusTipsList_Item3;
        TimerHandles.SetNum(MAX_TIPS_SLOTS);

        for (auto& TipsWidget : TipsWidgetArray)
        {
            if(TipsWidget != nullptr)
            {
                ViewUtil::SetActive(TipsWidget, false);
            }
        }
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        for(auto& TimerHandle : TimerHandles)
        {
            System::ClearAndInvalidateTimerHandle(TimerHandle);
        }

        PendingTipsQueue.Reset();
    }

    UFUNCTION(BlueprintOverride)
    void Tick(FGeometry MyGeometry, float InDeltaTime)
    {
        // TryShowNextTips();
    }
    
    void SetData(FText PlayerName, FText PlayerStatus)
    {
        FPlayerStatusData StatusData = FPlayerStatusData(PlayerName, PlayerStatus);
        ShowTips(StatusData);
    }

    // 当前是否已有Tips在显示
    private bool HasAnyVisibleTips()
    {
        for (auto& TipsWidget : TipsWidgetArray)
        {
            if (TipsWidget != nullptr && ViewUtil::GetActive(TipsWidget))
            {
                return true;
            }
        }
        return false;
    }

    private UPlayerStatusTipItem FindAvailableSlot()
    {
        for(auto& TipsWidget : TipsWidgetArray)
        {
            if(TipsWidget != nullptr && !ViewUtil::GetActive(TipsWidget))
            {
                return TipsWidget;
            }
        }

        return nullptr;
    }

    private void ShowTips(FPlayerStatusData StatusData)
    {
        PendingTipsQueue.Add(StatusData);
        if(FindAvailableSlot() !=nullptr)
        {
            TryShowNextTips();
        }
    }

    private void TryShowNextTips()
    {
        if(PendingTipsQueue.Num() <= 0)
        {
            for (auto& TipsWidget : TipsWidgetArray)
            {
                if(TipsWidget != nullptr)
                {
                    ViewUtil::SetActive(TipsWidget, false);
                }
            }
            return;
        }

        FPlayerStatusData StatusData = PendingTipsQueue[0];
        if(ShowTipsNow(StatusData))
        {
            PendingTipsQueue.RemoveAt(0);
        }
    }

    private bool ShowTipsNow(FPlayerStatusData StatusData)
    {
       //TODO MoveUpAnim

        UPlayerStatusTipItem AvailableSlot = FindAvailableSlot();
        if(AvailableSlot != nullptr)
        {
            StartAutoHideTimer(AvailableSlot);
            ViewUtil::SetActive(AvailableSlot, true);
            int32 Index = TipsWidgetArray.FindIndex(AvailableSlot);
            Log(f"UPlayerStatusTips Index:{Index} Show");
            AvailableSlot.SetData(StatusData.PlayerName, StatusData.PlayerStatus);
            return true;
        }

        return false;
    } 

    private void StartAutoHideTimer(UPlayerStatusTipItem TipsWidget)
    {
        if(TipsWidget == nullptr)
        {
            return;
        }

        int32 Index = TipsWidgetArray.FindIndex(TipsWidget);
        if(Index != INDEX_NONE)
        {
            System::ClearAndInvalidateTimerHandle(TimerHandles[Index]);
            FName FunctionName = FName(f"_TimeToHideTips0{Index}");
            TimerHandles[Index] = System::SetTimerByName(this, FunctionName, TipsDuration, false);
        }
    }

    private void HideTipByIndex(int32 Index)
    {
        if (Index < 0 || Index >= TipsWidgetArray.Num())
        {
            return;
        }

        auto TipsWidget = TipsWidgetArray[Index];
        if (TipsWidget != nullptr)
        {
            ViewUtil::SetActive(TipsWidget,false);
        }

        if (PendingTipsQueue.Num() > 0)
        {
            TryShowNextTips();
        }
        else if (!HasAnyVisibleTips())
        {
            SetVisibility(ESlateVisibility::Collapsed);
            for(auto& TimerHandle : TimerHandles)
            {
                System::ClearAndInvalidateTimerHandle(TimerHandle);
            }
            PendingTipsQueue.Empty();
        }
    }

    UFUNCTION()
    private void _TimeToHideTips00()
    {
        HideTipByIndex(0);
    }

    UFUNCTION()
    private void _TimeToHideTips01()
    {
        HideTipByIndex(1);
    }

    UFUNCTION()
    private void _TimeToHideTips02()
    {
        HideTipByIndex(2);
    }
}