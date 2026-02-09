enum ELockingFrameState
{
    Inactive,
    Active,
    OutroPlaying
};

// 不会跟随角色移动的UI
class UFrame : UUserWidget
{
    // Need Initialization
    AActor Target;
    EScanType ScanType;
    UScanWidgetManagerComponent_AS Manager;
    ELockingFrameState LockState = ELockingFrameState::Inactive;
    FGameplayMessageListenerHandle GameOverHandle;
    
    // Widget是否跟随Socket，否则跟随Center
    bool bIsUseSocket = true;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        if (IsValid(UGameplayMessageSubsystem::Get()))
        {
            GameOverHandle = UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_Task_TaskOver, this, n"HandleGameOverEvent", FTaskOverMsg());
        }
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        if (IsValid(Manager))
        {
            Manager.OnTargetRemoved.UnbindObject(this);
        }

        UGameplayMessageSubsystem::Get().UnregisterListener(GameOverHandle);
    }

    // By default visible
    UFUNCTION(BlueprintEvent)
    void InitWithTargetActor(AActor TargetActor, UScanWidgetManagerComponent_AS InManager, EScanType InScanType, bool bUseSocket, bool bIsNormalScanActive)
    {
        if (IsValid(TargetActor))
        {
            Target = TargetActor;
        }

        if (IsValid(InManager))
        {
            Manager = InManager;
            InManager.OnTargetRemoved.AddUFunction(this, n"HandleTargetRemoved");
        }

        ActivateLock();
    }
    
    void ActivateLock()
    {
        if (LockState == ELockingFrameState::Inactive)
        {
            // if (!bIsUseSocket)
            // {  
            //     Print("Activate white lock");
            // }
            LockState = ELockingFrameState::Active;
            PlayIntro();
        }
    }

    // **************** Callback ****************//
    UFUNCTION()
    void HandleTargetRemoved(AActor RemovedActor, EScanType InScanType, bool bIsTargetScanned)
    {
        if (RemovedActor == Target && InScanType == ScanType)
        {
            if (IsVisible())
            {
                PlayOutroAndRemove(); // 自己处理销毁
            }
            else
            {
                RemoveFromParent();
            }
        }
    }
    
    UFUNCTION()
    void SetScanningInfoText(const FAbilityTargetInfo& TargetInfo)
    {
        SetDisplay(TargetInfo.DisplayName);
        SetDescription(TargetInfo.Description);
        SetWeakPointName(TargetInfo.WeakPointName);
    }

    UFUNCTION(BlueprintEvent)
    void SetMaxArmorLevel(FText ArmorLevelText) {}

    // 处理动画, 显示
    UFUNCTION(BlueprintEvent)
    void PlayIntro() {}

    // 处理动画 + 隐藏
    UFUNCTION(BlueprintCallable, BlueprintEvent)
    void PlayOutro() {}

    UFUNCTION()
    void BeginOutro()
    {
        if (LockState == ELockingFrameState::Active)
        {
            // StopAllAnimations();
            LockState = ELockingFrameState::OutroPlaying;
            PlayOutro();
        }
    }

    // 请在outro动画结束调用, 在蓝图绑定
    UFUNCTION()
    void OnOutroAnimationFinished()
    {
        LockState = ELockingFrameState::Inactive;
        if (IsValid(Manager) && IsValid(Target))
        {
            Manager.CompleteRemoveTarget(Target);
        }
    }

    UFUNCTION(BlueprintEvent)
    void PlayOutroAndRemove() { }

    UFUNCTION(BlueprintEvent)
    void SetDisplay(FText Text) { }

    UFUNCTION(BlueprintEvent)
    void SetDescription(FText Text) { }

    UFUNCTION(BlueprintEvent)
    void SetWeakPointName(FText Text) { }

    UFUNCTION()
    void HandleGameOverEvent(FGameplayTag ActualTag, FTaskOverMsg Msg)
    {
        RemoveFromParent();
    }
};