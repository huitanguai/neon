enum EDecalType
{
    // 地面烧焦贴花 无伤害检查
    Scorched,
    // 玩家周围的地面火焰贴花 有伤害检查
    CentricFlamez,
    // 随机地面火焰贴花 有伤害检查
    RandomFlamez
}


// 定义贴花的视觉状态
enum EDecalVisualState
{
    Hidden,     // 完全隐藏
    FadingIn,   // 正在渐显
    Visible,    // 完全显示
    FadingOutAndRelocating, // 正在渐隐（准备移动） 用于 RandomFlamez 的自主移动
    FadingOutAndDestroying,  // 正在渐隐（准备销毁，暂未用到但预留）
    PendingRelocation        // 用于 CentricFlamez 的受控移动
}

class AScriptFlamezDecalArea : AActor
{
    access Internal = private;

// #region REGION Properties
    default PrimaryActorTick.bStartWithTickEnabled = true;

    UPROPERTY(DefaultComponent, Category = "Components")
    UDecalComponent FireDecalComponent;

    UPROPERTY(DefaultComponent, Category = "Components")
    UNiagaraComponent FlamezNiagaraComp;

    default FireDecalComponent.DecalSize = FVector(25.f, 50.f, 50.f);
    default FlamezNiagaraComp.SetAutoActivate(true);
    default FlamezNiagaraComp.SetAutoDestroy(false);

    // 贴花类型
    UPROPERTY(VisibleAnywhere)
    EDecalType DecalType;

    UHellFireSkillConfig HellFireSkillConfig;
    UNeonScriptFlamezDecalControllerComponent FireEffectComp;
    int32 GridCellIndex;
    // 贴花原本缩放
    FVector DecalScale;
    // 伤害检测范围
    FVector BoxOverlapExtent;
    // 检查被灼烧时间间隔 
    float CheckBurnedCharactersInterval = 0.2f;

    // 动态材质实例，用于修改透明度参数
    UMaterialInstanceDynamic DecalDMI;
    // 材质中控制透明度的参数名称，需要和你的材质一致
    FName FadeParamName = n"Dissolve";
    FName FlickerParamName = n"Time";
    // 当前状态
    EDecalVisualState CurrentVisualState = EDecalVisualState::Hidden;
    // 状态开始的时间戳
    float StateStartTime;
    float FadeDuration = 1.f;
    UCurveFloat FadeCurveFloat;
    bool bHasStartedMovementLoop = false;
    // 用于暂存等待移动的目标位置和旋转
    FVector PayloadLocation;
    FRotator PayloadRotation;
    int TeamID;
// #endregion REGION Properties

// #region REGION Methods
    /** 
     * @brief 初始化配置
     */
    void Initialize(EDecalType InDecalType, UNeonScriptFlamezDecalControllerComponent InFireEffectComp, int32 InGridCellIndex, int InTeamID)
    {
        GridCellIndex = InGridCellIndex;
        DecalType = InDecalType;
        FireEffectComp = InFireEffectComp;
        HellFireSkillConfig = Cast<UHellFireSkillConfig>(LoadObject(nullptr, f"/Game/Gameplay/GAS/Ultimate/HellFire/DA_HellFireSkillConfig"));
        FlamezNiagaraComp.SetAsset(HellFireSkillConfig.FireEffectAreaConfig.FlamezNiagaraEffect);
        CheckBurnedCharactersInterval = HellFireSkillConfig.DamageConfig.CheckBurnedCharactersInterval;
        FadeDuration = Math::RandRange(
            HellFireSkillConfig.FireEffectAreaConfig.FadeDuration * 0.7f,
            HellFireSkillConfig.FireEffectAreaConfig.FadeDuration * 1.3f
        );
        FadeCurveFloat = HellFireSkillConfig.FireEffectAreaConfig.FlameFadeCurveTable;
        TeamID = InTeamID;

        const float BigDecalSize = HellFireSkillConfig.FireEffectAreaConfig.ScorchedDecalSize;
        const float SmallDecalSize = HellFireSkillConfig.FireEffectAreaConfig.GridCellSize;
        if (DecalType == EDecalType::Scorched)
        {
            DecalScale = FVector(BigDecalSize / 50.f, BigDecalSize / 100.f, BigDecalSize / 100.f);
            FireDecalComponent.SetDecalMaterial(HellFireSkillConfig.FireEffectAreaConfig.ScorchedGroundDecalMaterial);
        }
        else if (DecalType == EDecalType::CentricFlamez)
        {
            DecalScale = FVector(SmallDecalSize / 100.f, SmallDecalSize / 100.f, SmallDecalSize / 100.f);
            FireDecalComponent.SetDecalMaterial(HellFireSkillConfig.FireEffectAreaConfig.FlameGroundDecalMaterial);
        }
        else if (DecalType == EDecalType::RandomFlamez)
        {
            DecalScale = FVector(SmallDecalSize / 100.f, SmallDecalSize / 100.f, SmallDecalSize / 100.f);
            FireDecalComponent.SetDecalMaterial(HellFireSkillConfig.FireEffectAreaConfig.FlameGroundDecalMaterial);
        }

        // 在服务器上禁用贴花组件的渲染和激活
        if (System::IsDedicatedServer())
        {
            FireDecalComponent.SetVisibility(false);
            FireDecalComponent.SetDecalMaterial(nullptr);
        }
        else
        {
            FireDecalComponent.SetFadeScreenSize(HellFireSkillConfig.FireEffectAreaConfig.DecalFadeScreenSize);
            DecalDMI = FireDecalComponent.CreateDynamicMaterialInstance();
            // 设置贴花闪烁时间参数
            DecalDMI.SetScalarParameterValue(FlickerParamName, Math::RandRange(HellFireSkillConfig.FireEffectAreaConfig.FlickerDuration * 0.8f, HellFireSkillConfig.FireEffectAreaConfig.FlickerDuration * 1.2f));
            
            SetVisualState(EDecalVisualState::Hidden);
            // 【可选优化】为了更彻底的隐藏，在等待期间可以先把粒子特效也关了
            // 否则虽然地上没贴花，但空中有粒子在烧，看起来会有点怪
            FlamezNiagaraComp.Deactivate();
            // 设置一个定时器，在延迟时间到达后调用新的回调函数开始渐显
            float OptionalInitialDelay = Math::RandRange(HellFireSkillConfig.FireEffectAreaConfig.MinDecalSpawnDelay, HellFireSkillConfig.FireEffectAreaConfig.MaxDecalSpawnDelay);
            System::SetTimer(this, f"BeginInitialFadeIn", OptionalInitialDelay, false);
        }

        // 设置随机缩放和旋转
        SetRandomTransform();
        StartCheckBurnedCharacters();
        // 保底逻辑, 到期销毁自己
        System::SetTimer(this, f"FinishDestroyProcess", HellFireSkillConfig.LifeSpan + 10.f, false);
    }

    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaSeconds)
    {
        // 只有CentricFlamez类型的贴花在专用服务器上处理渐变
        bool bHandleFade = false;
        bHandleFade = (System::IsDedicatedServer() &&  DecalType == EDecalType::CentricFlamez);
        bHandleFade = bHandleFade || Neon::IsClientOrStandalone(this);
        if (!bHandleFade) return;

        float CurrentTime = System::GetGameTimeInSeconds();
        float ElapsedTime = CurrentTime - StateStartTime;
        float Alpha = Math::Clamp(ElapsedTime / FadeDuration, 0.f, 1.f);

        switch (CurrentVisualState)
        {
            case EDecalVisualState::FadingIn:
            {
                UpdateFadeValue(Alpha); // Alpha 从 0 到 1
                if (Alpha >= 1.f)
                {
                    SetVisualState(EDecalVisualState::Visible);
                    if (DecalType == EDecalType::RandomFlamez && !bHasStartedMovementLoop)
                    {
                        bHasStartedMovementLoop = true;
                        TrySetLocToNewRandomCell();
                    }
                }
                break;
            }
            case EDecalVisualState::FadingOutAndRelocating:
            case EDecalVisualState::FadingOutAndDestroying:
            case EDecalVisualState::PendingRelocation:
            {
                UpdateFadeValue(1.f - Alpha); // Alpha 从 1 到 0
                // 注意这里不需要在这里切换状态，
                // 因为状态切换的操作会由 Timer 回调函数来完成
                break;
            }
            case EDecalVisualState::Visible:
            case EDecalVisualState::Hidden:
            default:
                // 静态状态不需要每帧更新材质
                break;
        }
    }

    // 【新增】用于延迟启动首次渐显的定时器回调
    access:Internal
    UFUNCTION()
    void BeginInitialFadeIn()
    {
        // 安全检查：如果在等待期间Actor被销毁了，或者状态因为某种原因变了(比如被强制移动了)，就不执行了
        if (!IsValid(this) || CurrentVisualState != EDecalVisualState::Hidden) return;

        // 正式开始渐显
        SetVisualState(EDecalVisualState::FadingIn);

        // 【可选优化】如果初始化时关掉了粒子，现在要重新打开
        if (!FlamezNiagaraComp.IsActive())
        {
            FlamezNiagaraComp.Activate(true);
        }
    }

    // 【新增 3】更新 DMI 参数的辅助函数
    access:Internal
    void UpdateFadeValue(float TimeAlpha)
    {
        if (DecalDMI == nullptr || FadeCurveFloat == nullptr) return;
        // 使用 CurveFloat 获取实际的 Fade 值
        float FadeValue = FadeCurveFloat.GetFloatValue(TimeAlpha);
        DecalDMI.SetScalarParameterValue(FadeParamName, FadeValue);
    }

    // 【新增 4】切换状态的辅助函数
    access:Internal
    void SetVisualState(EDecalVisualState NewState)
    {
        CurrentVisualState = NewState;
        StateStartTime = System::GetGameTimeInSeconds();

        // 状态进入时的初始化操作
        switch (CurrentVisualState)
        {
            case EDecalVisualState::FadingIn:
                // 确保开始渐显时初始值为0
                UpdateFadeValue(0.f);
                break;
            case EDecalVisualState::Visible:
                // 确保完全显示时值为1
                UpdateFadeValue(1.f);
                break;
            case EDecalVisualState::Hidden:
                // 确保完全隐藏时值为0
                UpdateFadeValue(0.f);
                break;
            default:
                break;
        }
    }

    void SetRandomTransform()
    {
        float RandomScaleFactor = Math::RandRange(HellFireSkillConfig.FireEffectAreaConfig.MinDecalScaleFactor, HellFireSkillConfig.FireEffectAreaConfig.MaxDecalScaleFactor);
        FVector NewDecalScale = DecalScale * RandomScaleFactor * 1.5f;
        // *1.5f是因为贴花是圆形的, 填不满正方形区域
        FireDecalComponent.SetWorldScale3D(NewDecalScale);

        // 生成一个 0-360 的随机 Roll 值
        float RandomRoll = Math::RandRange(0.f, 360.f);
        FRotator RandomRollRotator = FRotator(0.f, 0.f, RandomRoll);
        FireDecalComponent.AddLocalRotation(RandomRollRotator);

        // 还可以加个微小的随机偏移，避免完全重合
        FVector RandomOffset = FVector(
            Math::RandRange(HellFireSkillConfig.FireEffectAreaConfig.MinDecalOffset, HellFireSkillConfig.FireEffectAreaConfig.MaxDecalOffset),
            Math::RandRange(HellFireSkillConfig.FireEffectAreaConfig.MinDecalOffset, HellFireSkillConfig.FireEffectAreaConfig.MaxDecalOffset),
            0.f
        );
        SetActorLocation(GetActorLocation() + RandomOffset);
    }

    /** 
     * @breif 对于RandomFlamez, 每隔一定时间需要移动到另一个位置来实现贴花随机出现的感觉
     */
    access:Internal
    UFUNCTION()
    void TrySetLocToNewRandomCell()
    {
        // 如果当前不是完全可见状态，延迟尝试（避免在渐变过程中再次触发）
        if (CurrentVisualState != EDecalVisualState::Visible && CurrentVisualState != EDecalVisualState::Hidden)
        {
            // 简单的重试机制，或者你可以用更复杂的逻辑来处理冲突
            System::SetTimer(this, f"TrySetLocToNewRandomCell", 0.5f, false);
            return;
        }

        float RandomTime = Math::RandRange(HellFireSkillConfig.FireEffectAreaConfig.MinRandomTime, HellFireSkillConfig.FireEffectAreaConfig.MaxRandomTime);
        System::SetTimer(this, f"StartRelocationProcess", RandomTime, false);
    }

    // 开始移动流程：先触发渐隐
    access:Internal
    UFUNCTION()
    void StartRelocationProcess()
    {
        // 开始渐隐
        SetVisualState(EDecalVisualState::FadingOutAndRelocating);

        // 设置一个 Timer，在 FadeDuration 之后执行真正的移动操作
        // 留一点点余量 (+0.05f) 确保视觉上已经完全消失
        System::SetTimer(this, f"FinishRelocationProcess", FadeDuration + 0.05f, false);
    }

    // 完成移动流程：移动位置并开始渐显
    access:Internal
    UFUNCTION()
    void FinishRelocationProcess()
    {
        // 执行实际的移动逻辑
        SetLocToNewRandomCell_Internal();

        // 移动完成后，开始渐显
        SetVisualState(EDecalVisualState::FadingIn);

        // 重新启动下一个随机移动的计时器，形成循环
        TrySetLocToNewRandomCell();
    }

    access:Internal
    void SetLocToNewRandomCell_Internal()
    {
        TArray<int32> AvailableRandomCellPool = FireEffectComp.GetAvailableRandomCellPool();
        if (AvailableRandomCellPool.IsEmpty()) return;

        // 随机选择一个空位
        int32 RandomEmptyCellIndex = Math::RandRange(0, AvailableRandomCellPool.Num() - 1);
        int32 TargetCellIndex = AvailableRandomCellPool[RandomEmptyCellIndex];
        // 获取新格子的数据
        FFlamezGridCell& NewCell = FireEffectComp.GetGridCells()[TargetCellIndex];
        if (NewCell.bIsOccupied) return;

        FFlamezGridCell& OldCell = FireEffectComp.GetGridCells()[GridCellIndex];

        OldCell.bIsOccupied = false;
        NewCell.bIsOccupied = true;
        // 更新GridCellIndex
        GridCellIndex = TargetCellIndex;
        // 把它从空位列表中移除，避免重复分配
        FireEffectComp.RemoveFromAvailableRandomCellPoolByIndex(RandomEmptyCellIndex);

        FRotator DecalRotator = (-NewCell.Normal).ToOrientationRotator();
        SetActorLocationAndRotation(NewCell.Location, DecalRotator);
        SetRandomTransform();
    }

    /**
     * @brief 外部调用它来请求移动一个可复用的贴花
     */
    void RequestRelocateTo(FVector NewLocation, FRotator NewRotation)
    {
        // 1. 如果当前是 Hidden 状态（比如刚回收），直接瞬移并开始显现
        if (CurrentVisualState == EDecalVisualState::Hidden)
        {
            SetActorLocationAndRotation(NewLocation, NewRotation);
            SetRandomTransform(); // 随机一下外观
            SetVisualState(EDecalVisualState::FadingIn);
            return;
        }

        // 2. 如果已经在进行某种渐变，为了避免状态混乱，强制打断并直接移动（可选策略）
        //    或者你可以选择排队，但那更复杂。这里选择最简单的打断策略。
        if (CurrentVisualState != EDecalVisualState::Visible)
        {
            // 强制完成之前的操作，直接移动
            System::ClearTimer(this, f"FinishRelocateToPayload"); // 清除可能的定时器
            SetActorLocationAndRotation(NewLocation, NewRotation);
            SetRandomTransform();
            SetVisualState(EDecalVisualState::FadingIn);
            return;
        }

        // 3. 正常情况：状态是 Visible。开始平滑移动流程。
        // 把数据存入 Payload
        PayloadLocation = NewLocation;
        PayloadRotation = NewRotation;

        // 开始渐隐，设置状态
        SetVisualState(EDecalVisualState::PendingRelocation);

        // 设置 Timer，在 FadeDuration 后执行移动
        // 留出一点点额外时间确保完全消失
        System::SetTimer(this, f"FinishRelocateToPayload", FadeDuration + 0.05f, false);
    }

    /**
     * @brief (内部) Timer 回调函数，执行 Payload 中的移动任务
     */
    access:Internal
    UFUNCTION()
    void FinishRelocateToPayload()
    {
        // 安全检查：确保状态正确
        if (CurrentVisualState != EDecalVisualState::PendingRelocation) return;

        // 使用 Payload 数据执行真正的移动
        SetActorLocationAndRotation(PayloadLocation, PayloadRotation);
        
        // 随机旋转一下，增加变化感
        SetRandomTransform();

        // 移动完成，开始渐显
        SetVisualState(EDecalVisualState::FadingIn);
    }

    access:Internal
    void StartCheckBurnedCharacters()
    {
        if (Neon::IsDedicatedServerOrStandalone(this))
        {
            if (DecalType == EDecalType::CentricFlamez)
            {
                System::SetTimer(this, f"CheckBurnedCharacters", CheckBurnedCharactersInterval, true);
            }
        }
    }

    access:Internal
    UFUNCTION()
    void CheckBurnedCharacters()
    {
        // 除以1.5是因为贴花是圆形的, 填不满正方形区域
        BoxOverlapExtent = FireDecalComponent.DecalSize * FireDecalComponent.GetWorldScale() / 1.5f;
		TArray<EObjectTypeQuery> ObjectTypes;
        ObjectTypes.Add(NeonAbilitySystem::ConvertToObjectType(ECollisionChannel::ECC_Pawn));

        TArray<AActor> OverlappingActors;
        TArray<AActor> IgnoredActors;
        IgnoredActors.Add(this);
        bool bIsOverlap = System::BoxOverlapActorsWithOrientation(
            GetActorLocation(),
			BoxOverlapExtent,
            GetActorRotation(),
			ObjectTypes,
			ANeonCharacterBase,
			IgnoredActors,
			OverlappingActors
		);

        if (HellFireSkillConfig.DamageConfig.bDrawDebug)
        {
            System::DrawDebugBox(GetActorLocation(), BoxOverlapExtent, FLinearColor::Green, GetActorRotation(), 0.2);
        }

		if (bIsOverlap)
		{
			for (AActor OverlappedActor : OverlappingActors)
			{
				if (OverlappedActor.IsValid_() && OverlappedActor.IsA(ANeonCharacterBase))
				{
					ApplyBurnBuff(OverlappedActor, FHitResult());
				}
			}
		}
    }

    access:Internal
    void ApplyBurnBuff(AActor Target, FHitResult HitResult)
	{
		UNeonBuffManagerSubsystem BuffManager = UNeonBuffManagerSubsystem::Get();
		if (BuffManager.IsValid_())
		{
			if (HellFireSkillConfig.DamageConfig.bIsApplyBurnBuff)
			{
				FBuffContext BuffContext;
				BuffManager.AddBuff(Target, HellFireSkillConfig.DamageConfig.BurnBuffConfig, BuffContext, GetInstigator(), TeamID);
			}
		}
	}
    
    UFUNCTION()
    void TryDestroySelf()
    {
        // 如果当前不是完全可见状态，延迟尝试（避免在渐变过程中再次触发）
        if (CurrentVisualState != EDecalVisualState::Visible && CurrentVisualState != EDecalVisualState::Hidden)
        {
            // 简单的重试机制
            System::SetTimer(this, f"TryDestroySelf", 0.5f, false);
            return;
        }

        StartFadingOutBeforeDestroy();
    }

    void StartFadingOutBeforeDestroy()
    {
        SetVisualState(EDecalVisualState::FadingOutAndDestroying);

        // 设置一个 Timer，在 FadeDuration 之后执行真正的移动操作
        // 留一点点余量 (+0.05f) 确保视觉上已经完全消失
        System::SetTimer(this, f"FinishDestroyProcess", FadeDuration + 0.05f, false);
        FlamezNiagaraComp.Deactivate();
    }

    UFUNCTION()
    void FinishDestroyProcess()
    {
        FlamezNiagaraComp.DestroyComponent();
        DestroyActor();
    }
// #endregion REGION Methods
}