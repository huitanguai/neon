const int32 INDEX_NONE = -1;
const int32 MAX_TIPS_SLOTS = 3;

class UNeonCommonTipsPanel_Lv3 : UWndBase
{
    private UNeonCommonTxtTips_Lv3 WBPTxtTips01;
    private UNeonCommonTxtTips_Lv3 WBPTxtTips02;
    private UNeonCommonTxtTips_Lv3 WBPTxtTips03;

    // 插槽数据
    private TArray<UNeonCommonTxtTips_Lv3> TipsWidgetArray;

    // 计时器句柄
    private TArray<FTimerHandle> TimerHandles;

    // 延迟队列与状态
    private TArray<FText> PendingTipsQueue;

    // 显示时长
    private float TipsDuration = 0;

    // 上浮时长
    private float TipsMoveUpDuration = 0;

    private bool bFirstShow = false;

    private const FName _TickTag_MoveTipsUp = n"MoveTipsUp";

    UFUNCTION(BlueprintOverride)
    private void OnCreated()
    {
        UUMGExtUserWidget WBPTxtTips01Wigdet = Cast<UUMGExtUserWidget>(UMGWidget.FindChildWidget(n"WBPTxtTips01"));
        if(WBPTxtTips01Wigdet != nullptr)
        {
            WBPTxtTips01 = Cast<UNeonCommonTxtTips_Lv3>(UNeonClientSysMgr::Get().UIMgr.CreateWndFromChildUserWidget(UNeonCommonTxtTips_Lv3.Get(), WBPTxtTips01Wigdet));
        }
        UUMGExtUserWidget WBPTxtTips02Wigdet = Cast<UUMGExtUserWidget>(UMGWidget.FindChildWidget(n"WBPTxtTips02"));
        if(WBPTxtTips02Wigdet != nullptr)
        {
            WBPTxtTips02 = Cast<UNeonCommonTxtTips_Lv3>(UNeonClientSysMgr::Get().UIMgr.CreateWndFromChildUserWidget(UNeonCommonTxtTips_Lv3.Get(), WBPTxtTips02Wigdet));
        }
        UUMGExtUserWidget WBPTxtTips03Wigdet = Cast<UUMGExtUserWidget>(UMGWidget.FindChildWidget(n"WBPTxtTips03"));
        if(WBPTxtTips03Wigdet != nullptr)
        {
            WBPTxtTips03 = Cast<UNeonCommonTxtTips_Lv3>(UNeonClientSysMgr::Get().UIMgr.CreateWndFromChildUserWidget(UNeonCommonTxtTips_Lv3.Get(), WBPTxtTips03Wigdet));
        }

        // auto ItemWnd1 = UNeonClientSysMgr::Get().UIMgr.CreateWndFromChildUserWidget(this, WBPTxtTips01);

        // 初始化插槽数据
        TipsWidgetArray.SetNum(MAX_TIPS_SLOTS);
        TipsWidgetArray[0] = WBPTxtTips01;
        TipsWidgetArray[1] = WBPTxtTips02;
        TipsWidgetArray[2] = WBPTxtTips03;
        TimerHandles.SetNum(MAX_TIPS_SLOTS);

        for (auto& TipsWidget : TipsWidgetArray)
        {
            if(TipsWidget != nullptr)
            {
                TipsWidget.Hide();
            }
        }

        // 获取动画时长作为显示时长
        TipsDuration = WBPTxtTips01.AnimFadeinout.GetEndTime();
        TipsMoveUpDuration = WBPTxtTips01.GetMaxTipsMoveUpDuration();
            
        SetDefaultShowVisibility(ESlateVisibility::HitTestInvisible); // 此界面不可交互
        SetCanAutoActivateWidgetOnWndShow(false);
    }

    UFUNCTION()
	private void _OnTickToMoveTipsUp(float32 DeltaSec)
	{
        TryShowNextTips();
	}

    UFUNCTION(BlueprintOverride)
    private void OnShow()
    {
        if(!bFirstShow){
            bFirstShow = true;

            auto ThisWndData = Cast<UCommonTipWndData>(WndData);
            if(ThisWndData != nullptr)
            {
                ShowTips(ThisWndData.CommonTipText);
            }
            else
            {
                Error(f"窗口对象:{WndLogTag}没有绑定数据对象");
            }
        }

        auto TickMgr = GetOrCreateTickContainer();
		TickMgr.UnRegisterTick(_TickTag_MoveTipsUp);
		TickMgr.RegisterTick(_TickTag_MoveTipsUp, TipsMoveUpDuration, FOnCommonTickFired(this, n"_OnTickToMoveTipsUp"));
    }

    UFUNCTION(BlueprintOverride)
    private void OnHide()
    {
        for(auto& TimerHandle : TimerHandles)
        {
            System::ClearAndInvalidateTimerHandle(TimerHandle);
        }

        PendingTipsQueue.Reset();
        GetOrCreateTickContainer().UnRegisterTick(_TickTag_MoveTipsUp);
    }

    // 当前是否已有Tips在显示
    private bool HasAnyVisibleTips()
    {
        for (auto& TipsWidget : TipsWidgetArray)
        {
            if (TipsWidget != nullptr && TipsWidget.IsShow())
            {
                return true;
            }
        }
        return false;
    }

    private UNeonCommonTxtTips_Lv3 FindAvailableSlot()
    {
        for(auto& TipsWidget : TipsWidgetArray)
        {
            if(TipsWidget != nullptr && !TipsWidget.IsShow())
            {
                return TipsWidget;
            }
        }
        return nullptr;
    }  

    void ShowTips(const FText& TipsText)
    {
        PendingTipsQueue.Add(TipsText);
        if (FindAvailableSlot() != nullptr)
        {
            TryShowNextTips();
        }
    }

    private void TryShowNextTips()
    {
        if(PendingTipsQueue.Num() <= 0)
        {
            return;
        }

        FText NextText = PendingTipsQueue[0];
        if(ShowTipsNow(NextText))
        {
            PendingTipsQueue.RemoveAt(0);
        }
    }

    private bool ShowTipsNow(const FText& TipsText)
    {
        // 先让所有可见的 Tips 上移
        for(auto& TipsWidget : TipsWidgetArray)
        {
            if(TipsWidget != nullptr && TipsWidget.IsShow())
            {
                TipsWidget.PlayMoveUpAnimation();
            }
        }

        // 找到第一个可用插槽并显示
        auto AvailableSlot = FindAvailableSlot();
        if(AvailableSlot != nullptr)
        {
            StartAutoHideTimer(AvailableSlot);
            AvailableSlot.Show();
            AvailableSlot.SetTipsText(TipsText);
            return true;
        }

        return false;
    }

    private void StartAutoHideTimer(UNeonCommonTxtTips_Lv3 TipsWidget)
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
            TipsWidget.Hide();
        }

        if (PendingTipsQueue.Num() > 0)
        {
            TryShowNextTips();
        }
        else if (!HasAnyVisibleTips())
        {
            Hide();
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