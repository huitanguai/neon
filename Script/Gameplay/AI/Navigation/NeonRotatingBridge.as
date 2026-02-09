
/**
 * ANeonRotatingBridge
 *
 * 四向旋转桥，使用 NavModifierVolume 控制动态导航。
 * - 旋转根节点驱动可见桥墩/桥面。
 * - 四个 NavModifierVolume 对应南北东西方向，按当前朝向开启/关闭。
 * - 额外的正交桥面仅用于保证 DynamicModifierOnly 模式下的导航构建，运行时会隐藏并关闭碰撞。
 * - 提供测试循环与外部接口，便于关卡脚本直接开关某个方向的动态导航。
 */
UENUM()
enum ENeonRotatingBridgeAxis
{
	NorthSouth,
	EastWest
}

UENUM()
enum ENeonRotatingBridgeDirection
{
	North,
	East,
	South,
	West
}

USTRUCT()
struct FNeonRotatingBridgeRepState
{
	UPROPERTY()
	ENeonRotatingBridgeAxis Axis = ENeonRotatingBridgeAxis::NorthSouth;

	UPROPERTY()
	float CurrentYaw = 0.0f;

	UPROPERTY()
	float TargetYaw = 0.0f;

	UPROPERTY()
	bool bIsRotating = false;
}

class ANeonRotatingBridge : AActor
{
	default bReplicates = true;
	default bReplicateMovement = false;

	// 场景根，用于支撑非旋转节点。
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent SceneRoot;

	default SceneRoot.bCanEverAffectNavigation = true;

	// 旋转根，桥墩与主桥面挂在该节点上。
	UPROPERTY(DefaultComponent, Attach = SceneRoot)
	USceneComponent RotatingRoot;

	default RotatingRoot.bCanEverAffectNavigation = true;

	// 桥墩（可选，可复用为旋转枢轴的可视化）。
	UPROPERTY(DefaultComponent, Attach = RotatingRoot)
	UStaticMeshComponent BridgePillarMesh;

	// 主桥面：两个 Mesh 组合成一条直线，随旋转根转动。
	UPROPERTY(DefaultComponent, Attach = RotatingRoot)
	UStaticMeshComponent PrimaryBridgeMeshA;

	UPROPERTY(DefaultComponent, Attach = RotatingRoot)
	UStaticMeshComponent PrimaryBridgeMeshB;

	// 主桥面导航修饰器（可动态开关主桥面的可走性）。
	UPROPERTY(DefaultComponent)
	UNeonNavModifierComponent PrimaryNavModifier;
	UPROPERTY(EditAnywhere, Category = "Neon|Navigation")
	ENeonRotatingBridgeAxis PrimaryNavStaticAxis = ENeonRotatingBridgeAxis::NorthSouth; // 主桥面静态烘焙方向

	// 辅助桥面：提供正交可走面以保证 DynamicModifierOnly 下的四向构建。
	UPROPERTY(DefaultComponent, Attach = SceneRoot)
	USceneComponent SecondaryBridgeRoot;

	UPROPERTY(DefaultComponent, Attach = SecondaryBridgeRoot)
	UStaticMeshComponent SecondaryBridgeMeshA;

	UPROPERTY(DefaultComponent, Attach = SecondaryBridgeRoot)
	UStaticMeshComponent SecondaryBridgeMeshB;

	// 辅助桥面导航修饰器（默认阻断，可按需开启）。
	UPROPERTY(DefaultComponent)
	UNeonNavModifierComponent SecondaryNavModifier;
	UPROPERTY(EditAnywhere, Category = "Neon|Navigation")
	ENeonRotatingBridgeAxis SecondaryNavStaticAxis = ENeonRotatingBridgeAxis::EastWest; // 辅助桥面静态烘焙方向

	// 四个方向的 NavModifierVolume（关卡中实例化并绑定）。
	UPROPERTY(EditInstanceOnly, Category = "Neon|Navigation")
	ANavModifierVolume NorthVolume;

	UPROPERTY(EditInstanceOnly, Category = "Neon|Navigation")
	ANavModifierVolume EastVolume;

	UPROPERTY(EditInstanceOnly, Category = "Neon|Navigation")
	ANavModifierVolume SouthVolume;

	UPROPERTY(EditInstanceOnly, Category = "Neon|Navigation")
	ANavModifierVolume WestVolume;

	// NavArea 配置
	UPROPERTY(EditAnywhere, Category = "Neon|Navigation")
	TSubclassOf<UNavArea> EnabledAreaClass = UNavArea_Default;

	UPROPERTY(EditAnywhere, Category = "Neon|Navigation")
	TSubclassOf<UNavArea> BlockedAreaClass = UNavArea_Null;

	// 初始朝向（南北或东西）。
	UPROPERTY(EditAnywhere, Category = "Neon|Navigation")
	ENeonRotatingBridgeAxis StartAxis = ENeonRotatingBridgeAxis::NorthSouth;

	// 旋转完成后是否自动按朝向切换导航区域。
	UPROPERTY(EditAnywhere, Category = "Neon|Navigation")
	bool bAutoApplyNavigationOnArrive = true;

	// 旋转途中是否临时全部阻断导航（避免 AI 经过半开的桥）。
	UPROPERTY(EditAnywhere, Category = "Neon|Navigation")
	bool bBlockAllDuringRotation = true;

	// 是否启用桥面 Mesh 的 NavModifier 动态控制。
	UPROPERTY(EditAnywhere, Category = "Neon|Navigation")
	bool bUseMeshNavModifiers = true;

	// 是否仅使用单个桥面（禁用辅助桥面的导航修改）。
	UPROPERTY(EditAnywhere, Category = "Neon|Navigation")
	bool bSingleBridgeMode = false;

	// 辅助桥面运行时是否自动隐藏且关闭碰撞/重叠。
	UPROPERTY(EditAnywhere, Category = "Neon|Navigation")
	bool bHideSecondaryBridgeInGame = true;

	UPROPERTY(EditAnywhere, Category = "Neon|Navigation", meta = (EditCondition = "bHideSecondaryBridgeInGame"))
	bool bDisableSecondaryCollisionInGame = true;

	// 旋转参数
	UPROPERTY(EditAnywhere, Category = "Neon|Rotation")
	float RotationSpeedDegPerSec = 45.0f;

	UPROPERTY(EditAnywhere, Category = "Neon|Rotation")
	float NorthSouthYaw = 0.0f;

	UPROPERTY(EditAnywhere, Category = "Neon|Rotation")
	float EastWestYaw = 90.0f;

	// 辅助桥面默认偏转（默认 90 度形成十字）。
	UPROPERTY(EditAnywhere, Category = "Neon|Rotation")
	float SecondaryBridgeYaw = 90.0f;

	// 到达目标角的阈值，避免在接近时反复开关。
	UPROPERTY(EditAnywhere, Category = "Neon|Rotation")
	float ArrivalToleranceDeg = 0.5f;

	// 保持导航相关性，确保预烘焙出的正交可走面继续参与 DynamicModifierOnly。
	default SecondaryBridgeMeshA.bCanEverAffectNavigation = true;
	default SecondaryBridgeMeshB.bCanEverAffectNavigation = true;

	// 测试循环
	UPROPERTY(EditAnywhere, Category = "Neon|Test")
	bool bEnableTestCycle = false;

	UPROPERTY(EditAnywhere, Category = "Neon|Test", meta = (EditCondition = "bEnableTestCycle"))
	float TestStartDelay = 2.0f;

	UPROPERTY(EditAnywhere, Category = "Neon|Test", meta = (EditCondition = "bEnableTestCycle"))
	float TestHoldTime = 2.0f;

	UPROPERTY(EditAnywhere, Category = "Neon|Test", meta = (EditCondition = "bEnableTestCycle"))
	bool bTestStartWithEastWest = false;

	// 复制的旋转状态（仅用于客户端表现，不驱动导航）。
	UPROPERTY(ReplicatedUsing = OnRep_BridgeState, ReplicationPushModel)
	FNeonRotatingBridgeRepState ReplicatedBridgeState;

	// 内部状态
	private ENeonRotatingBridgeAxis CurrentAxis = ENeonRotatingBridgeAxis::NorthSouth;
	private ENeonRotatingBridgeAxis TargetAxis = ENeonRotatingBridgeAxis::NorthSouth;
	private float CurrentYaw = 0.0f;
	private float TargetYaw = 0.0f;
	private bool bIsRotating = false;
	private FRotator BaseRotatingRotation;
	private bool bTestStarted = false;
	private float TestTimer = 0.0f;
	private bool bHasAppliedArrivalNav = false;

	default PrimaryActorTick.bStartWithTickEnabled = true;

	UFUNCTION(BlueprintOverride)
	void ConstructionScript()
	{
		// 确保辅助桥面保持正交方向，避免随旋转根转动。
		FRotator SecondaryRot = SecondaryBridgeRoot.RelativeRotation;
		SecondaryRot.Yaw = SecondaryBridgeYaw;
		SecondaryBridgeRoot.SetRelativeRotation(SecondaryRot);

		SetupNavModifierFilters();
	}

	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		BaseRotatingRotation = RotatingRoot.RelativeRotation;
		CurrentAxis = StartAxis;
		TargetAxis = StartAxis;

		EnsureNavModifierInitialized();
		ApplyAxisInstant(StartAxis);
		ConfigureSecondaryBridgeRuntimeState();

		if (HasAuthority())
		{
			SyncReplicatedState();
		}
	}

	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaSeconds)
	{
		if (!HasAuthority())
		{
			UpdateClientRotation(DeltaSeconds);
			return;
		}

		if (bIsRotating)
		{
			AdvanceRotation(DeltaSeconds);
		}

		if (bEnableTestCycle)
		{
			UpdateTestCycle(DeltaSeconds);
		}

		SyncReplicatedState();
	}

	// === 公共接口 ===

	/**
	 * 请求旋转到指定朝向。
	 * @param Axis 目标朝向（南北 / 东西）。
	 * @param bInstant 是否瞬时切换（不播旋转动画）。
	 */
	UFUNCTION(BlueprintCallable, Category = "Neon|Navigation")
	void SetBridgeAxis(ENeonRotatingBridgeAxis Axis, bool bInstant = false)
	{
		if (!HasAuthority())
		{
			return;
		}

		if (!bInstant && bIsRotating && TargetAxis == Axis)
		{
			return;
		}

		if (bInstant)
		{
			ApplyAxisInstant(Axis);
			return;
		}

		StartRotationToAxis(Axis);
	}

	/**
	 * 单独开/关某个方向的动态导航。
	 */
	UFUNCTION(BlueprintCallable, Category = "Neon|Navigation")
	void SetDirectionNavigationEnabled(ENeonRotatingBridgeDirection Direction, bool bEnabled)
	{
		if (!HasAuthority())
		{
			return;
		}

		ApplyAreaToDirection(Direction, bEnabled ? EnabledAreaClass : BlockedAreaClass);
	}

	/**
	 * 按轴批量切换（南北开启/东西关闭 或反之）。
	 */
	UFUNCTION(BlueprintCallable, Category = "Neon|Navigation")
	void ApplyNavigationForAxis(ENeonRotatingBridgeAxis Axis)
	{
		if (!HasAuthority())
		{
			return;
		}

		if (Axis == ENeonRotatingBridgeAxis::NorthSouth)
		{
			ApplyAreaToDirection(ENeonRotatingBridgeDirection::North, EnabledAreaClass);
			ApplyAreaToDirection(ENeonRotatingBridgeDirection::South, EnabledAreaClass);
			ApplyAreaToDirection(ENeonRotatingBridgeDirection::East, BlockedAreaClass);
			ApplyAreaToDirection(ENeonRotatingBridgeDirection::West, BlockedAreaClass);
		}
		else
		{
			ApplyAreaToDirection(ENeonRotatingBridgeDirection::North, BlockedAreaClass);
			ApplyAreaToDirection(ENeonRotatingBridgeDirection::South, BlockedAreaClass);
			ApplyAreaToDirection(ENeonRotatingBridgeDirection::East, EnabledAreaClass);
			ApplyAreaToDirection(ENeonRotatingBridgeDirection::West, EnabledAreaClass);
		}

		CurrentAxis = Axis;
		TargetAxis = Axis;
		ApplyMeshNavigationForAxis(Axis);
	}

	/**
	 * 将四个方向全部阻断（用于旋转过程中保护 AI）。
	 */
	UFUNCTION(BlueprintCallable, Category = "Neon|Navigation")
	void BlockAllDirections()
	{
		if (!HasAuthority())
		{
			return;
		}

		ApplyAreaToDirection(ENeonRotatingBridgeDirection::North, BlockedAreaClass);
		ApplyAreaToDirection(ENeonRotatingBridgeDirection::South, BlockedAreaClass);
		ApplyAreaToDirection(ENeonRotatingBridgeDirection::East, BlockedAreaClass);
		ApplyAreaToDirection(ENeonRotatingBridgeDirection::West, BlockedAreaClass);
		SetNavModifierArea(PrimaryNavModifier, BlockedAreaClass);
		SetNavModifierArea(SecondaryNavModifier, BlockedAreaClass);
	}

	// === 内部逻辑 ===

	void ConfigureSecondaryBridgeRuntimeState()
	{
		if (bHideSecondaryBridgeInGame)
		{
			SecondaryBridgeMeshA.SetHiddenInGame(true);
			SecondaryBridgeMeshB.SetHiddenInGame(true);
		}

		if (bDisableSecondaryCollisionInGame)
		{
			SecondaryBridgeMeshA.SetCollisionEnabled(ECollisionEnabled::NoCollision);
			SecondaryBridgeMeshA.SetGenerateOverlapEvents(false);
			SecondaryBridgeMeshB.SetCollisionEnabled(ECollisionEnabled::NoCollision);
			SecondaryBridgeMeshB.SetGenerateOverlapEvents(false);
		}

		if (bSingleBridgeMode)
		{
			// 单桥面模式：辅助桥面仅用于烘焙/占位，运行时保持不可走。
			SetNavModifierArea(SecondaryNavModifier, BlockedAreaClass);
		}
	}

	void ApplyAxisInstant(ENeonRotatingBridgeAxis Axis)
	{
		TargetAxis = Axis;
		CurrentAxis = Axis;
		TargetYaw = GetYawForAxis(Axis);
		CurrentYaw = TargetYaw;

		FRotator NewRot = BaseRotatingRotation;
		NewRot.Yaw = CurrentYaw;
		RotatingRoot.SetRelativeRotation(NewRot);

		if (bAutoApplyNavigationOnArrive && HasAuthority())
		{
			ApplyNavigationForAxis(Axis);
		}
		else if (HasAuthority())
		{
			ApplyMeshNavigationForAxis(Axis);
		}
	}

	void StartRotationToAxis(ENeonRotatingBridgeAxis Axis)
	{
		TargetAxis = Axis;
		TargetYaw = GetYawForAxis(Axis);
		bHasAppliedArrivalNav = false;

		if (bBlockAllDuringRotation && HasAuthority())
		{
			BlockAllDirections();
			SetNavModifierArea(PrimaryNavModifier, BlockedAreaClass);
			SetNavModifierArea(SecondaryNavModifier, BlockedAreaClass);
		}

		if (Math::Abs(NormalizeAngleDegrees(TargetYaw - CurrentYaw)) < KINDA_SMALL_NUMBER)
		{
			OnRotationArrived();
			return;
		}

		bIsRotating = true;
	}

	void AdvanceRotation(float DeltaSeconds)
	{
		float Diff = NormalizeAngleDegrees(TargetYaw - CurrentYaw);
		float Step = RotationSpeedDegPerSec * DeltaSeconds;
		float ArrivalThreshold = Math::Max(Step, ArrivalToleranceDeg);

		if (Math::Abs(Diff) <= ArrivalThreshold)
		{
			CurrentYaw = TargetYaw;
			UpdateRotatingRoot();
			OnRotationArrived();
			return;
		}

		CurrentYaw += Math::Sign(Diff) * Step;
		UpdateRotatingRoot();
	}

	void UpdateRotatingRoot()
	{
		FRotator NewRot = BaseRotatingRotation;
		NewRot.Yaw = CurrentYaw;
		RotatingRoot.SetRelativeRotation(NewRot);
	}

	void OnRotationArrived()
	{
		bIsRotating = false;
		CurrentAxis = TargetAxis;

		if (bHasAppliedArrivalNav)
		{
			return;
		}

		if (bAutoApplyNavigationOnArrive)
		{
			ApplyNavigationForAxis(CurrentAxis);
		}

		bHasAppliedArrivalNav = true;
	}

	void UpdateTestCycle(float DeltaSeconds)
	{
		TestTimer += DeltaSeconds;

		if (!bTestStarted)
		{
			if (TestTimer >= TestStartDelay)
			{
				bTestStarted = true;
				TestTimer = 0.0f;
				ENeonRotatingBridgeAxis FirstAxis = bTestStartWithEastWest ? ENeonRotatingBridgeAxis::EastWest : ENeonRotatingBridgeAxis::NorthSouth;
				// 确保第一跳切换到相反方向，避免保持原状无动作。
				if (FirstAxis == CurrentAxis)
				{
					FirstAxis = (CurrentAxis == ENeonRotatingBridgeAxis::NorthSouth) ? ENeonRotatingBridgeAxis::EastWest : ENeonRotatingBridgeAxis::NorthSouth;
				}

				StartRotationToAxis(FirstAxis);
			}
			return;
		}

		// 旋转中不计时，等待到达后再开始停留计时。
		if (bIsRotating)
		{
			TestTimer = 0.0f;
			return;
		}

		if (TestTimer >= TestHoldTime)
		{
			TestTimer = 0.0f;
			ENeonRotatingBridgeAxis NextAxis = (CurrentAxis == ENeonRotatingBridgeAxis::NorthSouth) ? ENeonRotatingBridgeAxis::EastWest : ENeonRotatingBridgeAxis::NorthSouth;
			StartRotationToAxis(NextAxis);
		}
	}

	void ApplyAreaToDirection(ENeonRotatingBridgeDirection Direction, TSubclassOf<UNavArea> AreaClass)
	{
		ANavModifierVolume TargetVolume = GetVolumeForDirection(Direction);
		if (TargetVolume != nullptr)
		{
			TargetVolume.SetAreaClass(AreaClass);
		}
	}

	void ApplyMeshNavigationForAxis(ENeonRotatingBridgeAxis Axis)
	{
		if (!bUseMeshNavModifiers)
		{
			return;
		}

		// 仅在与其静态烘焙方向匹配时才启用，否则阻断。
		if (Axis == PrimaryNavStaticAxis)
		{
			SetNavModifierArea(PrimaryNavModifier, EnabledAreaClass);
		}
		else
		{
			SetNavModifierArea(PrimaryNavModifier, BlockedAreaClass);
		}

		if (!bSingleBridgeMode)
		{
			if (Axis == SecondaryNavStaticAxis)
			{
				SetNavModifierArea(SecondaryNavModifier, EnabledAreaClass);
			}
			else
			{
				SetNavModifierArea(SecondaryNavModifier, BlockedAreaClass);
			}
		}
	}

	void SetNavModifierArea(UNeonNavModifierComponent Modifier, TSubclassOf<UNavArea> AreaClass)
	{
		if (Modifier != nullptr && AreaClass.IsValid())
		{
			Modifier.SetAreaClass(AreaClass);
		}
	}

	ANavModifierVolume GetVolumeForDirection(ENeonRotatingBridgeDirection Direction) const
	{
		switch (Direction)
		{
			case ENeonRotatingBridgeDirection::North:
				return NorthVolume;
			case ENeonRotatingBridgeDirection::East:
				return EastVolume;
			case ENeonRotatingBridgeDirection::South:
				return SouthVolume;
			case ENeonRotatingBridgeDirection::West:
				return WestVolume;
		}
	}

	float GetYawForAxis(ENeonRotatingBridgeAxis Axis) const
	{
		return (Axis == ENeonRotatingBridgeAxis::NorthSouth) ? NorthSouthYaw : EastWestYaw;
	}

	float NormalizeAngleDegrees(float InDegrees) const
	{
		float Wrapped = Math::Fmod(InDegrees, 360.0f);
		if (Wrapped > 180.0f)
		{
			Wrapped -= 360.0f;
		}
		else if (Wrapped < -180.0f)
		{
			Wrapped += 360.0f;
		}
		return Wrapped;
	}

	void SetupNavModifierFilters()
	{
		if (PrimaryNavModifier != nullptr)
		{
			PrimaryNavModifier.ComponentFilterMode = ENeonNavModComponentFilterMode::Whitelist;
			AddUniqueInclude(PrimaryNavModifier.IncludeComponents, PrimaryBridgeMeshA);
			AddUniqueInclude(PrimaryNavModifier.IncludeComponents, PrimaryBridgeMeshB);
			PrimaryNavModifier.SetAreaClass(EnabledAreaClass);
		}

		if (SecondaryNavModifier != nullptr)
		{
			SecondaryNavModifier.ComponentFilterMode = ENeonNavModComponentFilterMode::Whitelist;
			AddUniqueInclude(SecondaryNavModifier.IncludeComponents, SecondaryBridgeMeshA);
			AddUniqueInclude(SecondaryNavModifier.IncludeComponents, SecondaryBridgeMeshB);
			if (bSingleBridgeMode)
			{
				SecondaryNavModifier.SetAreaClass(BlockedAreaClass);
			}
			else
			{
				SecondaryNavModifier.SetAreaClass(EnabledAreaClass);
			}
		}
	}

	void EnsureNavModifierInitialized()
	{
		// 关卡放置时 ConstructionScript 已经配置；若运行时生成或被清空，做一次兜底。
		bool bNeedSetup = false;
		if (PrimaryNavModifier != nullptr && PrimaryNavModifier.IncludeComponents.Num() == 0)
		{
			bNeedSetup = true;
		}
		if (SecondaryNavModifier != nullptr && SecondaryNavModifier.IncludeComponents.Num() == 0)
		{
			bNeedSetup = true;
		}

		if (bNeedSetup)
		{
			SetupNavModifierFilters();
		}
	}

	void AddUniqueInclude(TArray<TObjectPtr<UPrimitiveComponent>>& InArray, UPrimitiveComponent Component)
	{
		if (Component == nullptr) return;
		if (!InArray.Contains(Component))
		{
			InArray.Add(Component);
		}
	}

	void SyncReplicatedState()
	{
		if (!HasAuthority())
		{
			return;
		}

		bool bChanged = false;
		if (ReplicatedBridgeState.Axis != CurrentAxis)
		{
			ReplicatedBridgeState.Axis = CurrentAxis;
			bChanged = true;
		}
		if (!Math::IsNearlyEqual(ReplicatedBridgeState.CurrentYaw, CurrentYaw))
		{
			ReplicatedBridgeState.CurrentYaw = CurrentYaw;
			bChanged = true;
		}
		if (!Math::IsNearlyEqual(ReplicatedBridgeState.TargetYaw, TargetYaw))
		{
			ReplicatedBridgeState.TargetYaw = TargetYaw;
			bChanged = true;
		}
		if (ReplicatedBridgeState.bIsRotating != bIsRotating)
		{
			ReplicatedBridgeState.bIsRotating = bIsRotating;
			bChanged = true;
		}

		if (bChanged)
		{
			UNetPushModelHelpers::MarkPropertyDirty(this, n"ReplicatedBridgeState");
		}
	}

	UFUNCTION()
	void OnRep_BridgeState()
	{
		// 客户端仅用于表现，避免触发导航逻辑。
		if (HasAuthority())
		{
			return;
		}

		CurrentAxis = ReplicatedBridgeState.Axis;
		TargetAxis = ReplicatedBridgeState.Axis;
		TargetYaw = ReplicatedBridgeState.TargetYaw;
		CurrentYaw = ReplicatedBridgeState.CurrentYaw;
		bIsRotating = ReplicatedBridgeState.bIsRotating;

		UpdateRotatingRoot();
	}

	void UpdateClientRotation(float DeltaSeconds)
	{
		// 仅根据复制状态插值到服务器下发的 Yaw。
		float DesiredYaw = ReplicatedBridgeState.CurrentYaw;
		float Diff = NormalizeAngleDegrees(DesiredYaw - CurrentYaw);
		float Step = RotationSpeedDegPerSec * DeltaSeconds;

		if (Math::Abs(Diff) <= Step)
		{
			CurrentYaw = DesiredYaw;
		}
		else
		{
			CurrentYaw += Math::Sign(Diff) * Step;
		}

		UpdateRotatingRoot();
	}
}
