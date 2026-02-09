struct FScanEffectParams
{
    UPROPERTY()
    FLinearColor Color = FLinearColor(1, 1, 1, 0.5);
    UPROPERTY()
    float Lifetime = 2.f;
    UPROPERTY()
    float SpawnRate = 20.f;
    UPROPERTY()
    float Speed = 1.f;
    UPROPERTY()
    float Scale = 1.f;
};

struct FPreviewEffectParams
{
    UPROPERTY()
    FLinearColor Color = FLinearColor(1, 1, 1, 0.5);
    UPROPERTY()
    float UP_Z = 1.f;
    UPROPERTY()
    float UP_Speed = 1.f;
    UPROPERTY()
    FLinearColor ZSHZ_Color = FLinearColor(1, 1, 1, 0);
    UPROPERTY()
    float EQ_Switch = 0.f;
};

UENUM()
enum EFlightFxGroup
{
    Front,
    Back,
    AlwaysOn
};

// Move to FXComponent
struct FDirectionalFxSlot
{
    UPROPERTY(EditDefaultsOnly, Category=CommandCenter|Effect)
    FName SocketName = NAME_None;
    UPROPERTY(EditDefaultsOnly, Category=CommandCenter|Effect)
    EFlightFxGroup FlightGroup = EFlightFxGroup::AlwaysOn;
    UPROPERTY()
    UNiagaraComponent Component;
    bool bActive = false;
};

UENUM()
enum ECommandCenterState
{
    CCInactive,
    CCGrounded,
    CCFlying,
    CCReturning
};

enum ECommandCenterFlightPhase
{
    Ascending,
    Waiting,
    Cruising,
    ReturnLift,
    ReturnDescend
};

USTRUCT()
struct FCommandCenterRepState
{
    UPROPERTY()
    ECommandCenterState State = ECommandCenterState::CCInactive;
    UPROPERTY()
    FVector Destination = FVector::ZeroVector;
};

event void FOnCommandCenterStateChanged(ECommandCenterState NewState, FVector Destination);
event void FOnCommandCenterStackChanged(int32 NewStackCount);
event void FOnCommandCenterPreviewParamsChanged(const FPreviewEffectParams& Params);
event void FOnCommandCenterTick(float DeltaSeconds);

// Exist only in server, could implement ILyraTeamAgentInterface to identify team
class ANeonCommandCenterAS : ANeonCommandCenter
{
    default bAlwaysRelevant = true;
    default bReplicates = true;

    UPROPERTY(DefaultComponent)
    UCommandCenterFxComponent CommandCenterFxComponent;

    //xc 雷达蒙太奇相关
    UPROPERTY(EditDefaultsOnly, Category=CommandCenter|Radio)
    UAnimMontage RadioMontage;
    UPROPERTY(EditDefaultsOnly, Category=CommandCenter|Radio)
    UAnimMontage RadioBackMontage;

    UFUNCTION()
    ACharacter GetOwningCharacter() const
    {
        if (IsValid(OwningPlayerState))
        {
            // 常见：PS -> Pawn -> Character
            auto Pawn = OwningPlayerState.GetPawn();
            return Cast<ACharacter>(Pawn);
        }
        return Cast<ACharacter>(GetOwner());
    }

    bool IsOwningCharacterAlive() const
    {
        ANeonCharacterBase NeonCharacter = Cast<ANeonCharacterBase>(GetOwningCharacter());
        return IsValid(NeonCharacter) && NeonCharacter.IsAlive();
    }
    void PlayMontageOnOwningCharacter(UAnimMontage Montage)
    {
        if (!IsValid(Montage)) return;

        auto World = GetWorld();
        if (!IsValid(World) || World.GetNetMode() == ENetMode::NM_DedicatedServer)
            return; // DS 不播动画

        ACharacter Ch = GetOwningCharacter();
        if (!IsValid(Ch)) return;
        
        // 用 Character 的 PlayAnimMontage
        Ch.PlayAnimMontage(Montage);
    }
    //xc end

    /* ==== 扫描相关 ==== */
    UPROPERTY(EditDefaultsOnly, Category=CommandCenter|Scan)
    TArray<ECollisionChannel> CollisionChannels;
    default CollisionChannels.Add(ECollisionChannel::ECC_Pawn);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=CommandCenter|Scan)
	int32 Range;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=CommandCenter|Scan)
	float ScanRate;
    
    // TODO: set buff?
    UPROPERTY(EditDefaultsOnly, Category=CommandCenter|Scan)
    FBuffConfig BuffConfig;
    default BuffConfig.Duration = 600.f;
    default BuffConfig.MaxStacks = 4.f;

    FTimerHandle ScanTimerHandle;
    UPROPERTY(ReplicatedUsing = OnRep_StackCount, ReplicationPushModel, BlueprintHidden)
    int32 StackCount = 0;
    TSet<AActor> CurrentTargets;

    /* ==== 飞行相关 ==== */
    // 飞行途中的速度
    UPROPERTY(EditDefaultsOnly, Category=CommandCenter)
    UCurveFloat FlySpeedCurve;
    // 飞行途中最大速度，会乘上FlySpeedCurve的值
    UPROPERTY(EditDefaultsOnly, Category=CommandCenter)
    float MaxFlySpeed = 600.f;
    // 起飞速度
    UPROPERTY(EditDefaultsOnly, Category=CommandCenter)
    float LiftSpeed = 600.f;
    // 起飞高度
    UPROPERTY(EditDefaultsOnly, Category=CommandCenter)
    float LiftDistance = 200.f;
    // 在空中停留时间
    UPROPERTY(EditDefaultsOnly, Category=CommandCenter)
    float WaitTime = 1.f;
    // 旋转平滑速度
    UPROPERTY(EditDefaultsOnly, Category=CommandCenter)
    float RotationInterpSpeed = 6.f;
    // 飞行结束目标大小，在恢复原状之后会变回来
    UPROPERTY(EditDefaultsOnly, Category=CommandCenter)
    FVector MeshTargetScale = FVector(2.f, 2.f, 2.f);
    // 变大的速度
    UPROPERTY(EditDefaultsOnly, Category=CommandCenter)
    float MeshScaleInterpSpeed = 0.5f;

    // 返航起飞高度
    UPROPERTY(EditDefaultsOnly, Category=CommandCenter|Return)
    float ReturnLiftDistance = 4000.f;
    // 返航起飞速度
    UPROPERTY(EditDefaultsOnly, Category=CommandCenter|Return)
    float ReturnLiftSpeed = 1500.f;
    // 返航降落初始高度
    UPROPERTY(EditDefaultsOnly, Category=CommandCenter|Return)
    float ReturnLandingDistance = 2000.f;
    // 返航降落速度
    UPROPERTY(EditDefaultsOnly, Category=CommandCenter|Return)
    float ReturnLandingSpeed = 1000.f;

    // 尾气变化阈值
    UPROPERTY(EditDefaultsOnly, Category=CommandCenter)
    float SpeedDeltaEpsilon = 1.f;
    
    private FVector LiftLocation;
    private FVector CruiseTarget;
    private float FlySegmentDistance = 0.f;
    private float FlightStateElapsed = 0.f;
    private ECommandCenterFlightPhase FlightPhase = ECommandCenterFlightPhase::Ascending;
    private FVector ReturnLiftTarget;
    private float LandingSwayTime = 0.f;
    private FVector LandingSwayLocationNoiseSeed;
    private FVector LandingSwayRotationNoiseSeed;
    private FVector LandingSwayBaseLocation;
    private FRotator LandingSwayBaseRotation;
    private ECommandCenterState LastAppliedState = ECommandCenterState::CCInactive;
    private FVector LastAppliedDestination = FVector::ZeroVector;
    private bool bClientPendingMoving = false;

    /* ==== 状态标志 ==== */
    UPROPERTY(ReplicatedUsing = OnRep_CCState, ReplicationPushModel)
    FCommandCenterRepState CCState;
    UPROPERTY(ReplicatedUsing = OnRep_OwningPlayerState)
    APlayerState OwningPlayerState;

    FOnCommandCenterStateChanged OnCommandCenterStateChanged;
    FOnCommandCenterStackChanged OnStackChanged;
    FOnCommandCenterPreviewParamsChanged OnPreviewParamsChanged;
    FOnCommandCenterTick OnCommandCenterTick;

    /* ==== 特效资产 ==== */
    // Scan FX
    UPROPERTY(EditDefaultsOnly, Category=CommandCenter|Effect)
    UNiagaraSystem ScanEffect;
    UPROPERTY(EditDefaultsOnly, Category=CommandCenter|Effect)
    FVector ScanEffectOffset = FVector(0.f, 0.f, 0.f);

    // 预瞄特效（常驻会变大）
    UPROPERTY(EditDefaultsOnly, Category=CommandCenter|Effect)
    UNiagaraSystem PreviewEffect;
    float PreviewBaseScale = 1.f;
    UPROPERTY(EditDefaultsOnly, Category=CommandCenter|Effect)
    float PreviewTargetScale = 2.f;
    UPROPERTY(EditDefaultsOnly, Category=CommandCenter|Effect)
    float PreviewGrowDuration = 1.f;

    // 飞行方向特效
    UPROPERTY(EditDefaultsOnly, Category=CommandCenter|Effect)
    UNiagaraSystem DirectionalSpeedEffect;
    UPROPERTY(EditDefaultsOnly, Category=CommandCenter|Effect, meta=(TitleProperty="SocketName"))
    TArray<FDirectionalFxSlot> DirectionalFxSlots;
    // 头部特效
    UPROPERTY(EditDefaultsOnly, Category=CommandCenter|Effect)
    UNiagaraSystem HeadEffect;
    UPROPERTY(EditDefaultsOnly, Category=CommandCenter|Effect)
    FVector HeadLoc(0, 0, -8.f);
    UPROPERTY(EditDefaultsOnly, Category=CommandCenter|Effect)
    FName HeadBoneName = n"neck_01";
    UPROPERTY(EditDefaultsOnly, Category=CommandCenter|Effect)
    FName HeadSocketName = n"head_Socket";

    /* ==== Sway Setting ==== */
    // 摇摆位移振幅
    UPROPERTY(EditDefaultsOnly, Category=CommandCenter|Sway)
    FVector LandingSwayLocationAmplitude = FVector(5, 5, 5);
    // 摇摆角度振幅
    UPROPERTY(EditDefaultsOnly, Category=CommandCenter|Sway)
    FRotator LandingSwayRotationAmplitude = FRotator(2.f, 2.f, 2.f);
    // 摇摆速度
    UPROPERTY(EditDefaultsOnly, Category=CommandCenter|Sway)
    float LandingSwayNoiseSpeed = 0.6f;
    // 切换前后特效的时间间隔范围
    UPROPERTY(EditDefaultsOnly, Category=CommandCenter|Sway)
    float FrontBackToggleMinInterval = 0.2f;
    UPROPERTY(EditDefaultsOnly, Category=CommandCenter|Sway)
    float FrontBackToggleMaxInterval = 0.6f;
    UPROPERTY(EditDefaultsOnly, Category=CommandCenter|Sway)
    int32 MaxActiveSlot = 1;

    /* ==== Q3 AI Manager, for destroy AIs ==== */
    UPROPERTY(BlueprintReadWrite)
    AActor AIManager;

    /* ==== Audios ==== */
    UPROPERTY(EditAnywhere, Category="Audio|CC")
	UAkAudioEvent FlyStartAudio;
    UPROPERTY(EditAnywhere, Category="Audio|CC")
	UAkAudioEvent FlyLoopAudio;
    UPROPERTY(EditAnywhere, Category="Audio|CC")
	UAkAudioEvent FlyEndAudio;
    UPROPERTY(EditAnywhere, Category="Audio|CC")
	UAkAudioEvent NiagaraLoopAudio;
    UPROPERTY(EditAnywhere, Category="Audio|CC")
	UAkAudioEvent NiagaraStopAudio;
    // Mutually Exclusive with LineRedLoopAudio
    UPROPERTY(EditAnywhere, Category="Audio|CC")
	UAkAudioEvent LineWhiteLoopAudio;
    UPROPERTY(EditAnywhere, Category="Audio|Q1")
	UAkAudioEvent LineTransitionAudio;
    UPROPERTY(EditAnywhere, Category="Audio|Q1")
	UAkAudioEvent LineRedLoopAudio;
    UPROPERTY(EditAnywhere, Category="Audio|Voice")
	UAkAudioEvent CCReleaseVoice;

    // Params
    UPROPERTY()
    FPreviewEffectParams DefaultPreviewParams;
    UPROPERTY()
    FPreviewEffectParams Q1PreviewParams;

    UPROPERTY()
    TMap<int32, FScanEffectParams> StackEffectSpeedMap;


    // 到地面Z轴高度
    UPROPERTY(EditDefaultsOnly, Category=CommandCenter)
    float ZHeight = 165.f;


    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        if (IsValid(CommandCenterFxComponent))
        {
            CommandCenterFxComponent.Initialize(this);
        }

        // 初始隐藏+不扫描, 不需要同步
        ApplyRepState(CCState, true);

        // 尝试注册CC到客户端子系统，但是因为PS可能还没复制过来，所以在OnRep_OwningPlayerState里处理
        if (!HasAuthority())
        {
            TryRegisterClientCommandCenter();
        }

        PreloadAllAudioEvents();
        if (IsValid(CommandCenterFxComponent))
        {
            CommandCenterFxComponent.PreSpawnDirectionalEffects();
        }

        SetGenericTeamId(NeonAbilitySystem::GetTeamIDFromActor(GetOwner()));
        SetNetDormancy(ENetDormancy::DORM_DormantAll);
    }

    // C++调用
    UFUNCTION(BlueprintOverride)
    bool IsCommandCenterActive() const
    {
        return CCState.State == ECommandCenterState::CCGrounded;
    }

    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaSeconds)
    {
        TickCommandCenterState(DeltaSeconds);
        OnCommandCenterTick.Broadcast(DeltaSeconds);
        TickGroundSway(DeltaSeconds);
    }

    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {
        if (!HasAuthority())
        {
            UnregisterClientCommandCenter();
        }
    }

    // 只有服务器会执行，所以需要同步
    UFUNCTION(BlueprintOverride)
    void OnServerDestroyed()
    {
        ServerStartReturnToHead();
    }

    UFUNCTION(Server)
    void ServerStartReturnToHead()
    {
        if (!HasAuthority())
        {
            return;
        }

        // 死亡时直接设为Inactive
        if (!IsOwningCharacterAlive())
        {
            FCommandCenterRepState NewState = CCState;
            NewState.State = ECommandCenterState::CCInactive;
            SetRepState(NewState);
            return;
        }

        FCommandCenterRepState NewState = CCState;
        NewState.State = ECommandCenterState::CCReturning;
        SetRepState(NewState);
    }

    UFUNCTION()
    private void OnRep_CCState()
    {
        if (!HasAuthority())
        {
            bool bPendingGrounded = (LastAppliedState == ECommandCenterState::CCFlying && CCState.State == ECommandCenterState::CCGrounded);
            bool bPendingInactive = (LastAppliedState == ECommandCenterState::CCReturning && CCState.State == ECommandCenterState::CCInactive);
            if (bPendingGrounded || bPendingInactive)
            {
                bClientPendingMoving = true;
                return;
            }
        }

        bClientPendingMoving = false;
        ApplyRepState(CCState);
    }

    UFUNCTION()
    private void OnRep_OwningPlayerState()
    {
        TryRegisterClientCommandCenter();
    }

    UFUNCTION(BlueprintOverride)
    bool IsAliveAS() const
    {
        return CCState.State == ECommandCenterState::CCGrounded;
    }
    
    UFUNCTION(Server)
    void ServerStartFlyTo(const FVector& Destination)
    {
        if (!HasAuthority())
        {
            return;
        }

        FCommandCenterRepState NewState;
        NewState.State = ECommandCenterState::CCFlying;
        NewState.Destination = Destination;
        SetRepState(NewState);
    }

    /* ==== 状态控制 ==== */
    private void SetRepState(const FCommandCenterRepState& NewState)
    {
        if (!HasAuthority())
        {
            return;
        }

        ECommandCenterState OldState = CCState.State;
        CCState = NewState;
        UNetPushModelHelpers::MarkPropertyDirty(this, n"CCState");
        FlushNetDormancy();

        if (OldState != CCState.State)
        {
            HandleServerStateChange(OldState, CCState.State);
        }

        ApplyRepState(CCState);
    }

    private void HandleServerStateChange(ECommandCenterState OldState, ECommandCenterState NewState)
    {
        bool bWasActive = (OldState == ECommandCenterState::CCGrounded);
        bool bIsActive = (NewState == ECommandCenterState::CCGrounded);
        if (bWasActive == bIsActive)
        {
            return;
        }

        CurrentTargets = TSet<AActor>();
        SetStackCountInternal(0);

        UNeonCommandCenterSubsystem Subsystem = UNeonCommandCenterSubsystem::Get();
        if (IsValid(Subsystem))
        {
            Subsystem.UpdateCCStackValue(this, 0);
        }

        // Q3: when head is not active, destroy all AIs it spawned (Server only)
        if (!bIsActive && IsValid(AIManager))
        {
            OnDestroyAIManager(AIManager);
        }
    }

    private void ApplyRepState(const FCommandCenterRepState& NewState, bool bForce = false)
    {
        ECommandCenterState OldState = LastAppliedState;
        ECommandCenterState NextState = NewState.State;

        if (!bForce && OldState == NextState)
        {
            if (ShouldRefreshStateRuntime(NewState))
            {
                RefreshStateRuntime(NewState, OldState);
                FinalizeAppliedState(NewState);
            }
            return;
        }

        ExitState(OldState);
        SetPresentationForState(NextState);
        InitStateRuntime(NewState, OldState);
        EnterState(NewState, OldState);
        FinalizeAppliedState(NewState);
    }

    private bool ShouldRefreshStateRuntime(const FCommandCenterRepState& NewState) const
    {
        if (LastAppliedState != NewState.State)
        {
            return false;
        }

        if (NewState.State == ECommandCenterState::CCFlying)
        {
            return !NewState.Destination.Equals(LastAppliedDestination);
        }

        if (NewState.State == ECommandCenterState::CCReturning)
        {
            return true;
        }

        return false;
    }

    private void RefreshStateRuntime(const FCommandCenterRepState& NewState, ECommandCenterState OldState)
    {
        switch (NewState.State)
        {
            case ECommandCenterState::CCFlying:
                RefreshFlyingRuntime(NewState);
                break;
            default:
                break;
        }
    }

    private void ExitState(ECommandCenterState OldState)
    {
        switch (OldState)
        {
            case ECommandCenterState::CCGrounded:
                StopScan();
                StopGroundSway();
                break;
            default:
                break;
        }
    }

    // 表现
    private void SetPresentationForState(ECommandCenterState NewState)
    {
        switch (NewState)
        {
            case ECommandCenterState::CCInactive:
                SetActorHiddenInGame(true);
                SetActorTickEnabled(false);
                SetActorEnableCollision(false);
                break;
            case ECommandCenterState::CCGrounded:
                SetActorHiddenInGame(false);
                SetActorTickEnabled(true);
                SetActorEnableCollision(true);
                StartScan();
                StartGroundSway();
                break;
            case ECommandCenterState::CCFlying:
            case ECommandCenterState::CCReturning:
                SetActorHiddenInGame(false);
                SetActorTickEnabled(true);
                SetActorEnableCollision(false);
                break;
            default:
                break;
        }
    }

    private void InitStateRuntime(const FCommandCenterRepState& NewState, ECommandCenterState OldState)
    {
        switch (NewState.State)
        {
            case ECommandCenterState::CCInactive:
                {
                    auto Character = GetOwningCharacter();
                    if (IsValid(Character) && IsValid(Character.Mesh))
                    {
                        Character.Mesh.UnHideBoneByName(HeadBoneName);
                    }
                }
                break;
            case ECommandCenterState::CCGrounded:
                if (HasAuthority())
                {
                    CurHP = MaxHP;
                }
                break;
            case ECommandCenterState::CCFlying:
                InitFlyingRuntime(NewState, OldState);
                break;
            case ECommandCenterState::CCReturning:
                InitReturningRuntime();
                break;
            default:
                break;
        }
    }

    private void EnterState(const FCommandCenterRepState& NewState, ECommandCenterState OldState)
    {
        switch (NewState.State)
        {
            case ECommandCenterState::CCFlying:
                PlayMontageOnOwningCharacter(RadioMontage);
                break;
            case ECommandCenterState::CCReturning:
                PlayMontageOnOwningCharacter(RadioBackMontage);
                break;
            default:
                break;
        }

        FVector Destination = (NewState.State == ECommandCenterState::CCFlying) ? NewState.Destination : FVector::ZeroVector;
        OnCommandCenterStateChanged.Broadcast(NewState.State, Destination);
        NotifyActiveStateChanged();
    }

    private void InitFlyingRuntime(const FCommandCenterRepState& NewState, ECommandCenterState OldState)
    {
        ACharacter Character = GetOwningCharacter();
        if (IsValid(Character) && IsValid(Character.Mesh))
        {
            Character.Mesh.HideBoneByName(HeadBoneName, EPhysBodyOp::PBO_None);
        }

        FTransform StartTransform = GetActorTransform();
        // 只有从地面起飞才更新起始位置
        if (OldState == ECommandCenterState::CCInactive && IsValid(Character) && IsValid(Character.Mesh))
        {
            StartTransform = Character.Mesh.GetSocketTransform(HeadSocketName);
        }

        FVector StartLocation = StartTransform.GetLocation();
        FVector InLiftLocation = StartLocation + FVector(0.f, 0.f, LiftDistance);
        StartFly(StartTransform, InLiftLocation, NewState.Destination);
    }

    private void RefreshFlyingRuntime(const FCommandCenterRepState& NewState)
    {
        CruiseTarget = NewState.Destination + FVector(0.f, 0.f, ZHeight);
        FlySegmentDistance = LiftLocation.Distance(CruiseTarget);
    }

    private void InitReturningRuntime()
    {
        ReturnLiftTarget = GetActorLocation() + FVector(0.f, 0.f, ReturnLiftDistance);
        FlightPhase = ECommandCenterFlightPhase::ReturnLift;
    }

    private void FinalizeAppliedState(const FCommandCenterRepState& NewState)
    {
        LastAppliedState = NewState.State;
        LastAppliedDestination = (NewState.State == ECommandCenterState::CCFlying) ? NewState.Destination : FVector::ZeroVector;
        if (!HasAuthority())
        {
            bClientPendingMoving = false;
        }
    }

    // 蓝图事件
    UFUNCTION(BlueprintEvent)
    void OnDestroyAIManager(AActor Actor) {}

// #region   /* ==== 扫描控制 ==== */
    protected void StartScan()
    {
        if (!HasAuthority()) return;
        ScanTimerHandle = System::SetTimerByName(this, n"ScanCallBack", ScanRate, true);
    }

    protected void StopScan()
    {
        if (!HasAuthority()) return;
        System::ClearAndInvalidateTimerHandle(ScanTimerHandle);
    }

    // 扫描回调
    UFUNCTION()
    protected void ScanCallBack()
    {
        int NewStackCount = 0;
        TArray<AActor> OutActors;
        TSet<AActor>  NewTargets;
        TArray<AActor> IgnoreActors;

        NeonScan::ScanWorldActors(this, GetActorLocation(), Range, CollisionChannels, IgnoreActors, OutActors);

        for (auto Actor : OutActors)
        {
            auto Character = Cast<ANeonCharacterBase>(Actor);
            
            if (IsValid(Character))
            {
                // 队友
                if (NeonAbilitySystem::IsTeamIdEqual(NeonAbilitySystem::GetTeamIDFromActor(Character), GetGenericTeamId()))
                {
                    NewStackCount++;
                    if (IsValid(Character.GetController()))
                    {
                        NewTargets.Add(Character);
                    }
                }
                else // 敌人
                {

                }
            }
        }

        // Print("New stack " + NewStackCount + " Current stack " + StackCount);

        UNeonCommandCenterSubsystem Subsystem = UNeonCommandCenterSubsystem::Get();
        if (NewStackCount != StackCount)
        {
            SetStackCountInternal(NewStackCount);
            if (IsValid(Subsystem))
            {
                Subsystem.UpdateCCStackValue(this, StackCount);
            }
        }

        TSet<AActor> TargetsToAdd;
        TSet<AActor> TargetsToRemove;
        NeonScan::FindDifferenceActors(CurrentTargets, NewTargets, TargetsToAdd, TargetsToRemove);
        CurrentTargets = NewTargets;

        for (auto Target : TargetsToAdd)
        {
            if (IsValid(Subsystem))
            {
                Subsystem.UpdatePlayerCCRelation(this, Target, true);
            }
        }

        for (auto Target : TargetsToRemove)
        {
            if (IsValid(Subsystem))
            {
                Subsystem.UpdatePlayerCCRelation(this, Target, false);
            }
        }
    }

    protected void SetStackCountInternal(int32 NewStackCount)
    {
        if (!HasAuthority() || StackCount == NewStackCount)
        {
            return;
        }

        StackCount = NewStackCount;
        UNetPushModelHelpers::MarkPropertyDirty(this, n"StackCount");
        FlushNetDormancy();
    }

    UFUNCTION()
    protected void OnRep_StackCount()
    {
        OnStackCountChanged(StackCount);
    }

    protected void OnStackCountChanged(int32 NewStackCount)
    {
        OnStackChanged.Broadcast(NewStackCount);
    }
// #endregion

// #region ==== 飞行控制 ==== 
    protected void StartFly(const FTransform& InitialTransform, const FVector& InLiftLocaiton, const FVector& PointB)
    {
        // TODO yk
        SetActorLocation(InitialTransform.GetLocation());
        FRotator Rotation = InitialTransform.GetRotation().Rotator();
        SetActorRotation(Rotation);
        
        LiftLocation = InLiftLocaiton;
        CruiseTarget = PointB + FVector(0.f, 0.f, ZHeight);
        FlySegmentDistance = LiftLocation.Distance(CruiseTarget);

        FlightPhase = ECommandCenterFlightPhase::Ascending;
        FlightStateElapsed = 0.f;
    }

    // Tick 到目标, 根据曲线速度
    private bool TickMoveToTarget(const FVector& Target, float DeltaTime, bool bUpdateDirectionalEffects, float OverrideSpeed = -1.f)
    {
        FVector CurrentLocation = GetActorLocation();
        FVector Direction = Target - CurrentLocation;
        float DistanceToTarget = Direction.Size();

        if (DistanceToTarget == 0.f)
        {
            return true;
        }

        Direction.Normalize();
        float CurrentSpeed = (OverrideSpeed > 0.f) ? OverrideSpeed : GetCurrentFlightSpeed(CurrentLocation);
        if (bUpdateDirectionalEffects)
        {
            if (IsValid(CommandCenterFxComponent))
            {
                CommandCenterFxComponent.UpdateDirectionalFlightEffects(CurrentSpeed, DeltaTime);
            }
        }

        if (DeltaTime <= 0.f)
        {
            return false;
        }

        float Step = CurrentSpeed * DeltaTime;
        if (DistanceToTarget <= Step)
        {
            SetActorLocation(Target);
            return true;
        }

        SetActorLocation(CurrentLocation + Direction * Step);
        return false;
    }

    // 上升阶段朝向目标
    private void TickFaceRotation(const FRotator& TargetRotation, float DeltaTime)
    {
        if (DeltaTime <= 0.f)
        {
            return;
        }

        FRotator NewRotation = Math::RInterpTo(GetActorRotation(), TargetRotation, DeltaTime, RotationInterpSpeed);
        SetActorRotation(NewRotation);
    }

    private void ForceFaceRotation(const FRotator& TargetRotation)
    {
        SetActorRotation(TargetRotation);
    }

    private FRotator GetLookAtRotationToDestination() const
    {
        FVector TargetLocation = CruiseTarget;
        FVector CurrentLocation = GetActorLocation();
        if (CurrentLocation.Distance(TargetLocation) <= 0.f)
        {
            return GetActorRotation();
        }

        FRotator TargetRotation = Neon::FindLookAtRotation(CurrentLocation, TargetLocation);
        TargetRotation.Pitch = 0.f;
        TargetRotation.Roll = 0.f;
        return TargetRotation;
    }

    private ECommandCenterState GetSimulatedState() const
    {
        if (!HasAuthority() && bClientPendingMoving)
        {
            return LastAppliedState;
        }

        return CCState.State;
    }

    protected void TickCommandCenterState(float DeltaTime)
    {
        ECommandCenterState SimulatedState = GetSimulatedState();
        if (SimulatedState == ECommandCenterState::CCFlying)
        {
            switch (FlightPhase)
            {
                case ECommandCenterFlightPhase::Ascending:
                    if (TickMoveToTarget(LiftLocation, DeltaTime, false))
                    {
                        FlightPhase = ECommandCenterFlightPhase::Waiting;
                        FlightStateElapsed = 0.f;
                    }
                    TickFaceRotation(GetLookAtRotationToDestination(), DeltaTime);
                    break;
                case ECommandCenterFlightPhase::Waiting:
                    FlightStateElapsed += DeltaTime;
                    if (FlightStateElapsed >= WaitTime)
                    {
                        FlightPhase = ECommandCenterFlightPhase::Cruising;
                    }
                    TickFaceRotation(GetLookAtRotationToDestination(), DeltaTime);
                    break;
                case ECommandCenterFlightPhase::Cruising:
                    if (TickMoveToTarget(CruiseTarget, DeltaTime, true))
                    {
                        if (HasAuthority())
                        {
                            FCommandCenterRepState NewState = CCState;
                            NewState.State = ECommandCenterState::CCGrounded;
                            SetRepState(NewState);
                        }
                        // client
                        else if (bClientPendingMoving)
                        {
                            ApplyRepState(CCState);
                        }
                    }
                    ForceFaceRotation(GetLookAtRotationToDestination());
                    break;
                default:
                    break;
            }
            return;
        }

        if (SimulatedState == ECommandCenterState::CCReturning)
        {
            // 角色死亡那就直接消失
            if (!IsOwningCharacterAlive())
            {
                if (HasAuthority())
                {
                    FCommandCenterRepState NewState = CCState;
                    NewState.State = ECommandCenterState::CCInactive;
                    SetRepState(NewState);
                }
                else if (bClientPendingMoving)
                {
                    ApplyRepState(CCState);
                }
                return;
            }

            switch (FlightPhase)
            {
                case ECommandCenterFlightPhase::ReturnLift:
                    if (TickMoveToTarget(ReturnLiftTarget, DeltaTime, false, ReturnLiftSpeed))
                    {
                        FVector ReturnHeadTarget = GetActorLocation();
                        ACharacter ReturnCharacter = GetOwningCharacter();
                        if (IsValid(ReturnCharacter) && IsValid(ReturnCharacter.Mesh))
                        {
                            FTransform HeadTransform = ReturnCharacter.Mesh.GetSocketTransform(HeadSocketName);
                            ReturnHeadTarget = HeadTransform.GetLocation();
                        }

                        FVector ReturnLandingTarget = ReturnHeadTarget + FVector(0.f, 0.f, ReturnLandingDistance);
                        SetActorLocation(ReturnLandingTarget);
                        FlightPhase = ECommandCenterFlightPhase::ReturnDescend;
                    }
                    break;
                case ECommandCenterFlightPhase::ReturnDescend:
                    {
                        FVector ReturnHeadTarget = GetActorLocation();
                        ACharacter ReturnCharacter = GetOwningCharacter();
                        if (IsValid(ReturnCharacter) && IsValid(ReturnCharacter.Mesh))
                        {
                            FTransform HeadTransform = ReturnCharacter.Mesh.GetSocketTransform(HeadSocketName);
                            ReturnHeadTarget = HeadTransform.GetLocation();
                            ForceFaceRotation(HeadTransform.GetRotation().Rotator());
                        }

                        if (TickMoveToTarget(ReturnHeadTarget, DeltaTime, true, ReturnLandingSpeed))
                        {
                            if (IsValid(ReturnCharacter) && IsValid(ReturnCharacter.Mesh))
                            {
                                ReturnCharacter.Mesh.UnHideBoneByName(HeadBoneName);
                            }

                            if (IsValid(CommandCenterFxComponent))
                            {
                                CommandCenterFxComponent.SetHeadEffectActive(false);
                            }

                            if (HasAuthority())
                            {
                                FCommandCenterRepState NewState = CCState;
                                NewState.State = ECommandCenterState::CCInactive;
                                SetRepState(NewState);
                            }
                            else if (bClientPendingMoving)
                            {
                                ApplyRepState(CCState);
                            }
                        }
                    }
                    break;
                default:
                    break;
            }
        }
    }

    // Notify Subsystem
    void NotifyActiveStateChanged()
    {
        UNeonCommandCenterSubsystem CommandCenterSubsystem = UNeonCommandCenterSubsystem::Get();
        if (IsValid(CommandCenterSubsystem))
        {
            CommandCenterSubsystem.NotifyCommandCenterActive(this, CCState.State == ECommandCenterState::CCGrounded);
        }
    }
// #endregion

// #region  /* ==== 特效控制 ==== */
    // 设置你想要的Params
    void SetPreviewEffectParams(const FPreviewEffectParams& Params)
    {
        OnPreviewParamsChanged.Broadcast(Params);
    }

    // 设置为默认预瞄特效参数
    UFUNCTION(NetMulticast, Unreliable)
    void SetDefaultPreviewEffect()
    {
        if (IsValid(CommandCenterFxComponent))
        {
            CommandCenterFxComponent.ApplyDefaultPreviewEffect();
        }
    }

    // 设置为Q1预瞄特效参数
    UFUNCTION(NetMulticast, Unreliable)
    void SetBombardCommandCenterPreviewEffect()
    {
        if (IsValid(CommandCenterFxComponent))
        {
            CommandCenterFxComponent.ApplyBombardCommandCenterPreviewEffect();
        }
    }

    void PreloadAudioEvent(TSoftObjectPtr<UAkAudioEvent> AkEvent)
    {
        if (!AkEvent.IsNull() && AkEvent.IsPending())
        {
            AkEvent.LoadAsync(FOnSoftObjectLoaded());
        }
    }

    void PreloadAllAudioEvents()
    {
        PreloadAudioEvent(FlyStartAudio);
        PreloadAudioEvent(FlyLoopAudio);
        PreloadAudioEvent(FlyEndAudio);
        PreloadAudioEvent(NiagaraLoopAudio);
        PreloadAudioEvent(NiagaraStopAudio);
        PreloadAudioEvent(LineWhiteLoopAudio);
        PreloadAudioEvent(LineTransitionAudio);
        PreloadAudioEvent(LineRedLoopAudio);
        PreloadAudioEvent(CCReleaseVoice);
    }

// #endregion

// #region Sway
    // Cache the base location and start sway
    private void StartGroundSway()
    {
        LandingSwayTime = 0.f;
        LandingSwayLocationNoiseSeed = FVector(
            Math::RandRange(-1000.f, 1000.f),
            Math::RandRange(-1000.f, 1000.f),
            Math::RandRange(-1000.f, 1000.f));
        LandingSwayRotationNoiseSeed = FVector(
            Math::RandRange(-1000.f, 1000.f),
            Math::RandRange(-1000.f, 1000.f),
            Math::RandRange(-1000.f, 1000.f));
        LandingSwayBaseLocation = GetActorLocation();
        LandingSwayBaseRotation = GetActorRotation();
    }

    // restore to base location
    private void StopGroundSway()
    {
        if (!LandingSwayBaseLocation.IsZero())
        {
            SetActorLocation(LandingSwayBaseLocation);
            SetActorRotation(LandingSwayBaseRotation);
        }
    }

    // 只有在Grounded才摇摆
    private void TickGroundSway(float DeltaSeconds)
    {
        if (GetSimulatedState() != ECommandCenterState::CCGrounded)
        {
            return;
        }

        LandingSwayTime += DeltaSeconds;
        float NoiseTime = LandingSwayTime * LandingSwayNoiseSpeed;
        FVector LocationOffset = FVector(
            LandingSwayLocationAmplitude.X * Math::PerlinNoise1D(NoiseTime + LandingSwayLocationNoiseSeed.X),
            LandingSwayLocationAmplitude.Y * Math::PerlinNoise1D(NoiseTime + LandingSwayLocationNoiseSeed.Y),
            LandingSwayLocationAmplitude.Z * Math::PerlinNoise1D(NoiseTime + LandingSwayLocationNoiseSeed.Z));
        FRotator RotationOffset = FRotator(
            LandingSwayRotationAmplitude.Pitch * Math::PerlinNoise1D(NoiseTime + LandingSwayRotationNoiseSeed.X),
            LandingSwayRotationAmplitude.Yaw * Math::PerlinNoise1D(NoiseTime + LandingSwayRotationNoiseSeed.Y),
            LandingSwayRotationAmplitude.Roll * Math::PerlinNoise1D(NoiseTime + LandingSwayRotationNoiseSeed.Z));
        SetActorLocation(LandingSwayBaseLocation + LocationOffset);

        FRotator NewRotation = LandingSwayBaseRotation;
        NewRotation.Pitch += RotationOffset.Pitch;
        NewRotation.Yaw += RotationOffset.Yaw;
        NewRotation.Roll += RotationOffset.Roll;
        SetActorRotation(NewRotation);
    }
// #endregion

// #region 方向特效
    // Get Speed based on the curve
    private float GetCurrentFlightSpeed(const FVector& CurrentLocation) const
    {
        float CurrentSpeed = LiftSpeed;
        if (GetSimulatedState() == ECommandCenterState::CCFlying)
        {
            if (IsValid(FlySpeedCurve) && FlySegmentDistance > 0.f)
            {
                float RemainingDistance = CruiseTarget.Distance(CurrentLocation);
                float CurveAlpha = Math::Clamp(1.f - (RemainingDistance / FlySegmentDistance), 0.f, 1.f);
                CurrentSpeed = FlySpeedCurve.GetFloatValue(CurveAlpha) * MaxFlySpeed;
            }
        }

        return CurrentSpeed;
    }

// #endregion

// #region Cleanup
    void TryRegisterClientCommandCenter()
    {
        if (HasAuthority())
        {
            return;
        }

        if (!IsValid(OwningPlayerState))
        {
            return;
        }

        UNeonCommandCenterSubsystem CommandCenterSubsystem = UNeonCommandCenterSubsystem::Get();
        if (IsValid(CommandCenterSubsystem))
        {
            CommandCenterSubsystem.RegisterClientCommandCenter(OwningPlayerState, this);
        }
    }

    void UnregisterClientCommandCenter()
    {
        if (HasAuthority())
        {
            return;
        }

        UNeonCommandCenterSubsystem CommandCenterSubsystem = UNeonCommandCenterSubsystem::Get();
        if (IsValid(CommandCenterSubsystem))
        {
            CommandCenterSubsystem.UnregisterClientCommandCenter(this);
        }
    }
// #endregion
};
