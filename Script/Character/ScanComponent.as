/**
 * 当视野中的收缩半径（ShrinkRadius）扫描目标发生变化时广播此委托，蓝图绑定
 */
event void FTargetsChangedEvent(const TSet<AActor>& ActorsToAdd, const TSet<AActor>& ActorsToRemove);

/**
 * 当扫描范围内的敌人发生变化时，广播此委托
 */
event void FNormalScanTargetsChangedEvent(const TSet<AActor>& CurrentTargets);

struct FWeaknessProgressInfo
{
    float ElapsedTime = 0.0f;
    bool bTargetShowWeakness = false;
};


// Replicate Hero1002 weakness scan effect and 3p PostProcess Effect
// This is active in all clients! Find targets difference
// 根据玩家当前的位置扫描，不同步扫描结果，同步component开关
class UScanComponent_AS : UNeonScanComponent
{
    // ========== Constructor ==========

    // ========== Variables ==========
    // UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "AbilityConfig", meta = (ClampMin = "0", ClampMax = "1"))
    // float WeaknessValue = 1.5f;

    TMap<TWeakObjectPtr<AActor>, FWeaknessProgressInfo> WeaknessProgressMap;

    UPROPERTY() 
    bool bShowDebug = false;

    // ===== 新增：两个模式的独立状态 =====
    UPROPERTY(ReplicatedUsing=OnRep_ScanActive, ReplicationCondition=SkipOwner, ReplicationPushModel)
    bool bNormalScanActive = false;
    UPROPERTY() bool bShrinkScanActive = false;

    // 当前收缩扫描比例
    // float CurrentShrinkRatio = 1.f; Defined in cpp
    float DeltaShrinkRatioPerTick = 0.f;

    // ========== Handles ==========
    FTimerHandle ScanTimerHandleNormal;
    FTimerHandle ScanTimerHandleShrink;

    FTimerHandle ShrinkScanWidgetTimerHandle;

    FGameplayMessageListenerHandle HomingMissileMessageHandle;

    // ========== Delegates ==========
    UPROPERTY() FTargetsChangedEvent LockedTargetsChangedEvent;
    UPROPERTY() FTargetsChangedEvent ShrinkScanTargetsChangedEvent;
    UPROPERTY() FNormalScanTargetsChangedEvent NormalScanTargetsChangedEvent;

    // ========== Target Cache ==========
    // All targets that currently need weakness material. Never turn to array
    TSet<AActor> CurrentFullSet_Normal;

    // The locked targets for UI display, under current setting, max 1 target
    TArray<AActor> CurrentTopKTargetsNormal;

    // Sorted based on the distance for HomingMissle
    TArray<AActor> CurrentTargetSorted_Shrink;

    // ========== Replicated Weakness Flags (sync to others, skip owner) ==========
    bool bRepShowWeaknessNormal = false;

    FTimerHandle MarkedDurationTimerHandle;
    ANeonAICharacter MarkedTarget;

    TArray<ANeonAICharacter> MB006;



    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaSeconds)
    {
        TickWeaknessMaterial(DeltaSeconds, AbilityConfig.ScanConfig.WeaknessTransitionDuration);
        // 临时修复006的发光bug
        if (MB006.Num() > 0)
        {
            for (auto Enemy : MB006)
            {
                ACharacter Character = Cast<ACharacter>(Enemy);
                if (!IsValid(Character) || !IsValid(Character.Mesh))
                {
                    continue;
                }
            
                USkeletalMeshComponent MeshComp = Character.Mesh;
                for (int32 MatIndex = 0; MatIndex < MeshComp.GetNumMaterials(); ++MatIndex)
                {
                    UMaterialInstanceDynamic DynamicMat = Cast<UMaterialInstanceDynamic>(MeshComp.GetMaterial(MatIndex));
                    if (!IsValid(DynamicMat))
                    {
                        DynamicMat = MeshComp.CreateDynamicMaterialInstance(MatIndex);
                    }
                    DynamicMat.SetScalarParameterValue(n"EmissiveIntensity", 0);
                }
            }
        }
    }

    //*********************** Public Function ***********************/

    UFUNCTION()
    void ActivateNormalScan(bool bActivate)
    {
        bNormalScanActive = bActivate;
        ActivateNormalScan_Internal(bActivate);

        // Toggle weakness
        auto Character = Cast<ACharacter>(GetOwner());
        if (IsValid(Character) && Character.IsLocallyControlled())
        {
            ServerActivateNormalScan(bActivate);
            if (bActivate)
            {
                if (CurrentFullSet_Normal.Num() != 0 && IsValid(AbilityConfig.Voice_ScanFound))
                {
                    AkGameplay::PostEvent(AbilityConfig.Voice_ScanFound, GetOwner(), 0);
                    // AkGameplay::PostEventAtLocation(AbilityConfig.Voice_ScanFound, GetOwner().GetActorLocation(), FRotator::ZeroRotator);
                }
                else if(CurrentFullSet_Normal.Num() == 0 && IsValid(AbilityConfig.Voice_ScanNotFound))
                {
                    AkGameplay::PostEvent(AbilityConfig.Voice_ScanNotFound, GetOwner(), 0);
                    // AkGameplay::PostEventAtLocation(AbilityConfig.Voice_ScanNotFound, GetOwner().GetActorLocation(), FRotator::ZeroRotator);
                }
            }
        }
    }

    // 只有本地会触发，所以之后读取了Camera的位置
    UFUNCTION()
    void ActivateShrinkScan(bool bActivate, float StartRatio = 1.f)
    {
        auto Character = Cast<ACharacter>(GetOwner());
        if (IsValid(Character) && Character.IsLocallyControlled())
        {
            bShrinkScanActive = bActivate;
            CurrentShrinkRatio = StartRatio;
            
            ActivateShrinkScan_Internal(bActivate);
            if (CurrentTargetSorted_Shrink.Num() != 0 && bActivate)
            {
                // 这里都不需要判断了。。。。TODO
                if (bNormalScanActive && CurrentFullSet_Normal.Num() != 0 && IsValid(AbilityConfig.Voice_HomingWeakness))
                {
                    AkGameplay::PostEvent(AbilityConfig.Voice_HomingWeakness, GetOwner(), 0);
                    // AkGameplay::PostEventAtLocation(AbilityConfig.Voice_HomingWeakness, GetOwner().GetActorLocation(), FRotator::ZeroRotator);
                }
                else if(IsValid(AbilityConfig.Voice_Homing))
                {
                    AkGameplay::PostEvent(AbilityConfig.Voice_Homing, GetOwner(), 0);
                    // AkGameplay::PostEventAtLocation(AbilityConfig.Voice_Homing, GetOwner().GetActorLocation(), FRotator::ZeroRotator);
                }
            }
        }
    }

    //*********************** Engine Override ***********************//

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        SetComponentTickEnabled(true);
        if (!IsValid(AbilityConfig))
        {
            Log("Ability Config not valid in " + GetName());
        }
        else
        {
            if (IsNotDedicatedServer())
            {
                // Immediately start timer
                ScanTimerHandleNormal = System::SetTimerByName(this, n"ScanNormal", AbilityConfig.ScanConfig.ScanRate, bLooping=true, InitialStartDelay = -1.f);
                System::PauseTimerHandle(ScanTimerHandleNormal);

                ScanTimerHandleShrink = System::SetTimerByName(this, n"ScanShrink", AbilityConfig.HomingConfig.ScanRate, bLooping=true, InitialStartDelay = -1.f);
                System::PauseTimerHandle(ScanTimerHandleShrink);
            }
        }
    }

    
    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {
        HomingMissileMessageHandle.Unregister();
        UpdateTargetWeaknessMaterial(CurrentFullSet_Normal, false);
        ClearShrinkScanWidget();
        System::ClearAndInvalidateTimerHandle(ShrinkScanWidgetTimerHandle);
        System::ClearAndInvalidateTimerHandle(ScanTimerHandleNormal);
        System::ClearAndInvalidateTimerHandle(ScanTimerHandleShrink);
        
   }

    UFUNCTION(BlueprintOverride)
    void CharacterDeathStart()
    {
        HomingMissileMessageHandle.Unregister();
        UpdateTargetWeaknessMaterial(CurrentFullSet_Normal, false);
        ClearShrinkScanWidget();
        System::ClearAndInvalidateTimerHandle(ShrinkScanWidgetTimerHandle);
        System::ClearAndInvalidateTimerHandle(ScanTimerHandleNormal);
        System::ClearAndInvalidateTimerHandle(ScanTimerHandleShrink);
    }

    //*********************** Normal Scan ***********************//

    protected void ActivateNormalScan_Internal(bool bActivate)
    {
        if (IsNotDedicatedServer())
        {
            if (bActivate)
            {
                // Manually call for the first time it activates. Since Timer would continue with the cooldown remaining
                ScanNormal();
                System::UnPauseTimerHandle(ScanTimerHandleNormal);
                
            }
            else
            {
                System::PauseTimerHandle(ScanTimerHandleNormal);
                UpdateTargetWeaknessMaterial(CurrentFullSet_Normal, false);
                LockedTargetsChangedEvent.Broadcast(TSet<AActor>(), ArrayToSet(CurrentTopKTargetsNormal));
                CurrentFullSet_Normal.Reset();
                NormalScanTargetsChangedEvent.Broadcast(CurrentFullSet_Normal);
                CurrentTopKTargetsNormal.Reset();
            }
        }
    }

    void Scan(TArray<AActor>& OutActors, float ScanRange)
    {
        ALyraCharacter Character = Cast<ALyraCharacter>(GetOwner());
        if (!IsValid(Character)) return;

        TArray<AActor> IgnoreActors;
        IgnoreActors.Add(GetOwner());
        NeonScan::ScanWorldActors(this, Character.GetActorLocation(), ScanRange, AbilityConfig.ObjectType, IgnoreActors, OutActors);

        // TArray<FOverlapResult> OverlapResults;
        // QueryOverlapTargets(Character.GetActorLocation(), OverlapResults, ScanRange);

        // OutActors.Empty();
        // for (auto& Result : OverlapResults)
        // {
        //     if (IsValid(Result.GetActor()))
        //     {
        //         OutActors.Add(Result.GetActor());
        //     }
        // }
    }

    UFUNCTION()
    protected void ScanNormal()
    {
        TArray<AActor> TargetActors;
        Scan(TargetActors, AbilityConfig.ScanConfig.ScanRange);

        // Find result in range, not poccessed
        TArray<AActor> NewTopK;
        TSet<AActor> FullTargetsSet;
        FilterScanResults(NewTopK, FullTargetsSet, TargetActors);

        // All the targets that has weakness in range
        TSet<AActor> TargetToAdd, TargetToRemove;
        NeonScan::FindDifferenceActors(CurrentFullSet_Normal, FullTargetsSet, TargetToAdd, TargetToRemove);
        CurrentFullSet_Normal = FullTargetsSet;

        if (TargetToAdd.Num() + TargetToRemove.Num() != 0)
        {
            NormalScanTargetsChangedEvent.Broadcast(CurrentFullSet_Normal);
            UpdateTargetWeaknessMaterial(TargetToAdd, true);
            UpdateTargetWeaknessMaterial(TargetToRemove, false);
        }

        // Target with Scan Widget
        NeonScan::FindDifferenceActorsArray(CurrentTopKTargetsNormal, NewTopK, TargetToAdd, TargetToRemove);
        CurrentTopKTargetsNormal = NewTopK;

        if (TargetToAdd.Num() + TargetToRemove.Num() != 0)
        {
            // UI
            LockedTargetsChangedEvent.Broadcast(TargetToAdd, TargetToRemove);
        }

        for (auto Actor : TargetToAdd)
        {
            if (Cast<ANeonAICharacter>(Actor).AITag.MatchesTag(FGameplayTag::RequestGameplayTag(n"Monster.MB.MB006")))
            {
                MB006.Add(Cast<ANeonAICharacter>(Actor));
            }
        }

        for (auto Actor : TargetToRemove)
        {
            if (Cast<ANeonAICharacter>(Actor).AITag.MatchesTag(FGameplayTag::RequestGameplayTag(n"Monster.MB.MB006")))
            {
                MB006.Remove(Cast<ANeonAICharacter>(Actor));
            }
        }

        DrawDebugIfNeeded(AbilityConfig.ScanConfig.ScanRange, AbilityConfig.ScanConfig.ScanRate);
    }


//*********************** Shrink Scan ***********************//

    protected void ActivateShrinkScan_Internal(bool bActivate)
    {
        if (IsNotDedicatedServer())
        {
            if (bActivate)
            {
                DeltaShrinkRatioPerTick = (AbilityConfig.HomingConfig.MaxScanRatio - AbilityConfig.HomingConfig.MinScanRatio) 
                * AbilityConfig.HomingConfig.ScanRate / AbilityConfig.HomingConfig.ScanRadiusReductionTime;
                System::UnPauseTimerHandle(ScanTimerHandleShrink);
                ScanShrink();
            }
            else
            {
                System::PauseTimerHandle(ScanTimerHandleShrink);
                if (AbilityConfig.HomingConfig.LockingFrameMaxLifeTime <= 0.f)
                {
                    ClearShrinkScanWidget();
                }
                else // 检测锁定导弹击中事件
                {
                    if (AbilityConfig.HomingConfig.ProjectileMessageTag.IsValid())
                    {
                        HomingMissileMessageHandle = UGameplayMessageSubsystem::Get().RegisterListener(
                            AbilityConfig.HomingConfig.ProjectileMessageTag,
                            this,
                            n"OnReceiveProjectileMessage",
                            FNeonProjectileMessage()
                        );
                    }
                    ShrinkScanWidgetTimerHandle = System::SetTimer(this, "ClearShrinkScanWidget", AbilityConfig.HomingConfig.LockingFrameMaxLifeTime, false);
                }
            }
        }
    }

    UFUNCTION()
    void ClearShrinkScanWidget()
    {
        ShrinkScanTargetsChangedEvent.Broadcast(TSet<AActor>(), ArrayToSet(CurrentTargetSorted_Shrink));
        CurrentTargetSorted_Shrink.Empty();
        // TODO the handle could be invalid, but in AS it cannot be checked.
        HomingMissileMessageHandle.Unregister();
    }

    UFUNCTION()
    protected void ScanShrink()
    {
        // 1. 更新收缩比例
        if (CurrentShrinkRatio > AbilityConfig.HomingConfig.MinScanRatio)
        {
            CurrentShrinkRatio -= DeltaShrinkRatioPerTick;
        }
        else if (CurrentShrinkRatio < AbilityConfig.HomingConfig.MinScanRatio)
        {
            CurrentShrinkRatio = AbilityConfig.HomingConfig.MinScanRatio;
        }

        // 2. 扫描范围内目标
        TArray<AActor> TargetActors;
        Scan(TargetActors, AbilityConfig.HomingConfig.ScanRange);

        // 3. 处理筛选逻辑
        TArray<AActor> NewTopK;
        FilterShrinkRadiusResults(NewTopK, TargetActors, bNormalScanActive);


        // === 新增优先锁定 MarkedTarget MarkAbility 的判断 === TODO: Bug, when MarkedTarget is In range but not in CurrentTargetSorted_Shrink
        if (IsValid(MarkedTarget) && NewTopK.Contains(MarkedTarget))
        {
            // 只锁定一个目标（Marked）
            NewTopK.Empty();
            NewTopK.Add(MarkedTarget);
        };

        // === 新增优先锁定 MarkedTarget MarkAbility 的判断 ===
        if (!GetMarkedEnemies().IsEmpty())
        {
            TArray<AActor> Intersection;
            IntersectMarkedEnemies(NewTopK, Intersection);
            if (!Intersection.IsEmpty())
            {
                NewTopK = Intersection;
            }
        }

        // 更新集合 & 广播给Listener
        TSet<AActor> TargetToAdd, TargetToRemove;
        NeonScan::FindDifferenceActorsArray(CurrentTargetSorted_Shrink, NewTopK, TargetToAdd, TargetToRemove);
        CurrentTargetSorted_Shrink = NewTopK;
        // Print("CurrentTargetSorted_Shrink " + CurrentTargetSorted_Shrink.Num());

        if (TargetToAdd.Num() + TargetToRemove.Num() != 0)
        {
            ShrinkScanTargetsChangedEvent.Broadcast(TargetToAdd, TargetToRemove);
        }
        DrawDebugIfNeeded(AbilityConfig.HomingConfig.ScanRange, AbilityConfig.HomingConfig.ScanRate);
    }

    //*********************** Utilities ***********************//
    protected void QueryOverlapTargets(const FVector& Origin, TArray<FOverlapResult>& OutResults, float ScanRange)
    {
        OutResults.Empty();
        FCollisionObjectQueryParams ObjectParams; 
        for (auto CollisionChannel: AbilityConfig.ObjectType)
        {
            ObjectParams.AddObjectTypesToQuery(CollisionChannel);
        }
        
        FCollisionQueryParams QueryParams;
        if (IsValid(GetOwner())) QueryParams.AddIgnoredActor(GetOwner());

        System::OverlapMultiByObjectType(OutResults, Origin, FQuat::Identity, ObjectParams,
         FCollisionShape::MakeSphere(ScanRange), QueryParams);
    }

    protected void UpdateTargetWeaknessMaterial(const TSet<AActor>& Targets, bool bShowWeakness, float WeaknessTransitionDuration = 0.f)
    {
        for (auto Target : Targets)
        {
            if (!IsValid(Target)) continue;
            auto Character = Cast<ACharacter>(Target);
            if (!IsValid(Character)) continue;
            auto MeshComp = Character.Mesh;
            if (!IsValid(MeshComp)) continue;

            FWeaknessProgressInfo& Info = WeaknessProgressMap.FindOrAdd(Target);
            Info.ElapsedTime = 0.f;
            Info.bTargetShowWeakness = bShowWeakness; 

            // for(int32 MatIndex = 0; MatIndex < MeshComp.GetNumMaterials(); ++MatIndex)
            // {
            //     UMaterialInstanceDynamic DynamicMaterial = Cast<UMaterialInstanceDynamic>(MeshComp.GetMaterial(MatIndex));
            //     if (!IsValid(DynamicMaterial))
            //     {
            //         DynamicMaterial = MeshComp.CreateDynamicMaterialInstance(MatIndex);
            //     }
            //     float CurrentValue = bShowWeakness ? WeaknessValue : 0.0f;
            //     if (DynamicMaterial.GetScalarParameterValue(AbilityConfig.WeaknessMaterialParamName) != CurrentValue)
            //     {
            //         DynamicMaterial.SetScalarParameterValue(AbilityConfig.WeaknessMaterialParamName, CurrentValue);
            //     }
            // }
        }
    }

    protected void TickWeaknessMaterial(float DeltaTime, float WeaknessTransitionDuration)
    {
        if (WeaknessProgressMap.IsEmpty()) return;

        TArray<TWeakObjectPtr<AActor>> KeysToRemove; // 先收集要移除的 Key

        // 第一遍：更新材质 & 收集需要移除的
        for (const auto& Pair : WeaknessProgressMap)
        {
            AActor Target = Pair.GetKey();
            if (!IsValid(Target))
            {
                KeysToRemove.Add(Pair.GetKey());
                continue;
            }

            ACharacter Character = Cast<ACharacter>(Target);
            if (!IsValid(Character) || !IsValid(Character.Mesh))
            {
                KeysToRemove.Add(Pair.GetKey());
                continue;
            }

            const FWeaknessProgressInfo& Info = Pair.GetValue();
            float ElapsedTime = Info.ElapsedTime + DeltaTime;

            float Alpha = Math::Clamp(ElapsedTime / WeaknessTransitionDuration, 0.f, 1.f);
            float NewValue = Info.bTargetShowWeakness
                            ? Math::Lerp(0.f, AbilityConfig.ScanConfig.WeaknessMagnitude, Alpha)
                            : Math::Lerp(AbilityConfig.ScanConfig.WeaknessMagnitude, 0.f, Alpha);

            // Print("TickWeaknessMaterial Target: " + Target.GetName() + " NewValue: " + NewValue);

            USkeletalMeshComponent MeshComp = Character.Mesh;
            for (int32 MatIndex = 0; MatIndex < MeshComp.GetNumMaterials(); ++MatIndex)
            {
                UMaterialInstanceDynamic DynamicMat = Cast<UMaterialInstanceDynamic>(MeshComp.GetMaterial(MatIndex));
                if (!IsValid(DynamicMat))
                {
                    DynamicMat = MeshComp.CreateDynamicMaterialInstance(MatIndex);
                }
                DynamicMat.SetScalarParameterValue(AbilityConfig.WeaknessMaterialParamName, NewValue);
            }

            // 更新 elapsed time
            WeaknessProgressMap[Pair.GetKey()].ElapsedTime = ElapsedTime;

            // 完成动画 → 标记移除（第二遍统一删除）
            if (Alpha >= 1.f)
            {
                KeysToRemove.Add(Pair.GetKey());
            }
        }

        // 第二遍：统一移除
        for (const TWeakObjectPtr<AActor>& Key : KeysToRemove)
        {
            WeaknessProgressMap.Remove(Key);
        }
    }

    void DrawDebugIfNeeded(float Radius, float Duration)
    {
        if (!bShowDebug) return;
        ALyraCharacter Character = Cast<ALyraCharacter>(GetOwner());
        if (!IsValid(Character)) return;
        FVector Location = Character.GetActorLocation();
        System::DrawDebugSphere(Location, Radius, Duration = Duration);
    }

    UFUNCTION()
    void OnReceiveProjectileMessage(FGameplayTag Channel, FNeonProjectileMessage InMessage)
    {
        if (CurrentTargetSorted_Shrink.IsEmpty())
        {
            HomingMissileMessageHandle.Unregister();
        }
        if (IsValid(InMessage.OwnerPC) && GetOwner() == InMessage.OwnerPC.GetControlledPawn())
        {
            if (CurrentTargetSorted_Shrink.Contains(InMessage.Hit.GetActor()))
            {
                TSet<AActor> ActorsToRemove;
                ActorsToRemove.Add(InMessage.Hit.GetActor());
                ShrinkScanTargetsChangedEvent.Broadcast(TSet<AActor>(), ActorsToRemove);
            }
        }
    }



// #region REGION Mark
    // 挪到了ControllerComponent里面了
    void SetMarkedTarget(ANeonAICharacter InTarget)
    {
        MarkedTarget = InTarget;
        MarkedDurationTimerHandle = System::SetTimer(this, "ClearMarkedTarget", AbilityConfig.MarkConfig.BuffDuration, false);
    }

    UFUNCTION()
    void ClearMarkedTarget()
    {
        MarkedTarget = nullptr;
        System::ClearAndInvalidateTimerHandle(MarkedDurationTimerHandle);
    }

    
// #endregion
    

// #region REGION Connecting
    // 储存发射导弹的信息
    // FGameplayMessageListenerHandle ProjectileMessageHandle;
    
    // 服务器触发内爆，并且把特效同步给所有人
    UFUNCTION(BlueprintOverride)
    void TriggerMarkExplosion(AActor Target)
    {
        MulticastTriggerEffect(Target);

        TArray<AActor> PotentialTargets;
        NeonExplosionSystem::GetTargetsInExplosionRange(
            Target, 
            Target.GetActorLocation(), 
            AbilityConfig.ConductConfig.ExplosionParams, 
            PotentialTargets,
            TArray<AActor>());
    
        if (PotentialTargets.IsEmpty())
        {
            return;
        }

        for (auto TargetActor : PotentialTargets)
        {
            // 记录命中次数
            int32& HitCount = HitCounterMap.FindOrAdd(TargetActor);
            HitCount++;

            FHitResult Hit;
            Hit.SetActor(TargetActor);
            Hit.TraceStart = Target.GetActorLocation();
            // TODO Hit 目前为空
            float Distance = Target.GetActorLocation().Distance(TargetActor.GetActorLocation());
            float Ratio = NeonExplosionSystem::CalculateDamageRatio(Distance, AbilityConfig.ConductConfig.ExplosionParams);
            Ratio *= DamageFalloffMultiplier(HitCount);
            NeonExplosionSystem::ApplyExplosionDamage(GetOwner(), GetOwner(), TargetActor, Hit, AbilityConfig.ConductConfig.ExplosionParams, Ratio);
        };
    }

    // TODO Unreliable?
    UFUNCTION(NetMulticast, Unreliable)
    void MulticastTriggerEffect(AActor Target)
    {
        if (!IsValid(Target))
        {
            return;
        }
        if (GetWorld().GetNetMode() != ENetMode::NM_DedicatedServer && IsValid(AbilityConfig.ConductConfig.ExplosionEffect))
        {
            FVector Origin;
            FVector BoxExtent;
            Target.GetActorBounds(false, Origin, BoxExtent);
            Niagara::SpawnSystemAtLocation(AbilityConfig.ConductConfig.ExplosionEffect, Origin, PoolingMethod = ENCPoolMethod::AutoRelease);
            if (IsValid(AbilityConfig.ConductConfig.ExplosionSound))
            {
                AkGameplay::PostEvent(AbilityConfig.ConductConfig.ExplosionSound, Target, 0);
            }
        }

        // Remove UI
        auto Character = Cast<ACharacter>(GetOwner());
        if (IsValid(Character) && Character.IsLocallyControlled())
        {
            auto AICharacter = Cast<ANeonAICharacter>(Target);
            if (!IsValid(AICharacter)) return;
            RemoveMarkedTarget(AICharacter);
        }
    }

    /** 根据次数计算伤害衰减 */
	float DamageFalloffMultiplier(int32 HitCount) const
    {
        if (HitCount < AbilityConfig.ConductConfig.DamageFalloffMultipliers.Num())
        {
            return AbilityConfig.ConductConfig.DamageFalloffMultipliers[HitCount];
        }
        else
        {
            return AbilityConfig.ConductConfig.DamageFalloffMultipliers.Last();
        }
    }
// #endregion


    //*********************** Networking ***********************//

    UFUNCTION(Server) void ServerActivateNormalScan(bool bActivate) 
    { 
        bNormalScanActive = bActivate; 
        UNetPushModelHelpers::MarkPropertyDirty(this, n"bNormalScanActive");
    }

    UFUNCTION() void OnRep_ScanActive() 
    {
        ActivateNormalScan_Internal(bNormalScanActive);
    }

    //*********************** Getter / Setter ***********************//
    // Homing Missle, to launch projetiles on nearest targets first
    UFUNCTION() TArray<AActor> GetCurrentTargetActorsSorted() { return CurrentTargetSorted_Shrink; };

    //*********************** HelperFunction ***********************//
    TSet<AActor> ArrayToSet(const TArray<AActor>& InArray)
    {
        TSet<AActor> OutSet;
        for (auto Item : InArray)
        {
            OutSet.Add(Item);
        }
        return OutSet;
    }

    void SetToArray(const TSet<AActor>& InSet, TArray<AActor>& OutArray)
    {
        OutArray.Empty();
        for (auto Item : InSet)
        {
            OutArray.Add(Item);
        }
    }

// #region REGION 1002 Ability
	// 同步数据到服务器, 只能本地使用
	// Hide bones, play effects, etc
    // TODO Yanke HideBones
	void BeforeLaunch(ACharacter Instigator, TArray<FName> SocketNames, UNiagaraSystem LaunchEffect, UAkAudioEvent AkEvent, float EffectOffset = 0, bool bHideBones = false)
	{
		if (Instigator.IsLocallyControlled())
		{
            BeforeLaunchImplementation(Instigator, SocketNames, LaunchEffect, AkEvent, EffectOffset, bHideBones);
			ServerBeforeLaunch(Instigator, SocketNames, LaunchEffect, AkEvent, EffectOffset, true, bHideBones);
		}

        else if (System::IsDedicatedServer())
        {
            ServerBeforeLaunch(Instigator, SocketNames, LaunchEffect, AkEvent, EffectOffset, false, bHideBones);
        }
	}

    void BeforeLaunchImplementation(ACharacter Instigator, TArray<FName> SocketNames, UNiagaraSystem LaunchEffect, UAkAudioEvent AkEvent, float EffectOffset, bool bHideBones = false)
    {
        if (!IsValid(Instigator.Mesh))
        {
            return;
        }

        for (auto BoneName : SocketNames) 
        {
            FTransform BoneTransform = Instigator.Mesh.GetSocketTransform(BoneName);

            if (bHideBones)
            {
                Instigator.Mesh.HideBoneByName(BoneName, EPhysBodyOp::PBO_None);
            }

            FVector Direction = BoneTransform.GetRotation().Vector();
            FVector NewLocation = Direction.GetSafeNormal() * EffectOffset + BoneTransform.GetLocation();
            FQuat BoneQuat = BoneTransform.GetRotation();
            FVector BoneRightAxis = BoneQuat.GetRightVector(); // 本地Y（右方向）
            FQuat AxisAdjust = FQuat(BoneRightAxis, Math::DegreesToRadians(-90.f));

            // Step3: 合并旋转（先面向目标，再补偿Niagara默认轴）
            FQuat FinalQuat = AxisAdjust * BoneQuat;

            if (IsValid(LaunchEffect))
            {
                Niagara::SpawnSystemAtLocation(LaunchEffect, NewLocation, FinalQuat.Rotator());
            }
            
        }

        // TODO Yanke
        FTransform BoneTransform = Instigator.Mesh.GetSocketTransform(SocketNames[0]);
        if (IsValid(AkEvent))
        {
            AkGameplay::PostEventAtLocation(AkEvent, BoneTransform.GetLocation(), BoneTransform.GetRotation().Rotator());
        }
    }

	UFUNCTION(Server)
	void ServerBeforeLaunch(ACharacter Instigator, TArray<FName> BoneNames, UNiagaraSystem LaunchEffect, UAkAudioEvent AkEvent, float EffectOffset, bool bSkipLocallyControlled, bool bHideBones = false)
	{
		MulticastBeforeLaunch(Instigator, BoneNames, LaunchEffect, AkEvent, EffectOffset, bSkipLocallyControlled, bHideBones);
	}

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastBeforeLaunch(ACharacter Instigator, TArray<FName> BoneNames, UNiagaraSystem LaunchEffect, UAkAudioEvent AkEvent, float EffectOffset, bool bSkipLocallyControlled, bool bHideBones = false)
	{
		// 服务器不要播
		// bool Debug = Instigator.IsLocallyControlled();
		// bool debug1 = System::IsDedicatedServer();
		if ((bSkipLocallyControlled && Instigator.IsLocallyControlled()) || System::IsDedicatedServer())
		{
			return;
		}

		BeforeLaunchImplementation(Instigator, BoneNames, LaunchEffect, AkEvent, EffectOffset, bHideBones);
	}

    void UnHideBones(ACharacter Instigator, TArray<FName> BoneNames)
    {
        for (auto BoneName : BoneNames)
        {
            Instigator.Mesh.UnHideBoneByName(BoneName);
        }

        if (Instigator.IsLocallyControlled())
        {
            ServerUnHideBones(Instigator, BoneNames);
        }
    }

    UFUNCTION(Server)
    void ServerUnHideBones(ACharacter Instigator, TArray<FName> BoneNames)
    {
        MulticastUnHideBones(Instigator, BoneNames);
    }

    UFUNCTION(NetMulticast, Unreliable)
    void MulticastUnHideBones(ACharacter Instigator, TArray<FName> BoneNames)
    {
        if (Instigator.IsLocallyControlled())
        {
            for (auto BoneName : BoneNames)
            {
                Instigator.Mesh.UnHideBoneByName(BoneName);
            }
        }

    }

	void AfterCDReady(ACharacter Instigator, TArray<FName> BoneNames)
	{

	}

// #endregion REGION 1002 Ability


};
