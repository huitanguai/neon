class UNeonAIInvasionEvent : UNeonGameplayEvent_AIInvasion
{
    UFUNCTION(BlueprintOverride)
    void OnEventAddedOnClient()
    {
        Log(" UNeonAIInvasionEvent OnEventAddedOnClient");
        bIsActive = true;
        // 小地图显示
        SetMapInvasionEventState(true);
        ShowInvasionTipsWidget();

        UNeonAIDeliverySettings::Get().InvasionEventConfig.LoadAsync(FOnSoftObjectLoaded(this, n"OnInvasionEventConfigLoaded"));//#69789 【刷怪】入侵事件 - 提供音频接口
    }

    UFUNCTION(BlueprintOverride)
    void OnEventRemovedOnClient()
    {
        Log(" UNeonAIInvasionEvent OnEventRemovedOnClient");
        // 小地图显示
        SetMapInvasionEventState(false);
        HideInvasionTipsWidget();
        bIsActive = false;

        if(PlayInvasionEventID != 0)//#69789 【刷怪】入侵事件 - 提供音频接口
        {// 停止入侵音效
            UNeonAIDeliverySettings::Get().InvasionEventConfig.LoadAsync(FOnSoftObjectLoaded(this, n"OnInvasionEventConfigLoaded"));
        }
    }

    UFUNCTION(BlueprintOverride)
    void TickEvent(float InDeltaTime)
    {
        if (GetWorld() != nullptr && GetWorld().GetNetMode() == ENetMode::NM_Client)
        {
            TickEventOnClient(InDeltaTime);
        }
    }

    void TickEventOnClient(float InDeltaTime)
    {
        if (ViewUtil::IsShowWnd(GameMainWndName::TaskTips3))
        {
            HideInvasionTipsWidget(true);
        }
        else
        {
            ShowInvasionTipsWidget();
        }
    }

    bool ShouldShowInvasionTipsUI()
    {
        if (ViewUtil::IsShowWnd(GameMainWndName::Task_FinishCountUI) || ViewUtil::IsShowWnd(GameMainWndName::BagSettlement))
        {
            return false;
        }

        if (!bIsActive || bIsShowInvasionTipsUI)
        {
            return false;
        }

        return true;
    }

    UFUNCTION()
    void ShowInvasionTipsWidget()
    {
        //Log("ShowInvasionTipsWidget");
        if (!ShouldShowInvasionTipsUI())
        {
            return;
        }

        FOnFinishAsyncCreateAndShowGameMainWnd BackCreate;
        BackCreate.BindUFunction(this, n"OnInvasionTipsWndCreated");
        ViewUtil::ShowWndBack(GameMainWndName::AIInvasionEvent, BackCreate);
    }

    UFUNCTION()
    void OnInvasionTipsWndCreated(UWndBase NewWndObject)
    {
        UTaskTips3 Tips = Cast<UTaskTips3>(NewWndObject);
        if (IsValid(Tips))
        {
            ShowInvasionTipsUI_1(Tips);
        }
    }

    void HideInvasionTipsWidget(bool bHideImediately = false)
    {
        Log(f"HideInvasionTipsWidget bHideImediately: {bHideImediately}");
        if (IsValid(CachedTipsWnd.Get()))
        {
            UTaskTips3 Tips = CachedTipsWnd.Get();
            Tips.UMGWidget.StopAnimation(Tips.AnimInStart);
            //Tips.StopAnimation(Tips.AnimLoop);

            if (bHideImediately)
            {
                DestroyTipsWidget();
            }
            else
            {
                Tips.PlayUIAnimation(n"AnimInOut", 1, EUMGSequencePlayMode::Forward);
                /// Tips.PlayAnimation(Tips.AnimInOut, 0, 1, EUMGSequencePlayMode::Forward, 1);
                DestroyTipsWidget_TimerHandle = System::SetTimer(this, "DestroyTipsWidget", 1.f, false);
            }
        }
    }

    void ShowInvasionTipsUI_1(UTaskTips3 Tips)
    {
        if (IsValid(Tips))
        {
            FText InvasionText = NeonL10N::GetCodeText("Monster_Event_Invasion");
            FText MonsterRaceName = NeonL10N::GetCodeText("Monster_Event_Invasion_MB");
            FText FullText = FText::Format(InvasionText, MonsterRaceName);
            Tips.TxtTitle.SetText(FullText);
            FSlateColor SlateColor;
            SlateColor.SpecifiedColor = FLinearColor(0.565, 0.072, 0.072, 1);
            Tips.ChangeTipColor(SlateColor);
            Tips.PlayUIAnimation(n"AnimInStart", 1, EUMGSequencePlayMode::Forward);
            // Tips.PlayAnimation(Tips.AnimInStart, 0, 1, EUMGSequencePlayMode::Forward, 1);
            ShowInvasionTipsUI_2_TimerHandle = System::SetTimer(this, "ShowInvasionTipsUI_2", 2.f, false);
            CachedTipsWnd = Tips;
            bIsShowInvasionTipsUI = true;
        }
    }

    UFUNCTION()
    void ShowInvasionTipsUI_2()
    {
        if (!ViewUtil::IsShowWnd(GameMainWndName::AIInvasionEvent))
        {
            return;
        }

        UTaskTips3 Tips = CachedTipsWnd.Get();
        if (!IsValid(Tips))
        {
            Tips = Cast<UTaskTips3>(ViewUtil::GetWndBaseByWndName(GameMainWndName::AIInvasionEvent));
        }
        if (IsValid(Tips))
        {
            Tips.PlayUIAnimation(n"AnimLoop", 0, EUMGSequencePlayMode::Forward);
            // Tips.PlayAnimation(Tips.AnimLoop, 0, 0, EUMGSequencePlayMode::Forward, 1);
        }
    }

    // 影响小地图入侵事件状态
    void SetMapInvasionEventState(bool bShow)
    {
        if (ViewUtil::IsShowWnd(GameMainWndName::TaskPanel))
        {
            UTaskPanelWnd TaskPanelWnd = Cast<UTaskPanelWnd>(ViewUtil::GetWndBaseByWndName(GameMainWndName::TaskPanel));
            if(TaskPanelWnd != nullptr)
            {
                if (IsValid(TaskPanelWnd.TaskPanelWidget))
                {
                    TaskPanelWnd.TaskPanelWidget.WBP_Map_MiniMap.UpdateInvasionEventState(bShow);
                }
            }
        }
    }

    UFUNCTION()
    void DestroyTipsWidget()
    {
        if (IsValid(CachedTipsWnd.Get()))
        {
            System::ClearAndInvalidateTimerHandle(ShowInvasionTipsUI_2_TimerHandle);
            System::ClearAndInvalidateTimerHandle(DestroyTipsWidget_TimerHandle);
            System::ClearAndInvalidateTimerHandle(TestTimerHandle);

            ViewUtil::HideWnd(GameMainWndName::AIInvasionEvent);
            CachedTipsWnd = nullptr;
        }
        bIsShowInvasionTipsUI = false;
    }

    int32 PlayInvasionEventID = 0;
    UFUNCTION()
	private void OnPlayInvasionEventoaded(UObject LoadedObject)
	{
		UAkAudioEvent AudioEvent = Cast<UAkAudioEvent>(LoadedObject);
		if (AudioEvent == nullptr)
			return;
        PlayInvasionEventID = AkGameplay::PostEvent(AudioEvent, nullptr, 0);
    }

    UFUNCTION()
	private void OnStopInvasionEventoaded(UObject LoadedObject)
	{
		UAkAudioEvent AudioEvent = Cast<UAkAudioEvent>(LoadedObject);
		if (AudioEvent == nullptr)
			return;
        AkGameplay::PostEvent(AudioEvent, nullptr, 0);
        PlayInvasionEventID = 0;
    }

	UFUNCTION()
	private void OnInvasionEventConfigLoaded(UObject LoadedObject)
	{
        UNeonAIInvasionEventConfigAsset InvasionEventConfig = Cast<UNeonAIInvasionEventConfigAsset>(LoadedObject);
        if (InvasionEventConfig == nullptr)
            return;
        if(PlayInvasionEventID == 0)
        {// 播放入侵音效    
            if (InvasionEventConfig.PlayInvasionEvent.IsNull())
                return;
            InvasionEventConfig.PlayInvasionEvent.LoadAsync(FOnSoftObjectLoaded(this, n"OnPlayInvasionEventoaded"));
        }
        else
        {
            if (InvasionEventConfig.StopInvasionEvent.IsNull())
                return;
            InvasionEventConfig.StopInvasionEvent.LoadAsync(FOnSoftObjectLoaded(this, n"OnStopInvasionEventoaded"));
            PlayInvasionEventID = 0;
        }
    }

    TWeakObjectPtr<UTaskTips3> CachedTipsWnd;

    FTimerHandle ShowInvasionTipsUI_2_TimerHandle;

    FTimerHandle DestroyTipsWidget_TimerHandle;

    // 测试使用
    FTimerHandle TestTimerHandle;

    TWeakObjectPtr<UTaskpanel> CachedTaskpanel;

    bool bIsActive = false;

    bool bIsShowInvasionTipsUI = false;
}