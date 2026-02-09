// 会跟随角色移动的UI
class ULockingFrame : UFrame
{
    // Set it in Blueprint
    UPROPERTY()
    FVector2D LockingBoxSize = FVector2D(130, 130);   

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        Super::Construct();
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        Super::Destruct();
        if (IsValid(Manager))
        {
            Manager.OnTargetPositionUpdate.UnbindObject(this);
        }
    }

    UFUNCTION(BlueprintEvent)
    void UpdatePosition(const FVector2D& SocketScreenPosition) 
    {
        FVector2D Position = SocketScreenPosition - LockingBoxSize / 2 * WidgetLayout::GetViewportScale(); 
        SetPositionInViewport(Position, true);
    }
    
    // TODO
    // Homing 有两个widget，一个是锁定弱点，一个是锁定中
    // Scan就只有一个，锁定弱点，所以Scan的bUseSocket得是true
    UFUNCTION(BlueprintOverride, Meta = (NoSuperCall))
    void InitWithTargetActor(AActor TargetActor, UScanWidgetManagerComponent_AS InManager, EScanType InScanType, bool bUseSocket, bool bIsNormalScanActive)
    {
        if (IsValid(TargetActor))
        {
            Target = TargetActor;
        }
        
        if (IsValid(InManager))
        {
            Manager = InManager;
            InManager.OnTargetPositionUpdate.AddUFunction(this, n"HandlePositionUpdate");
            InManager.OnTargetRemoved.AddUFunction(this, n"HandleTargetRemoved");
        }

        bIsUseSocket = bUseSocket;

        SetVisibility(ESlateVisibility::Hidden);
        
        ScanType = InScanType;

        // Bind to target actor death event
        auto Character = Cast<ANeonCharacterBase>(TargetActor);
        if (IsValid(Character))
        {
            Character.OnCharacterDeath.AddUFunction(this, n"HandleTargetDeath");
        }
    }

    // **************** Callback ****************//
    UFUNCTION()
    void HandlePositionUpdate(FVector2D CenterPos, FVector2D SocketPos, AActor TargetActor, bool bIsTargetScanned)
    {
        if (TargetActor != Target) return;

        // 确定是否应该处于 active 状态
        bool bShouldBeActive =
            (bIsUseSocket && bIsTargetScanned) ||
            (!bIsUseSocket && !bIsTargetScanned);

        if (bShouldBeActive)
        {
            ActivateLock();
            UpdatePosition(bIsUseSocket ? SocketPos : CenterPos);
        }
        else
        {
            // Print("" + LockState);
            // 如果当前不是 Outro 播放中，开始播放 Outro
            if (LockState == ELockingFrameState::Active)
            {
                BeginOutro();
            }

            // Outro 播放中，依然更新位置
            if (LockState == ELockingFrameState::OutroPlaying)
            {
                UpdatePosition(bIsUseSocket ? SocketPos : CenterPos);
            }
            // 如果已经 Inactive，就不更新位置了
        }
    }

    UFUNCTION()
    void HandleTargetDeath(ACharacter DeadCharacter)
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

    // Bind To Animation Start Event
    UFUNCTION(BlueprintEvent, BlueprintCallable)
    void UpdateVisibility()
    {
        // Print("Debug visibility:" + GetVisibility());
        
        if (IsVisible())
        {
            SetVisibility(ESlateVisibility::Hidden);
            LockState = ELockingFrameState::Inactive;
        }
        else
        {
            SetVisibility(ESlateVisibility::Visible);
        }
    }
}