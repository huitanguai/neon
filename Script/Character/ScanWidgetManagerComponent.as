event void FOnTargetPositionChanged(FVector2D CenterScreenPosition, FVector2D SocketScreenPosition, AActor TargetActor,	bool bIsTargetScanned);
event void FOnTargetRemoved(AActor TargetActor, EScanType ScanType,	bool bIsTargetScanned);

class UScanWidgetManagerComponent_AS : UScanWidgetManagerComponent
{
    TMap<TWeakObjectPtr<AActor>, FTargetScanTypes> ActorScanMap;

    FOnTargetPositionChanged OnTargetPositionUpdate;
    FOnTargetRemoved OnTargetRemoved;

    // ========== Target Cache ==========
    TSet<AActor> NewTargetsNormal;

    UPROPERTY()
    FText MaxArmorText;


    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {
        CleanAllWidgets();
    }

    // 清除当前屏幕上所有Widget
    void CleanAllWidgets()
    {
        for (auto& Elem : ActorScanMap)
        {
            const TWeakObjectPtr<AActor>& Actor = Elem.GetKey();
            const auto& ScanType = Elem.GetValue();
            for (auto& Type : ScanType.ScanTypes)
            {
                OnTargetRemoved.Broadcast(Actor.Get(), Type, false);
            }
        }
    }

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        AActor Owner = GetOwner();
        if (IsValid(Owner))
        {
            auto ScanComp = Owner.GetComponentByClass(UScanComponent_AS);
            if (IsValid(ScanComp))
            {
                ScanComp.NormalScanTargetsChangedEvent.AddUFunction(this, n"OnNormalScanTargetsChangedCallBack");
            }
        }
    }

    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaSeconds)
    {
        // Print("ActorScanMap: " + ActorScanMap.Num());
        // Update positions
        TArray<TWeakObjectPtr<AActor>> KeysToRemove;

        for (auto& Elem : ActorScanMap)
        {
            const TWeakObjectPtr<AActor>& Actor = Elem.GetKey();

            if (!Actor.IsValid())
            {
                KeysToRemove.Add(Actor);
                continue;
            }

            BroadcastTargetPositionAndScanState(Actor.Get(), Elem.GetValue());
        }

        for (auto& Key : KeysToRemove)
        {
            ActorScanMap.Remove(Key);
        }
    }

    // **************** Blueprint Function ****************//

    // **************** Batch ****************//
    UFUNCTION()
    void AddTargets(const TSet<AActor>& Targets, EScanType ScanType)
    {
        for (AActor Target : Targets)
        {
            AddTarget(Target, ScanType);
        }
    }

    UFUNCTION(BlueprintCallable)
    void RemoveTargets(const TSet<AActor>& Targets, EScanType ScanType)
    {
        for (AActor Target : Targets)
        {
            RemoveTarget(Target, ScanType);
        }
    }


    // **************** Script Function ****************//
    void AddTarget(AActor Target, const EScanType ScanType)
    {
        // Print("Add Actor");
        if (!IsValid(Target))
        {
           return;
        }

        // 把ScanType添加到Map里
        FTargetScanTypes& ScanInfo = ActorScanMap.FindOrAdd(Target);
        ScanInfo.ScanTypes.Add(ScanType);
        ScanInfo.bPendingRemoval = false;

        // TODO Scan data
        auto PC = Gameplay::GetPlayerController(0);

 
        // UUserWidget ScanWidget = ViewUtil::Show("Scanning");
        // if (IsValid(ScanWidget))
        // {
        //     Cast<UScanLockingFrame>(ScanWidget).SetScanningInfoText(ScanData);
        //     Cast<UScanLockingFrame>(ScanWidget).PlayIntroAnimations();
        // }
        // return ScanWidget;   
        // TSubclassOf<ULockingFrame> LockingFrameClass = Cast<TSubclassOf<ULockingFrame>>(AbilityConfig.GetScanWidgetClass(ScanType));

        auto LockingFrameClass = AbilityConfig.GetScanWidgetClass(ScanType);

        
        if (ScanType == EScanType::HomingMissile)
        {
            ULockingFrame LockingFrame =  Cast<ULockingFrame>(WidgetBlueprint::CreateWidget(LockingFrameClass, PC));
            
            if (IsValid(LockingFrame))
            {
                LockingFrame.InitWithTargetActor(Target, this, ScanType, false, bNormalScanActive);

                LockingFrame.AddToViewport();
            }
            

            auto LockingFrameRedClass = AbilityConfig.GetScanWidgetClass(ScanType, true);
            if (!IsValid(LockingFrameRedClass) || !LockingFrameRedClass.Get().IsChildOf(ULockingFrame))
            {
                return;
            }

            ULockingFrame LockingFrameRed =  Cast<ULockingFrame>(WidgetBlueprint::CreateWidget(LockingFrameRedClass, PC));
            if (IsValid(LockingFrameRed))
            {
                LockingFrameRed.InitWithTargetActor(Target, this, ScanType, true, bNormalScanActive);

                LockingFrameRed.AddToViewport();
            }
        }
        else // WeakScan
        {
            UFrame ScanLockingFrame =  Cast<UFrame>(WidgetBlueprint::CreateWidget(LockingFrameClass, PC));
            if (!IsValid(ScanLockingFrame))
            {
                return;
            }

            FAbilityTargetInfo TargetInfo;
            if (AbilityConfig.TargetDataMap.Find(Target.GetClass(), TargetInfo))
            {
                auto Components = LyraSystem::FindComponentsByClass(Target, UHitReactionComponent);
                if (Components.Num() > 0)
                {
                    FText ArmorLevelText = FText::Format(FText::FromString("{0}: {1}"), MaxArmorText, Components[0].GetMaxArmorLevel());
                    ScanLockingFrame.SetMaxArmorLevel(ArmorLevelText);
                }
                else
                {
                    FText ArmorLevelText = FText::Format(FText::FromString("{0}: {1}"), MaxArmorText, FText::FromString("??"));
                    ScanLockingFrame.SetMaxArmorLevel(ArmorLevelText);
                }
                
                ScanLockingFrame.SetScanningInfoText(TargetInfo);
                ScanLockingFrame.InitWithTargetActor(Target, this, ScanType, true, bNormalScanActive);
                ScanLockingFrame.AddToViewport();
            }
            else
            {
                ScanLockingFrame.RemoveFromParent();
            }

        }

        // 创建的时候就要更新位置，不然会一帧后才更新滴！
        // Print("ScanActivate:" + IsScanTypeActiveForActor(Target, EScanType::WeakScan));
        BroadcastTargetPositionAndScanState(Target, ScanInfo);
    }

    void RemoveTarget(AActor Target, EScanType ScanType)
    {
        FTargetScanTypes& ScanInfo = ActorScanMap.FindOrAdd(Target);
        
        if (ScanInfo.ScanTypes.Num() != 0)
        {
            ScanInfo.ScanTypes.Remove(ScanType);
        }
        
        // 如果完全没有 ScanType 了 → 设置 PendingRemoval 状态
        if (ScanInfo.ScanTypes.Num() == 0)
        {
            ScanInfo.bPendingRemoval = true;
        }

        bool bIsTargetScanned = false;
        if (IsScanTypeActiveForActor(Target, EScanType::WeakScan))
        {
            bIsTargetScanned = true;
        }
    
        OnTargetRemoved.Broadcast(Target, ScanType, bIsTargetScanned); 
    }

    // UI 结束后调用
    void CompleteRemoveTarget(AActor Target)
    {
        if (!IsValid(Target))
        {
            return;
        }
        FTargetScanTypes ScanTypes;
        if (ActorScanMap.Find(Target, ScanTypes))
        {
            if (ScanTypes.bPendingRemoval)
            {
                ActorScanMap.Remove(Target);
            }
        }
    }

    bool IsScanTypeActiveForActor(AActor Target, EScanType Type) const
    {
        FTargetScanTypes Info;
        
        if (ActorScanMap.Find(Target, Info))
        {
            // Print("Is ScanType Activated: " + Info.ScanTypes.Contains(Type));
            // Print("Num: " + Info.ScanTypes.Num());
            return Info.ScanTypes.Contains(Type);
        }
        return false;
    }

    void BroadcastTargetPositionAndScanState(AActor Actor, FTargetScanTypes& ScanInfo)
    {
        FVector2D CenterPos, SocketPos;
        if (GetScreenPositions(Actor, CenterPos, SocketPos))
        {
            bool bIsTargetScanned = false;
            // 防止因为先HomingMissile再WeakScan造成的UI闪烁
            if (IsScanTypeActiveForActor(Actor, EScanType::WeakScan) || NewTargetsNormal.Contains(Actor))
            {
                bIsTargetScanned = true;
            }

            // ScanInfo.CachedCenterLocation = CenterPos;
            // ScanInfo.CachedSocketLocation = SocketPos;
            OnTargetPositionUpdate.Broadcast(CenterPos, SocketPos, Actor, bIsTargetScanned);
        }
    }

    UFUNCTION()
    void OnNormalScanTargetsChangedCallBack(const TSet<AActor>& NewTargets)
    {
        NewTargetsNormal = NewTargets;
    }

    // **************************** Depreciated

    UFUNCTION(BlueprintOverride)
    UUserWidget CreateWidgetEvent(const AActor Target, TSubclassOf<UUserWidget> WidgetClass)
    {
        // FNeonScanData ScanData = GetAccordingScanData(Target);
        auto PC = Gameplay::GetPlayerController(0);

 
        // UUserWidget ScanWidget = ViewUtil::Show("Scanning");
        // if (IsValid(ScanWidget))
        // {
        //     Cast<UScanLockingFrame>(ScanWidget).SetScanningInfoText(ScanData);
        //     Cast<UScanLockingFrame>(ScanWidget).PlayIntroAnimations();
        // }
        // return ScanWidget;

        UUserWidget ScanWidget = WidgetBlueprint::CreateWidget(WidgetClass, PC);
        
        if (IsValid(ScanWidget))
        {
            UScanLockingFrame LockingFrame = Cast<UScanLockingFrame>(ScanWidget);
            if (IsValid(LockingFrame))
            {
                // LockingFrame.SetScanningInfoText(ScanData);
                // LockingFrame.PlayIntroAnimations();
            }

            auto HomingLockingFrame = Cast<ULockingFrame>(ScanWidget);
            if (IsValid(HomingLockingFrame))
            {
                // HomingLockingFrame.UpdateLockPosition()
            }
        }
        ScanWidget.AddToViewport();
        return ScanWidget;
    }

    UFUNCTION(BlueprintOverride)
    void UpdateWidgetScreenPosition_AS(FVector2D SocketScreenPosition, FVector2D CenterPositionOffset, UUserWidget Widget, bool bIsNormalScanActive)
    {
        // float Scale = WidgetLayout::GetViewportScale();

        if (IsValid(Widget))
        {
            auto LockingFrame = Cast<UScanLockingFrame>(Widget);
            if (IsValid(LockingFrame))
            {
                LockingFrame.UpdateScanningBoxPosition(SocketScreenPosition, bIsNormalScanActive);
            }

            auto HomingLockingFrame = Cast<ULockingFrame>(Widget);
            if (IsValid(HomingLockingFrame))
            {
                // HomingLockingFrame.UpdateLockPosition(SocketScreenPosition, CenterPositionOffset, bIsNormalScanActive);
            }
        }
		// Widget->Get()->SetPositionInViewport(ScreenPosition - Widget->Get()->GetDesiredSize() * Scale / 2, true);
    }

};