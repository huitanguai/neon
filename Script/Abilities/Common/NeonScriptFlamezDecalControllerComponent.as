struct FFlamezGridCell
{
	FVector Location = FVector::ZeroVector;
	FVector Normal = FVector::ZeroVector;

	// 这个格子是否是“可用的” (不是墙面)
	bool bIsValidForPlacement = false;
	// 这个格子是否已经被占用
	bool bIsOccupied = false;

	bool IsValid()
	{
		return Location != FVector::ZeroVector && Normal != FVector::ZeroVector;
	}
};

// 辅助结构体：单纯用于包装一个 Map，表示一个玩家当前拥有的所有贴花
struct FPlayerDecalStateWrapper
{
	// Key: 格子索引, Value: 贴花Actor
	TMap<int32, AScriptFlamezDecalArea> OwnedDecals;

	// 构造函数确保初始化
	FPlayerDecalStateWrapper()
	{
		OwnedDecals.Empty();
	}
};

// 我们用距离平方来进行比较，避免开平方根运算，提高效率
struct FGridDistanceCandidate
{
	int32 CellIndex;
	float DistSquared;

	// 构造函数
	FGridDistanceCandidate(int32 InIndex, float InDistSq)
	{
		CellIndex = InIndex;
		DistSquared = InDistSq;
	}

	// 需要比较运算符用于排序 (Angelscript通常支持这种方式排序数组)
	// 如果不支持，可能需要传入一个比较用的Lambda/委托
	int opCmp(const FGridDistanceCandidate& Other) const
	{
		if (DistSquared < Other.DistSquared)
			return -1;
		if (DistSquared > Other.DistSquared)
			return 1;
		return 0;
	}
};

class UNeonScriptFlamezDecalControllerComponent : UActorComponent
{
	access Internal = private;
	default bReplicates = true;

	UHellFireSkillConfig HellFireSkillConfig;

	// 用于控制错帧计算的计时器句柄
	FTimerHandle TimeSlicingTimerHandle;

	bool bDecalCalculationFinished = false;
	bool bDecalReadyToSpawn = false;

	// 当前计算到的网格索引 (i 和 j)
	int32 CurrentCalcIndex_I;
	int32 CurrentCalcIndex_J;

	// 区域中心点及开始的选点
	FVector AreaCenterLocation;
	// 2D网格原点(左下角点)
	FVector2D GridOrigin_2D;
	float HalfAreaRange;
	// 网格的维度 (比如 60x60 / 2m = 30x30)
	int32 GridResolution;
	// 每帧执行多少次射线检测
	int32 TracesPerInverval;
	// 2D网格, 每个格子代表一个潜在的贴花位置
	access:Internal
	TArray<FFlamezGridCell> GridCells;
	TArray<AScriptFlamezDecalArea> ScorchedDecals;

	// 玩家中心贴花的更新定时器句柄
	FTimerHandle AllPlayersCentricDecalTimerHandle;
	FTimerHandle LocalPlayerCentricDecalTimerHandle;
	FTimerHandle RandomDecalTimerHandle;
	TSet<int32> NewRequiredCellIndices;

	// 【新增核心属性】 状态隔离 Map
	// Key: 玩家的角色 Actor
	// Value: 这个玩家专属的贴花状态包装器（里面装着属于他的 Map）
	access:Internal
    TMap<AActor, FPlayerDecalStateWrapper> PerPlayerDecalStates;
	// 存储可回收的贴花
	TArray<AScriptFlamezDecalArea> RecyclableDecals;
	// 存储当前40个随机贴花，key是格子索引，value是贴花组件指针
	access:Internal
    TMap<int32, AScriptFlamezDecalArea> RandomDecals;
	// 【核心】维护一个玩家周围20m范围内，除5x5区域外，所有【可用】的格子索引池
	access:Internal
    TArray<int32> AvailableRandomCellPool;
	// 火焰所属阵营ID
	int TeamID;
	// 火焰所属玩家
	APawn PlayerControlledPawn;

	UFUNCTION(BlueprintOverride)
	void EndPlay(EEndPlayReason EndPlayReason)
	{
		Clear();
	}

	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		HellFireSkillConfig = Cast<UHellFireSkillConfig>(LoadObject(nullptr, f"/Game/Gameplay/GAS/Ultimate/HellFire/DA_HellFireSkillConfig"));

		// 配置参数
		if (!ensure(HellFireSkillConfig != nullptr))
			return;
		const float AreaRange = HellFireSkillConfig.SpreadConfig.AreaRange;
		const float GridCellSize = HellFireSkillConfig.FireEffectAreaConfig.GridCellSize;
		HalfAreaRange = AreaRange / 2.f;
		GridResolution = Math::RoundToInt(AreaRange / GridCellSize);
		TracesPerInverval = HellFireSkillConfig.FireEffectAreaConfig.TracesPerInverval; // 在这里控制每帧打多少根射线
	}

	TArray<int32> GetAvailableRandomCellPool()
	{
		return AvailableRandomCellPool;
	}
	TMap<int32, AScriptFlamezDecalArea> GetRandomDecals()
	{
		return RandomDecals;
	}

	void RemoveFromAvailableRandomCellPoolByIndex(int32 IndexToRemove)
	{
		AvailableRandomCellPool.RemoveAtSwap(IndexToRemove);
	}

	TArray<FFlamezGridCell>& GetGridCells()
	{
		return GridCells;
	}

	// 获取网格
	FFlamezGridCell& GetGridCell(int32 X, int32 Y)
	{
		return GridCells[Y * GridResolution + X];
	}

	/**
	 * 检查一个网格坐标是否有效。
	 * 有效意味着：1. 坐标在网格边界内；2. 该格子在预计算时被标记为可放置。
	 * @param GridX 格子的X坐标
	 * @param GridY 格子的Y坐标
	 * @return 如果格子有效，则返回true。
	 */
	access:Internal
    bool IsCellValid(int32 GridX, int32 GridY) const
	{
		// --- 第一步：边界检查 (Boundary Check) ---
		// 这是最重要的一步，防止访问数组时越界导致程序崩溃。
		if (GridX < 0 || GridX >= GridResolution || GridY < 0 || GridY >= GridResolution)
		{
			// 坐标超出了网格的范围
			return false;
		}

		// --- 第二步：有效性检查 (Validity Check) ---
		// 通过边界检查后，我们可以安全地访问数组了。
		// 我们需要检查这个格子在预计算阶段是否被标记为 bIsValidForPlacement。
		// 这里我们不能直接调用非const的GetCell()，所以需要直接计算索引。
		const int32 Index = GridY * GridResolution + GridX;

		// GridCells数组也可能为空，虽然在正常逻辑下不应该，但加上检查更健壮
		if (!GridCells.IsValidIndex(Index))
		{
			// 理论上如果边界检查通过了，这里不应该失败，但作为双重保险。
			return false;
		}

		// 返回该格子是否被标记为可放置
		return GridCells[Index].bIsValidForPlacement;
	}

	/**
	 * @brief 检查一个表面是否是可接受的“地面”（即坡度不是太陡）
	 * @param Normal 单位法线向量
	 * @param MaxWalkableAngleDegrees  允许的最大坡度/地面角度，比如70度 超过这个角度的表面被认为是“墙面”或“悬崖”
	 * @return 如果表面是可接受的地面，则返回true；如果是墙面，则返回false
	 */
	access:Internal
    bool IsWalkableSurface(const FVector&in CollisionNormal)
	{
		// 计算角度阈值对应的余弦值。
		// 这个值是Normal.Z允许的最小值。
		const float MinAllowedZ = Math::Cos(Math::DegreesToRadians(HellFireSkillConfig.FireEffectAreaConfig.MaxWalkableAngleDegrees));
		// 2. 法线与世界Up向量(0,0,1)的点积就是法线的Z分量。
		// 这个值代表了法线有多“朝上”。值越大，表面越平坦。
		// 如果这个值小于我们允许的最小阈值，说明坡度太陡了。
		return CollisionNormal.Z >= MinAllowedZ;
	}

	/**
	 * 将世界坐标转换为网格坐标
	 * @param WorldLocation 世界坐标
	 * @param OutGridX [输出] 网格X坐标
	 * @param OutGridY [输出] 网格Y坐标
	 * @return 转换是否成功（即坐标是否在网格范围内）
	 */
	bool WorldToGrid(const FVector& WorldLocation, int32& OutGridX, int32& OutGridY) const
	{
		const float GridCellSize = HellFireSkillConfig.FireEffectAreaConfig.GridCellSize;

		// 1. 将世界坐标和网格原点都投影到XY平面上
		const FVector2D WorldLocation_2D(WorldLocation.X, WorldLocation.Y);

		// 2. 计算相对于网格原点在XY平面上的偏移
		const FVector2D RelativeLocation_2D = WorldLocation_2D - GridOrigin_2D;

		// 3. 计算浮点数格子坐标
		const float GridX_float = RelativeLocation_2D.X / GridCellSize;
		const float GridY_float = RelativeLocation_2D.Y / GridCellSize;

		// 4. 四舍五入得到最终的整数格子坐标
		OutGridX = Math::RoundToInt(GridX_float);
		OutGridY = Math::RoundToInt(GridY_float);

		// 5. 进行边界检查
		if (OutGridX < 0 || OutGridX >= GridResolution || OutGridY < 0 || OutGridY >= GridResolution)
		{
			// 坐标点在网格范围之外
			return false;
		}

		// 坐标有效，在网格范围内
		return true;
	}

	access:Internal
    void UpdateCalculationIndices()
	{
		CurrentCalcIndex_J++;
		if (CurrentCalcIndex_J >= GridResolution)
		{
			CurrentCalcIndex_J = 0;
			CurrentCalcIndex_I++;
		}
	}

	/**
	 * 为一个锚点寻找最近的可用格子
	 * @param AnchorX 锚点的X坐标
	 * @param AnchorY 锚点的Y坐标
	 * @param OutFoundX [输出] 找到的可用格子的X坐标
	 * @param OutFoundY [输出] 找到的可用格子的Y坐标
	 * @return 是否找到
	 */
	access:Internal
    bool FindNearestValidCell(int32 AnchorX, int32 AnchorY, int32& OutFoundX, int32& OutFoundY)
	{
		// 先检查锚点本身是否可用
		if (IsCellValid(AnchorX, AnchorY))
		{
			OutFoundX = AnchorX;
			OutFoundY = AnchorY;
			return true;
		}

		// 螺旋搜索
		// level代表搜索的圈层数 (1, 2, 3...)
		for (int32 level = 1; level < GridResolution; ++level)
		{
			// 搜索第level圈的所有格子
			for (int32 i = -level; i <= level; ++i)
			{
				for (int32 j = -level; j <= level; ++j)
				{
					// 只处理当前圈的边界，跳过内部已搜索过的格子
					if (Math::Abs(i) != level && Math::Abs(j) != level)
					{
						continue;
					}

					int32 CurrentX = AnchorX + i;
					int32 CurrentY = AnchorY + j;

					if (IsCellValid(CurrentX, CurrentY))
					{
						OutFoundX = CurrentX;
						OutFoundY = CurrentY;
						return true;
					}
				}
			}
		}

		// 搜索了整个网格都没找到
		return false;
	}

	/**
	 * @brief 服务器计算火焰伤害, 客户端仅用于渲染
	 * @param ExplosionLocation 地狱火爆炸位置
	 */
	UFUNCTION(NetMulticast)
	void MulticastSpawnFireDecalArea(const FVector&in ExplosionLocation, const FVector&in HomingLocation, int InTeamID, APawn InPlayerControlledPawn)
	{
		TeamID = InTeamID;
		PlayerControlledPawn = InPlayerControlledPawn;
		StartCalculateGridCells(ExplosionLocation, HomingLocation);
	}

	access:Internal
	void StartCalculateGridCells(const FVector& SpawnLocation, const FVector& HomingLocation)
	{
		// 如果上一个计算还没完，先停掉
		System::ClearAndInvalidateTimerHandle(TimeSlicingTimerHandle);

		// 清空旧数据，初始化状态变量
		GridCells.Empty();
		CurrentCalcIndex_I = 0;
		CurrentCalcIndex_J = 0;
		AreaCenterLocation = HomingLocation;
		GridOrigin_2D = FVector2D(AreaCenterLocation.X - HalfAreaRange, AreaCenterLocation.Y - HalfAreaRange);
		// 用默认构造的FFireGridCell填充
		GridCells.SetNum(GridResolution * GridResolution);

		// 启动Timer！
		// 这里的 0.01f 表示每0.01秒执行一次，true表示循环执行。
		// 你可以设为 0.0f，它会在下一帧执行
		TimeSlicingTimerHandle = System::SetTimer(
			this,
			f"ProcessOneBatchOfTraces",
			HellFireSkillConfig.FireEffectAreaConfig.TraceInterval,
			true,
			true
		);

		System::SetTimer(this, f"OnDecalReadyToSpawn", HellFireSkillConfig.FireEffectAreaConfig.TotalDecalSpawnDelayTime, false);
	}

	access:Internal
	UFUNCTION()
	void ProcessOneBatchOfTraces()
	{
		const float GridCellSize = HellFireSkillConfig.FireEffectAreaConfig.GridCellSize;
		const float MaxTraceDistance = HellFireSkillConfig.SpreadConfig.MaxTraceDistance;
		const bool bDrawDebug = HellFireSkillConfig.FireEffectAreaConfig.bDrawDebug;

		// --- 执行一小批计算 (比如20次) ---
		for (int32 i = 0; i < TracesPerInverval; ++i)
		{
			// --- 检查是否全部计算完毕 ---
			if (CurrentCalcIndex_I >= GridResolution)
			{
				// 所有计算都完成了！
				Log(n"LogHellFire", f"Time-sliced calculation finished! Found {GridCells.Num()} decal points.");

				// 停止Timer
				System::ClearAndInvalidateTimerHandle(TimeSlicingTimerHandle);

				// (可选) 在这里调用一个完成回调函数，通知其他系统数据已准备好
				OnDecalCalculationFinished();

				return; // 提前退出循环体函数
			}

						// --- 2. 计算当前格子在一维数组中的索引 ---
			const int32 CurrentCellIndex = CurrentCalcIndex_J * GridResolution + CurrentCalcIndex_I;
			// 安全检查，理论上不应该触发
			if (!GridCells.IsValidIndex(CurrentCellIndex))
			{
				// 更新索引并跳到下一次循环，防止无限循环
				UpdateCalculationIndices();
				continue;
			}

			// --- 3. 计算当前格子中心点的世界坐标，用于发射射线 ---
			const float WorldX = GridOrigin_2D.X + (CurrentCalcIndex_I + 0.5f) * GridCellSize;
			const float WorldY = GridOrigin_2D.Y + (CurrentCalcIndex_J + 0.5f) * GridCellSize;

			const FVector TraceStart(WorldX, WorldY, AreaCenterLocation.Z + 2000.f);
			const FVector TraceEnd(WorldX, WorldY, AreaCenterLocation.Z - MaxTraceDistance);

			// 直接获取要填充的格子引用
			FFlamezGridCell& CurrentCell = GridCells[CurrentCellIndex];
			FHitResult HitResult;
			FCollisionQueryParams CollisionParams;
			if (System::LineTraceSingleByChannel(HitResult, TraceStart, TraceEnd, ECollisionChannel::ECC_Camera, CollisionParams))
			{
				CurrentCell.Location = HitResult.Location;
				CurrentCell.Normal = HitResult.ImpactNormal;
				CurrentCell.bIsValidForPlacement = IsWalkableSurface(HitResult.ImpactNormal);

				if (bDrawDebug)
				{
					// 检查一个表面是否适合放置贴花
					if (IsWalkableSurface(HitResult.ImpactNormal))
					{
						System::DrawDebugLine(TraceStart, HitResult.Location, FLinearColor::Green, 100.f, 1.f);
						System::DrawDebugSphere(HitResult.Location, 50.f, 12, FLinearColor::Blue, 100.f, 1.f);
					}
					else
					{
						System::DrawDebugSphere(HitResult.Location, 50.f, 12, FLinearColor::Red, 100.f, 1.f);
					}
				}
			}
			else
			{
				if (bDrawDebug)
				{
					System::DrawDebugLine(TraceStart, TraceEnd, FLinearColor::Red, 15.f, 1.f);
				}
			}

			// --- 更新循环索引，为下一次计算做准备 ---
			UpdateCalculationIndices();
		}
	}

	access:Internal
	UFUNCTION()
	void OnDecalReadyToSpawn()
	{
		bDecalReadyToSpawn = true;
		TrySpawnDecalsIfReady();
	}

	access:Internal
    void OnDecalCalculationFinished()
	{
		bDecalCalculationFinished = true;
		TrySpawnDecalsIfReady();
	}

	access:Internal
    void TrySpawnDecalsIfReady()
	{
		if (bDecalCalculationFinished && bDecalReadyToSpawn)
		{
			// 在所有玩家周围都生成DecalArea计算伤害 注意是所有玩家周围都会生成!!!
			// 只在服务器生成, 因为只有服务器需要计算伤害所以需要在所有玩家周围生成 而客户端只需要在主控玩家周围生成渲染用的贴花
			if (Neon::IsDedicatedServerOrStandalone(this))
			{
				SpawnAllPlayersCentricDecalOnServer();
			}

			if (Neon::IsClientOrStandalone(this))
			{
				// SpawnScorchedGoundDecals();
				SpawnRandomDecals();
				// 只在本地玩家周围生成贴花
				SpawnLocalPlayerCentricDecal();
			}
		}
	}

	/**
	 * @brief 生成烧焦地面贴花
	 */
	access:Internal
    void SpawnScorchedGoundDecals()
	{
		const bool bDrawDebug = HellFireSkillConfig.FireEffectAreaConfig.bDrawDebug;
		// --- 2. 获取布局参数 ---
		const float TotalAreaSize = HellFireSkillConfig.SpreadConfig.AreaRange;				   // 整个区域的世界尺寸 60mx60m
		const float BigDecalSize = HellFireSkillConfig.FireEffectAreaConfig.ScorchedDecalSize; // 大贴花的世界尺寸 10mx10m

		// 1. 计算在大区域内，能横向和纵向放下多少个大贴花
		const int32 NumDecalsX = Math::FloorToInt(TotalAreaSize / BigDecalSize); // 6
		const int32 NumDecalsY = Math::FloorToInt(TotalAreaSize / BigDecalSize); // 6

		// 2. 计算贴花中心的偏移量（世界单位）
		const float FirstDecalCenterOffset = BigDecalSize / 2.0f; // 500cm

		// --- 3. 遍历所有大贴花的理论位置 ---
		for (int32 i = 0; i < NumDecalsX; ++i)
		{
			for (int32 j = 0; j < NumDecalsY; ++j)
			{
				// a. 计算当前大贴花中心的理论【世界坐标】
				// 我们需要GridOrigin_2D来正确定位
				const float AnchorWorldX = GridOrigin_2D.X + FirstDecalCenterOffset + i * BigDecalSize;
				const float AnchorWorldY = GridOrigin_2D.Y + FirstDecalCenterOffset + j * BigDecalSize;

				// Z值暂时不重要，因为WorldToGrid会忽略它
				const FVector AnchorWorldLocation(AnchorWorldX, AnchorWorldY, 0);

				// b. 将理论世界坐标转换为【精细网格坐标】，作为搜索的起始“锚点”
				int32 AnchorGridX = -1, AnchorGridY = -1;
				if (!WorldToGrid(AnchorWorldLocation, AnchorGridX, AnchorGridY))
				{
					// 理论上，我们的计算可以保证锚点总是在网格内。
					// 如果出现这种情况，说明计算有误或配置有问题，记录日志并跳过。
					Error(f"Big Decal anchor point ({i}, {j}) is out of grid bounds. Skipping.");
					continue;
				}

				// c. 以锚点为中心，使用螺旋搜索寻找最近的【可用】精细网格格子
				int32 FoundGridX = -1, FoundGridY = -1;
				if (FindNearestValidCell(AnchorGridX, AnchorGridY, FoundGridX, FoundGridY))
				{
					// 找到了！获取这个可用格子的详细信息
					FFlamezGridCell TargetCell = GetGridCell(FoundGridX, FoundGridY);
					FRotator DecalRotator = (-TargetCell.Normal).ToOrientationRotator();

					AScriptFlamezDecalArea ScorchedGroundDecal = SpawnActor(AScriptFlamezDecalArea, TargetCell.Location, DecalRotator);
					ScorchedGroundDecal.Initialize(EDecalType::Scorched, this, FoundGridY * GridResolution + FoundGridX, TeamID);
					ScorchedDecals.Add(ScorchedGroundDecal);

					// 在这个完美的位置和法线上生成大贴花
					if (bDrawDebug)
					{
						System::DrawDebugBox(TargetCell.Location, FVector(BigDecalSize / 2.f, BigDecalSize / 2.f, BigDecalSize / 2.f), FLinearColor::Green, FRotator::ZeroRotator, 100.f, 5.f);
						System::DrawDebugSphere(TargetCell.Location, 50.f, 12, FLinearColor::Blue, 100.f, 1.f);
					}
				}
				else
				{
					// 如果整个区域都搜索不到一个可用的点（比如整个区域都是墙或深渊）
					// 那么就放弃生成这个位置的大贴花
					Error(f"No valid placement found for big decal near anchor ({i}, {j}).");
				}
			}
		}
	}

	/**
	 * @brief 在所有的玩家周围生成火焰贴花
	 */
	access:Internal
    void SpawnAllPlayersCentricDecalOnServer()
	{
		AllPlayersCentricDecalTimerHandle = System::SetTimer(this, f"UpdateAllPlayersCentricDecals", 0.5f, true, true);
	}

	access:Internal
    void SpawnLocalPlayerCentricDecal()
	{
		LocalPlayerCentricDecalTimerHandle = System::SetTimer(this, f"UpdateLocalPlayerCentricDecals", 0.5f, true, true);
	}

	/**
	 * @brief 在玩家周围生成随机分布的火焰贴花 仅在客户端生成
	 */
	access:Internal
    void SpawnRandomDecals()
	{
		RandomDecalTimerHandle = System::SetTimer(this, f"UpdateRandomDecals", 2.f, true, true);
	}

	/**
	 * @brief 根据玩家当前位置，更新其周围的5x5小贴花网格 这个函数应该被高频率调用（比如用Timer或Tick）。
	 * @param PlayerLocation 玩家当前的世界坐标。
	 */
	access:Internal
    UFUNCTION()
	void UpdateAllPlayersCentricDecals()
	{
		TArray<AActor> CurrentPlayers = GetAllPlayerCharacters();
		CleanInvalidDataInPerPlayerDecalStates();
		// ---------------------------------------

		// --- 核心循环 ---
		for (AActor PlayerCharacter : CurrentPlayers)
		{
			if (!PlayerCharacter.IsValid_())
				continue;

			// 如果大 Map 里还没有这个玩家的条目，就给他新建一个空的状态包
			if (!PerPlayerDecalStates.Contains(PlayerCharacter))
			{
				PerPlayerDecalStates.Add(PlayerCharacter, FPlayerDecalStateWrapper());
			}

			// 【这就是你问的 InOutPlayerState 哪来的】
			// 从大 Map 里拿出属于当前玩家 P1 的那个状态包，起个名叫 MyPersonalState
			FPlayerDecalStateWrapper& MyPersonalState = PerPlayerDecalStates[PlayerCharacter];

			// 调用干活的函数，把 P1 和属于他的状态包传进去。
			// 这样函数里面就只操作这个包里的 Map，不会影响别人了。
			UpdatePlayerCentricDecals(PlayerCharacter, MyPersonalState);
		}
	}

	access:Internal
    UFUNCTION()
	void UpdateLocalPlayerCentricDecals()
	{
		AActor LocalPlayer = GetLocalControlledCharacter();
		// 如果本地玩家没了，为了防止内存泄漏，可以顺便清理一下他的状态
		if (!LocalPlayer.IsValid_())
		{
            CleanInvalidDataInPerPlayerDecalStates();
			return;
		}

		// 确保大 Map 里有本地玩家的条目
		if (!PerPlayerDecalStates.Contains(LocalPlayer))
		{
			PerPlayerDecalStates.Add(LocalPlayer, FPlayerDecalStateWrapper());
		}

		// 【关键动作】
		// 取出属于本地玩家的状态包的引用
		FPlayerDecalStateWrapper& MyLocalState = PerPlayerDecalStates[LocalPlayer];

		// 传给干活的函数
		UpdatePlayerCentricDecals(LocalPlayer, MyLocalState);
	}

    access:Internal
    void CleanInvalidDataInPerPlayerDecalStates()
    {
        // 使用迭代器直接遍历 Map
        for (auto& Iter : PerPlayerDecalStates)
        {
            AActor PlayerActorKey = Iter.GetKey();

			// 判断是否需要移除：
			// 1. Actor 句柄本身已经无效 (已被 Destroy)
			// 2. 或者 Actor 虽然还有效，但已经不在当前的玩家列表中了 (掉线/切换地图等)
			bool bShouldRemove = !PlayerActorKey.IsValid_();
			if (bShouldRemove)
			{
				// 【关键步骤】：在移除之前，通过迭代器直接获取 Value引用 进行清理
				FPlayerDecalStateWrapper& StateWrapper = Iter.GetValue();

				// 遍历对应的 Decal 进行回收
				for (TMapIterator<int32, AScriptFlamezDecalArea>& DecalPair : StateWrapper.OwnedDecals)
				{
					AScriptFlamezDecalArea DecalActor = DecalPair.GetValue();
					if (DecalActor.IsValid_())
					{
						// 可以在这里先隐藏它，确保它不再渲染
						// DecalActor.SetActorHiddenInGame(true);
						RecyclableDecals.Add(DecalActor);
					}
				}
				// 清空结构体内的数组，解除引用
				StateWrapper.OwnedDecals.Empty();

				// 【核心修复】：使用迭代器安全安全地移除当前条目。
				// RemoveCurrent() 通常在移除后会自动将迭代器指向下一个有效元素，或者结束迭代。
				Iter.RemoveCurrent();
				// 注意：调用 RemoveCurrent 后，不需要再手动调用 ++Iter。
			}
			else
			{
				// 如果没有移除当前元素，手动将迭代器推向下一个
				continue;
			}
        }
    }

	access:Internal
    void UpdatePlayerCentricDecals(const AActor PlayerCharacter, FPlayerDecalStateWrapper& InOutPlayerState)
	{
		// 1. 将玩家当前世界位置转换为网格坐标
		int32 CurrentGridX = -1, CurrentGridY = -1;
		if (!WorldToGrid(PlayerCharacter.GetActorLocation(), CurrentGridX, CurrentGridY))
		{
			// 玩家在区域外，销毁所有跟随他的贴花
			for (auto& Pair : InOutPlayerState.OwnedDecals)
			{
				RecyclableDecals.Add(Pair.GetValue());
			}
			InOutPlayerState.OwnedDecals.Empty();
			return;
		}

		// 2. 检查玩家是否移动到了新的中心格子
		const FIntPoint CurrentPlayerGridCenter(CurrentGridX, CurrentGridY);

		int32 PlayerCentricDecalGridRadius = HellFireSkillConfig.FireEffectAreaConfig.PlayerCentricDecalGridRadius;
		PlayerCentricDecalGridRadius = Math::FloorToInt(PlayerCentricDecalGridRadius / 2.f); // 转换为格子数
		NewRequiredCellIndices.Empty();
		// 3. 定义新的5x5区域
		for (int32 i = -PlayerCentricDecalGridRadius; i <= PlayerCentricDecalGridRadius; ++i)
		{
			for (int32 j = -PlayerCentricDecalGridRadius; j <= PlayerCentricDecalGridRadius; ++j)
			{
				int32 TargetX = CurrentGridX + i;
				int32 TargetY = CurrentGridY + j;
				if (IsCellValid(TargetX, TargetY))
				{
					NewRequiredCellIndices.Add(TargetY * GridResolution + TargetX);
				}
			}
		}

		// 4. 找出需要【移除】的旧贴花
		// (那些在旧区域, 但不在新区域的贴花可以被回收, 移动到新区域的格子)
		TArray<int32> KeysToRemove;
		TArray<int32> KeysToKeep;
		// 【关键修改点 1】：检查传入的专属 Map，而不是旧的全局 Map
		for (int32 NewRequiredCellIndex : NewRequiredCellIndices)
		{
			if (InOutPlayerState.OwnedDecals.Contains(NewRequiredCellIndex))
			{
				KeysToKeep.Add(NewRequiredCellIndex);
			}
		}
		// 【关键修改点 2】：检查专属 Map
		for (auto& Pair : InOutPlayerState.OwnedDecals)
		{
			if (!KeysToKeep.Contains(Pair.GetKey()))
			{
				KeysToRemove.Add(Pair.GetKey());
				RecyclableDecals.Add(Pair.GetValue());
			}
		}

		// 执行移除
		for (int32 IndexToRemove : KeysToRemove)
		{
			GridCells[IndexToRemove].bIsOccupied = false;
			// 【关键修改点 3】：从专属 Map 移除
			InOutPlayerState.OwnedDecals.Remove(IndexToRemove);
		}

		// 5. 找出需要【新增】的贴花
		// (那些在新区域，但当前不存在的贴花)
		for (int32 RequiredIndex : NewRequiredCellIndices)
		{
			// 【关键修改点 4】：检查专属 Map
			if (InOutPlayerState.OwnedDecals.Contains(RequiredIndex))
			{
				continue;
			}

			FFlamezGridCell& TargetCell = GridCells[RequiredIndex];
			// 该格子已经被占用则不生成
			if (TargetCell.bIsOccupied)
				continue;

			FRotator DecalRotator = TargetCell.Normal.ToOrientationRotator();

			AScriptFlamezDecalArea FlameGroundDecal = nullptr;
			if (RecyclableDecals.Num() > 0)
			{
				FlameGroundDecal = RecyclableDecals.Last();
				RecyclableDecals.RemoveAt(RecyclableDecals.Num() - 1);
				FlameGroundDecal.RequestRelocateTo(TargetCell.Location, DecalRotator);
			}
			else
			{
				FlameGroundDecal = SpawnActor(AScriptFlamezDecalArea, TargetCell.Location, DecalRotator, NAME_None, true);
				FlameGroundDecal.Instigator = PlayerControlledPawn;
				FinishSpawningActor(FlameGroundDecal);
                FlameGroundDecal.Initialize(EDecalType::CentricFlamez, this, RequiredIndex, TeamID);
			}

			TargetCell.bIsOccupied = true;
			// 【关键修改点 5】：加入到专属 Map
			InOutPlayerState.OwnedDecals.Add(RequiredIndex, FlameGroundDecal);
		}
	}

	int32 TotalRandomNums = 0;
	access:Internal
    UFUNCTION()
	void UpdateRandomDecals()
	{
		if (GetLocalControlledCharacter() == nullptr)
			return;

		FVector PlayerLocation = GetLocalControlledCharacter().GetActorLocation();
		int32 CurrentGridX = -1, CurrentGridY = -1;

		FIntPoint CurrentGridCenter;
		AvailableRandomCellPool.Empty();

		// --- 玩家在范围外，执行新的逻辑 ---
		if (!WorldToGrid(PlayerLocation, CurrentGridX, CurrentGridY))
		{
			// 1. 收集所有有效点并计算距离
			TArray<FGridDistanceCandidate> Candidates;
			// 预估一个容量，避免频繁重新分配内存，根据你的网格总大小调整
			int32 ReserveSize = Math::IntegerDivisionTrunc(GridCells.Num(), 15);
			Candidates.Reserve(ReserveSize);

			// 我们需要遍历整个网格来找出最近的有效点
			// 假设 GridResolution 是你网格的边长分辨率(例如100)
			// 如果没有 GridResolution，你需要用其他方式遍历所有 GridCells
			for (int32 i = 0; i < GridCells.Num(); ++i)
			{
				// 反算出 X 和 Y 以检查有效性
				int32 CellX = i % GridResolution;
				int32 CellY = Math::IntegerDivisionTrunc(i, GridResolution);

				if (IsCellValid(CellX, CellY))
				{
					const FVector& CellLoc = GridCells[i].Location;
					// 计算到玩家的2D距离平方 (忽略Z轴，保持和你WorldToGrid逻辑一致)
					float DistSq = CellLoc.DistSquaredXY(PlayerLocation) / 1000.f;
					Candidates.Add(FGridDistanceCandidate(i, DistSq));
				}
			}

			// 如果没有有效点，直接返回
			if (Candidates.Num() <= 0)
				return;

			// 2. 按距离排序 (依靠结构体的 opCmp 或传入比较 Lambda)
			// Angelscript 数组排序通常如下:
			Candidates.Sort();

			// 3. 定义参数：我们要找最近的多少个候选点，以及从中选出多少个。
			const int32 MaxCandidatesToConsider = 40; // 考察距离最近的前200个点，这个范围越大，结果越散布
			const int32 TargetSelectionCount = 20;	  // 你要求选出的点数量

			// 确定实际考察的候选池大小（不能超过总有效点数）
			int32 ActualCandidateBandSize = Math::Min(Candidates.Num(), MaxCandidatesToConsider);
			// 确定实际要选出的数量（不能超过候选池大小）
			int32 ActualToSelect = Math::Min(ActualCandidateBandSize, TargetSelectionCount);

			// 准备一个临时索引数组用于随机抽取机制
			TArray<int32> SelectionIndices;
			for (int32 i = 0; i < ActualCandidateBandSize; ++i)
			{
				SelectionIndices.Add(i);
			}

			// 4. 从前 N 个最近的候选中随机抽取 M 个
			for (int32 i = 0; i < ActualToSelect; ++i)
			{
				// 在剩余的候选索引中随机挑一个
				int32 RandIdxInSelection = Math::RandRange(0, SelectionIndices.Num() - 1);
				// 获取它在 Candidates 数组中对应的真实索引（即距离排名的名次）
				int32 CandidateRankIndex = SelectionIndices[RandIdxInSelection];

				// 添加到最终可用池
				AvailableRandomCellPool.Add(Candidates[CandidateRankIndex].CellIndex);

				// 移除这个已选过的索引，确保不重复抽取
				SelectionIndices.RemoveAtSwap(RandIdxInSelection);
			}

			// 此时 AvailableRandomCellPool 里已经有最多50个离玩家最近且分布有些随机的点了。
			// 流程会继续向下走到通用的生成逻辑。
		}
		else // 玩家在范围内, 则在玩家周围选点
		{
			CurrentGridCenter = FIntPoint(CurrentGridX, CurrentGridY);
			// --- 步骤 2 (全新实现): 通过“环形遍历”构建“甜甜圈”可用池 ---
			int32 RandomAreaRadius = HellFireSkillConfig.FireEffectAreaConfig.PlayerRandomDecalSelectionGridRadius; // 10x10的半径 (i,j from -5 to 5)
			int32 PlayerAreaRadius = HellFireSkillConfig.FireEffectAreaConfig.PlayerCentricDecalGridRadius;			// 5x5的半径 (i,j from -2 to 2)
			PlayerAreaRadius = Math::FloorToInt(PlayerAreaRadius / 2.f);											//
            RandomAreaRadius = Math::FloorToInt(RandomAreaRadius / 2.f);											//

			// 我们只遍历那些在5x5区域【之外】，但在10x10区域【之内】的环
			// 所以循环的起始层级是 PlayerAreaRadius + 1
			for (int32 level = PlayerAreaRadius + 1; level <= RandomAreaRadius; ++level)
			{
				// 遍历第 level 圈的所有格子
				// 这段代码和螺旋搜索非常像
				for (int32 i = -level; i <= level; ++i)
				{
					for (int32 j = -level; j <= level; ++j)
					{
						// 只处理当前圈的边界，跳过内部已处理过的环
						if (Math::Abs(i) != level && Math::Abs(j) != level)
						{
							continue;
						}

						const int32 TargetX = CurrentGridX + i;
						const int32 TargetY = CurrentGridY + j;

						if (IsCellValid(TargetX, TargetY))
						{
							int32 CellIndex = TargetY * GridResolution + TargetX;
							AvailableRandomCellPool.Add(CellIndex);
						}
					}
				}
			}
		}

		if (AvailableRandomCellPool.Num() <= 0)
			return;

		// --- 3. 从新的可用池中随机挑选40个位置 ---
		// 如果可用位置不足40个，就取所有可用的位置
		int32 NumToPlace = Math::Min(HellFireSkillConfig.FireEffectAreaConfig.MaxNumOfPlayerRandomDecals, AvailableRandomCellPool.Num());
		// 需要新生成的贴花数量
		int32 NumToSpawn = Math::Max(NumToPlace - RandomDecals.Num(), 0);
		Log(n"LogFlamezDecal", f"Random Decals: {RandomDecals.Num()}, Need To Spawn: {NumToSpawn}");
		// 生成贴花
		for (int32 i = 0; i < NumToSpawn; ++i)
		{
			// 随机选择一个空位
			int32 RandomEmptyCellIndex = Math::RandRange(0, AvailableRandomCellPool.Num() - 1);
			int32 TargetCellIndex = AvailableRandomCellPool[RandomEmptyCellIndex];
			// 把它从空位列表中移除，避免重复分配
			AvailableRandomCellPool.RemoveAtSwap(RandomEmptyCellIndex);

			// 获取新格子的数据
			FFlamezGridCell& NewCell = GridCells[TargetCellIndex];
			// 格子可能会被占用, 因为RandomDecals会随机移动位置, 并且玩家脚底下的5x5区域也会占用格子, 所以这里要检查
			if (NewCell.bIsOccupied) continue;

			FRotator DecalRotator = (-NewCell.Normal).ToOrientationRotator();
			AScriptFlamezDecalArea DecalToRelocate = SpawnActor(AScriptFlamezDecalArea, NewCell.Location, DecalRotator);
			DecalToRelocate.Initialize(EDecalType::RandomFlamez, this, TargetCellIndex, TeamID);
			// 更新我们的记录
			RandomDecals.Add(TargetCellIndex, DecalToRelocate);
			NewCell.bIsOccupied = true;
			TotalRandomNums += 1;
		}
		
		Log(n"LogFlamezDecal", f"Total Random Decals Nums: {TotalRandomNums}");
		Log(n"LogFlamezDecal", f"Total Random Decals Spawned So Far: {RandomDecals.Num()}");
	}

	/**
	 * @brief 清除所有贴花
	 */
	void Clear()
	{
		for (AScriptFlamezDecalArea ScorchedDecal : ScorchedDecals)
		{
			if (ScorchedDecal.IsValid_())
			{
				ScorchedDecal.TryDestroySelf();
			}
		}
		ScorchedDecals.Empty();

		// 【添加新的】 清理新结构里的所有状态
		// 遍历大 Map 里的每一个玩家条目
		for (auto& PlayerPair : PerPlayerDecalStates)
		{
			// 取出该玩家的状态包引用
			FPlayerDecalStateWrapper& StateWrapper = PlayerPair.GetValue();
			// 遍历包里的贴花 Actor 进行销毁
			for (auto& DecalPair : StateWrapper.OwnedDecals)
			{
				AScriptFlamezDecalArea& DecalArea = DecalPair.GetValue();
				if (DecalArea.IsValid_())
				{
					DecalArea.TryDestroySelf();
				}
			}
			// 清空包里的 Map
			StateWrapper.OwnedDecals.Empty();
		}
		// 最后清空大 Map
		PerPlayerDecalStates.Empty();

		for (TMapIterator<int32, AScriptFlamezDecalArea> Pair : RandomDecals)
		{
			AScriptFlamezDecalArea& DecalArea = Pair.GetValue();
			if (DecalArea != nullptr)
			{
				DecalArea.TryDestroySelf();
			}
		}
		Log(n"LogFlamezDecal", f"Total Random Decals Cleared: {RandomDecals.Num()}");
		RandomDecals.Empty();

		// 销毁回收池中的贴花
		for (AScriptFlamezDecalArea RecyclableDecal : RecyclableDecals)
		{
			if (RecyclableDecal != nullptr)
			{
				RecyclableDecal.DestroyActor();
			}
		}

		System::ClearAndInvalidateTimerHandle(AllPlayersCentricDecalTimerHandle);
		System::ClearAndInvalidateTimerHandle(LocalPlayerCentricDecalTimerHandle);
		System::ClearAndInvalidateTimerHandle(RandomDecalTimerHandle);
	}

	access:Internal
    AActor GetLocalControlledCharacter()
	{
		// 客户端获取自己的主控角色
		if (Neon::IsClientOrStandalone(this))
		{
			AActor LocalPlayerCharacter = Gameplay::GetPlayerCharacter(0);
			return LocalPlayerCharacter;
		}
		return nullptr;
	}

	access:Internal
    TArray<AActor> GetAllPlayerCharacters()
	{
		TArray<AActor> PlayerCharacters;
		AGameStateBase GameState = Gameplay::GetGameState();
		for (APlayerState PS : GameState.PlayerArray)
		{
			ALyraPlayerState LyraPS = Cast<ALyraPlayerState>(PS);
			if (!LyraPS.IsValid_() || LyraPS.IsABot())
				continue;

			AActor PlayerCharacter = LyraPS.GetPawn();
			if (PlayerCharacter.IsValid_())
			{
				PlayerCharacters.Add(PlayerCharacter);
			}
		}
		return PlayerCharacters;
	}
}