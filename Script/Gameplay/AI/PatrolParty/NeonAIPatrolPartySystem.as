
enum ENeonPatrolDynamicTargetMode
{
	Disabled,
	Retarget,
	ForwardProgression
};

// 可达性判断策略：成本与精度不同
enum ENeonPatrolReachabilityStrategy
{
	ProjectOnly,		// 快速：仅投射终点
	ProjectThenRaycast, // 中等：投射后做一次导航射线
	Raycast,			// 中等：从起点导航射线
	PathfindWithActor,	// 精准：带 PathOwner（含导航过滤/尺寸）同步寻路
	PathfindDefaultNav	// 精准：默认导航数据，同步寻路
};

USTRUCT()
struct FPatrolPartyRuntime
{
	int32 PartyId = -1;
	int32 SquadId = -1;
	FVector TargetLocation;
	FVector OriginLocation;
	FVector SpawnLocation;

	// 校验倒计时。每帧减去 DeltaTime。
	float ValidateTimer = 0.f;

	// 自从到达目标后经过的时间（用于卡死检测）。
	float StuckTimer = 0.f;

	// 是否已因无法找到新目标而卡住
	bool bIsStuck = false;

	// 是否正在扫描中
	bool bInSweepSearch = false;

	// 当前扫描索引 (用于中心扩散式搜索：0->+3, 1->-3, 2->+6, 3->-6...)
	int32 CurrentSweepIndex = 0;

	// 当前周期的随机抖动 (Jitter)
	float SweepJitter = 0.f;

	// 扫描起始参考点（一旦开始扫描就不再变动，直到成功或放弃）
	FVector SearchOrigin;
	// 扫描起始航向向量
	FVector SearchDir;

	// 队伍成员（包括 Actor 和 MassEntity，但在 System 里主要维护 Actor 对象的引用）
	// System 也负责监听 Actor 的死亡销毁，从而更新名单。
	TArray<AActor> Members;
	TArray<FMassEntityHandle> EntityHandles;

	// 历史有效巡逻点列表 (用于卡死恢复)
	TArray<FVector> HistoryLocations;

	float NoObjectTime = 0.f;
	bool bTooFarAwayFromPlayer = false;
	float MaxPatrolDistance = 20000.f; // Max distance from players before culling

	// Config

	ENeonFormationType FormationType = ENeonFormationType::Wedge;
	float FormationSpacing = 50.f;
	float StaleCleanupTime = 20.f;
	FGameplayTag SquadTemplateTag;
};

USTRUCT()
struct FPatrolReachabilityResult
{
	bool bReachable = false;
	FVector AdjustedGoal = FVector::ZeroVector;
	FVector HitLocation = FVector::ZeroVector;
	float PathLength = 0.f;
};

/*
	巡逻队系统 (Patrol Party System)

	职责：
	1. 管理所有通过 Delivery 投放的巡逻队生命周期 (FPatrolPartyRuntime)。
	2. 执行巡逻队的目标点有效性检测、自动重定向、卡死恢复。
	3. 在巡逻队所有成员死亡或失效后，执行清理。
	4. 只有在 Authority 端 (DS/Server) 运行。
*/
class UNeonAIPatrolPartySystem : UScriptWorldSubsystem
{
	// ---- Config (可由外部设置或读取默认值) ----

	// 目标点有效性检测间隔
	UPROPERTY(EditAnywhere, Category = "TargetValidation")
	float TargetCheckInterval = 2.0f;

	// 目标点失效距离系数 (Threshold = MaxDistance * Scale)
	UPROPERTY(EditAnywhere, Category = "TargetValidation")
	float TargetDistanceScale = 1.5f;

	// 动态目标策略模式
	UPROPERTY(EditAnywhere, Category = "TargetValidation")
	ENeonPatrolDynamicTargetMode DynamicTargetMode = ENeonPatrolDynamicTargetMode::ForwardProgression;

	// 前进延伸步长
	UPROPERTY(EditAnywhere, Category = "TargetValidation", meta = (EditCondition = "DynamicTargetMode == ENeonPatrolDynamicTargetMode::ForwardProgression"))
	float ForwardProgressionStep = 2500.f;

	// 目标到达判定半径
	UPROPERTY(EditAnywhere, Category = "TargetValidation", meta = (EditCondition = "DynamicTargetMode == ENeonPatrolDynamicTargetMode::ForwardProgression"))
	float TargetReachedThreshold = 500.f;

	// 前进延伸最大重试时间（秒）。如果超过此时间仍找不到新点，则视为卡住
	UPROPERTY(EditAnywhere, Category = "TargetValidation", meta = (EditCondition = "DynamicTargetMode == ENeonPatrolDynamicTargetMode::ForwardProgression"))
	float MaxProgressionRetryTime = 3.0f;

	// 前进延伸扫描范围 (+/- 角度)
	UPROPERTY(EditAnywhere, Category = "TargetValidation", meta = (EditCondition = "DynamicTargetMode == ENeonPatrolDynamicTargetMode::ForwardProgression"))
	float ProgressionSearchSpread = 90.0f;

	// 前进延伸扫描步长 (角度)
	UPROPERTY(EditAnywhere, Category = "TargetValidation", meta = (EditCondition = "DynamicTargetMode == ENeonPatrolDynamicTargetMode::ForwardProgression"))
	float ProgressionSearchStep = 3.0f;

	// 单次校验尝试扫描的最大点数
	UPROPERTY(EditAnywhere, Category = "TargetValidation", meta = (EditCondition = "DynamicTargetMode == ENeonPatrolDynamicTargetMode::ForwardProgression"))
	int32 MaxProgressionSearchPerUpdate = 1;

	// 当巡逻队卡住时，是否将其目标重置为初始生成位置
	UPROPERTY(EditAnywhere, Category = "TargetValidation", meta = (EditCondition = "DynamicTargetMode == ENeonPatrolDynamicTargetMode::ForwardProgression"))
	bool bBackToHistoryPointOnStuck = true;

	// 重定向触发距离系数
	UPROPERTY(EditAnywhere, Category = "TargetValidation", meta = (EditCondition = "DynamicTargetMode == ENeonPatrolDynamicTargetMode::Retarget"))
	float RetargetDistanceScale = 1.0f;

	// 巡逻队在无有效对象存在时的清理阈值（秒）
	UPROPERTY(EditAnywhere, Category = "Cleanup")
	float PartyStaleCleanupTime = 20.f;

	// 可达性各策略单帧调用上限（昂贵策略需严控）
	UPROPERTY(EditAnywhere, Category = "Reachability")
	int32 MaxProjectPerTick = 128;
	UPROPERTY(EditAnywhere, Category = "Reachability")
	int32 MaxProjectRaycastPerTick = 64;
	UPROPERTY(EditAnywhere, Category = "Reachability")
	int32 MaxRaycastPerTick = 64;
	UPROPERTY(EditAnywhere, Category = "Reachability")
	int32 MaxPathfindWithActorPerTick = 8;
	UPROPERTY(EditAnywhere, Category = "Reachability")
	int32 MaxPathfindDefaultNavPerTick = 8;
	// 动态前进选点所用的可达性策略
	UPROPERTY(EditAnywhere, Category = "TargetValidation|Reachability")
	ENeonPatrolReachabilityStrategy ProgressionReachabilityStrategy = ENeonPatrolReachabilityStrategy::PathfindWithActor;

	// ---- Runtime State ----

	UPROPERTY(Transient, NotVisible)
	TMap<int32, FPatrolPartyRuntime> PartyRuntimes;

	UPROPERTY(Transient, NotVisible)
	TMap<AActor, int32> ActorToPartyMap;

	// Mass 实体 -> 巡逻队 的映射，方便实体延迟生成 Actor 时自动接入队伍
	UPROPERTY(Transient, NotVisible)
	TMap<FMassEntityHandle, int32> EntityToPartyMap;
	// 单帧策略调用计数
	UPROPERTY(Transient, NotVisible)
	TMap<ENeonPatrolReachabilityStrategy, int32> ReachabilityCallCount;

	UPROPERTY(Transient, NotVisible)
	bool bDebug = true; // Default debug on for testing, can be toggled

	// ---- Interface ----

	UFUNCTION(BlueprintOverride)
	bool ShouldCreateSubsystem(UObject Outer) const
	{
		UWorld World = Cast<UWorld>(Outer);
		if (IsValid(World))
		{
			return World.GetNetMode() != ENetMode::NM_Client;
		}
		return false;
	}

	UFUNCTION(BlueprintOverride)
	void Initialize()
	{
		PartyRuntimes.Reset();
		ActorToPartyMap.Reset();
		EntityToPartyMap.Reset();
	}

	UFUNCTION(BlueprintOverride)
	void Deinitialize()
	{
		PartyRuntimes.Reset();
		ActorToPartyMap.Reset();
		EntityToPartyMap.Reset();
	}

	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaTime)
	{
		ReachabilityCallCount.Reset(); // 每帧清零策略预算

		if (PartyRuntimes.IsEmpty())
		{
			return;
		}

		CleanupStaleParties(DeltaTime);

		// Process Target Validity
		TArray<int32> PartyIds;
		PartyRuntimes.GetKeys(PartyIds);

		for (int32 PartyId : PartyIds)
		{
			if (!PartyRuntimes.Contains(PartyId))
				continue;

			FPatrolPartyRuntime& Party = PartyRuntimes[PartyId];
			Party.ValidateTimer -= DeltaTime;

			if (Party.ValidateTimer <= 0.f)
			{
				bool bNeedsQuickNextCheck = ProcessPartyTargetValidity(Party, DeltaTime);

				// Update timer
				Party.ValidateTimer = bNeedsQuickNextCheck ? 0.f : TargetCheckInterval;
			}
		}
	}

	bool HasParty(int32 PartyId) const
	{
		return PartyRuntimes.Contains(PartyId);
	}

	// 注册队伍（当 Spawner 开始生成一组新的 Patrol Party 时调用）
	void RegisterParty(int32 PartyId, FVector TargetLocation, FVector OriginLocation, FVector SpawnLoc, int32 SquadId, float MaxDist, ENeonFormationType FormationType, float FormationSpacing, float CleanupTime, FGameplayTag SquadTemplateTag)
	{
		if (PartyRuntimes.Contains(PartyId))
		{
			// Already exists, just update info if needed
			return;
		}

		FPatrolPartyRuntime Runtime;
		Runtime.PartyId = PartyId;
		Runtime.TargetLocation = TargetLocation;
		Runtime.OriginLocation = OriginLocation;
		Runtime.SpawnLocation = SpawnLoc;
		Runtime.SquadId = SquadId;
		Runtime.MaxPatrolDistance = MaxDist;
		Runtime.ValidateTimer = Math::RandRange(0.f, TargetCheckInterval);

		Runtime.HistoryLocations.Add(SpawnLoc);
		Runtime.HistoryLocations.Add(TargetLocation);

		Runtime.FormationType = FormationType;
		Runtime.FormationSpacing = FormationSpacing;
		Runtime.StaleCleanupTime = CleanupTime;
		Runtime.SquadTemplateTag = SquadTemplateTag;

		PartyRuntimes.Add(PartyId, Runtime);

		if (bDebug)
		{
			VLogTxt(f"[PatrolSystem] Registered Party {PartyId} Target={TargetLocation} Squad={SquadId}");
		}
	}

	// 注册队员（当 Spawner 生成出 Actor 时调用）
	void RegisterMember(int32 PartyId, AActor Member)
	{
		if (PartyId < 0 || !IsValid(Member))
		{
			return;
		}

		// 确保 Party 存在
		if (!PartyRuntimes.Contains(PartyId))
		{
			Warning(f"[PatrolSystem] RegisterMember lazy-creating Party {PartyId}. Spawner sync miss?");
			FPatrolPartyRuntime DefaultRuntime;
			DefaultRuntime.PartyId = PartyId;
			PartyRuntimes.Add(PartyId, DefaultRuntime);
		}

		FPatrolPartyRuntime& Runtime = PartyRuntimes[PartyId];
		if (!Runtime.Members.Contains(Member))
		{
			Runtime.Members.Add(Member);
			ActorToPartyMap.Add(Member, PartyId);

			// 绑定死亡事件
			BindMemberEvents(Member);

			// Squad Management
			UNeonSquadManagerSubsystem SquadManager = UNeonSquadManagerSubsystem::Get();
			if (IsValid(SquadManager))
			{
				if (Runtime.SquadId == -1)
				{
					// Create Squad Inline
					TArray<AActor> InitialMembers;
					InitialMembers.Add(Member);
					Runtime.SquadId = SquadManager.CreateSquadWithTemplateTag(InitialMembers, Runtime.SquadTemplateTag);

					// Apply Config
					UNeonSquadController SquadController = SquadManager.GetSquadController(Runtime.SquadId);
					if (IsValid(SquadController))
					{
						SquadController.SetFormationType(Runtime.FormationType);
						SquadController.SetFormationSpacing(Runtime.FormationSpacing);
					}
					if (bDebug)
						VLogTxt(f"[PatrolSystem] Created Squad {Runtime.SquadId} for Party {Runtime.PartyId}");
				}
				else
				{
					TArray<AActor> NewMembers;
					NewMembers.Add(Member);
					SquadManager.AddMembersToSquad(Runtime.SquadId, NewMembers);
				}
			}
		}

		// 下发初始巡逻目标（Spawner 仅提供数据，具体绑定由系统负责）
		ApplyPatrolTargetToActor(Member, Runtime.TargetLocation);
	}

	// 注册 Mass 实体句柄，便于回收时一并 Despawn，并在 Actor 生成时自动接入队伍
	void RegisterEntityHandle(int32 PartyId, FMassEntityHandle EntityHandle)
	{
		if (PartyId < 0 || !NeonMassAI::IsValidEntityHandle(EntityHandle))
		{
			return;
		}

		if (!PartyRuntimes.Contains(PartyId))
		{
			Warning(f"[PatrolSystem] RegisterEntityHandle lazy-creating Party {PartyId}. Spawner sync miss?");
			FPatrolPartyRuntime DefaultRuntime;
			DefaultRuntime.PartyId = PartyId;
			PartyRuntimes.Add(PartyId, DefaultRuntime);
		}

		FPatrolPartyRuntime& Runtime = PartyRuntimes[PartyId];
		if (!Runtime.EntityHandles.Contains(EntityHandle))
		{
			Runtime.EntityHandles.Add(EntityHandle);
		}
		EntityToPartyMap.Add(EntityHandle, PartyId);

		UNeonMassAIEntitySubsystem MassEntitySubsystem = UNeonMassAIEntitySubsystem::Get();
		if (IsValid(MassEntitySubsystem))
		{
			// Actor 可能因 LOD 反复生成，委托保留到队伍回收为止
			MassEntitySubsystem.BindEntityActorSpawnedDelegate(EntityHandle, this, n"OnEntityActorSpawned");
		}
	}

	void RemoveMember(AActor Member)
	{
		if (!ActorToPartyMap.Contains(Member))
		{
			return;
		}
		int32 PartyId = ActorToPartyMap[Member];
		ActorToPartyMap.Remove(Member);

		UnbindMemberEvents(Member);

		if (PartyRuntimes.Contains(PartyId))
		{
			FPatrolPartyRuntime& Runtime = PartyRuntimes[PartyId];
			Runtime.Members.Remove(Member);

			if (Runtime.SquadId != -1)
			{
				UNeonSquadManagerSubsystem SquadManager = UNeonSquadManagerSubsystem::Get();
				if (IsValid(SquadManager))
				{
					// Remove from Squad logic?
					// Usually squad manager handles removal if actor dies?
					// But we should explicitly remove if we are managing logic.
					SquadManager.RemoveMemberFromSquad(Runtime.SquadId, Member);
				}
			}
		}
	}

	// ---- Internal Logic ----

	void BindMemberEvents(AActor Member)
	{
		ANeonAICharacter AIChar = Cast<ANeonAICharacter>(Member);
		if (IsValid(AIChar))
		{
			AIChar.OnCharacterDeath.AddUFunction(this, n"OnMemberDead");
			AIChar.RegisterOnActorPooled(this, n"OnMemberRecycled", true);
		}
	}

	void UnbindMemberEvents(AActor Member)
	{
		ANeonAICharacter AIChar = Cast<ANeonAICharacter>(Member);
		if (IsValid(AIChar))
		{
			AIChar.OnCharacterDeath.UnbindObject(this);
			AIChar.RegisterOnActorPooled(this, n"OnMemberRecycled", false);
		}
	}

	UFUNCTION()
	void OnMemberDead(ACharacter DeadCharacter)
	{
		RemoveMember(DeadCharacter);
	}

	UFUNCTION()
	void OnMemberRecycled(ACharacter RecycledCharacter)
	{
		RemoveMember(RecycledCharacter);
	}

	// Mass 实体生成 Actor 后回调，自动把 Actor 纳入对应巡逻队
	UFUNCTION()
	void OnEntityActorSpawned(FMassEntityHandle EntityHandle, AActor Actor)
	{
		if (!EntityToPartyMap.Contains(EntityHandle))
		{
			return;
		}
		int32 PartyId = EntityToPartyMap[EntityHandle];

		if (IsValid(Actor))
		{
			RegisterMember(PartyId, Actor);
		}
	}

	// ---- Reachability ----
	bool ConsumeReachabilityBudget(ENeonPatrolReachabilityStrategy Strategy)
	{
		int32 MaxCount = 0;
		switch (Strategy)
		{
			case ENeonPatrolReachabilityStrategy::ProjectOnly:
				MaxCount = MaxProjectPerTick;
				break;
			case ENeonPatrolReachabilityStrategy::ProjectThenRaycast:
				MaxCount = MaxProjectRaycastPerTick;
				break;
			case ENeonPatrolReachabilityStrategy::Raycast:
				MaxCount = MaxRaycastPerTick;
				break;
			case ENeonPatrolReachabilityStrategy::PathfindWithActor:
				MaxCount = MaxPathfindWithActorPerTick;
				break;
			case ENeonPatrolReachabilityStrategy::PathfindDefaultNav:
				MaxCount = MaxPathfindDefaultNavPerTick;
				break;
			default:
				MaxCount = 0;
				break;
		}

		int32& Count = ReachabilityCallCount.FindOrAdd(Strategy);
		if (MaxCount > 0 && Count >= MaxCount)
		{
			Warning(f"[PatrolSystem] Reachability budget exceeded for {Strategy} (Max={MaxCount})");
			return false;
		}
		Count++;
		return true;
	}

	FPatrolReachabilityResult EvaluateReachability(const FVector& Start, const FVector& Goal, ENeonPatrolReachabilityStrategy Strategy, const FVector& InQueryExtent = FVector::ZeroVector, AActor PathOwner = nullptr)
	{
		FPatrolReachabilityResult Result;
		Result.AdjustedGoal = Goal;

		if (!ConsumeReachabilityBudget(Strategy))
		{
			return Result; // 超预算直接失败
		}

		UWorld World = GetWorld();
		if (!IsValid(World))
		{
			return Result;
		}
		auto _World = FAngelscriptGameThreadScopeWorldContext(World);

		UNavigationSystemV1 NavSys = UNavigationSystemV1::GetNavigationSystem();
		if (!IsValid(NavSys))
		{
			return Result;
		}

		switch (Strategy)
		{
			case ENeonPatrolReachabilityStrategy::ProjectOnly:
			{
				FVector Projected;
				// WorldContext 隐式传入（AS 调用与蓝图一致）
				if (UNavigationSystemV1::ProjectPointToNavigation(Goal, Projected, nullptr, nullptr, InQueryExtent))
				{
					Result.AdjustedGoal = Projected;
					Result.bReachable = true;
				}
				break;
			}
			case ENeonPatrolReachabilityStrategy::ProjectThenRaycast:
			{
				FVector Projected;
				if (UNavigationSystemV1::ProjectPointToNavigation(Goal, Projected, nullptr, nullptr, InQueryExtent))
				{
					FVector HitLoc;
					bool bHit = UNavigationSystemV1::NavigationRaycast(Start, Projected, HitLoc, nullptr);
					Result.HitLocation = HitLoc;
					Result.AdjustedGoal = bHit ? HitLoc : Projected;
					Result.bReachable = !bHit;
				}
				break;
			}
			case ENeonPatrolReachabilityStrategy::Raycast:
			{
				FVector HitLoc;
				bool bHit = UNavigationSystemV1::NavigationRaycast(Start, Goal, HitLoc, nullptr);
				Result.HitLocation = HitLoc;
				Result.AdjustedGoal = bHit ? HitLoc : Goal;
				Result.bReachable = !bHit;
				break;
			}
			case ENeonPatrolReachabilityStrategy::PathfindWithActor:
			{
				if (!IsValid(PathOwner))
				{
					Warning("[PatrolSystem] PathfindWithActor requires PathOwner");
					break;
				}

				// 先将目标投射到导航，避免在悬空/不可行区域做昂贵寻路
				FVector TargetOnNav = Goal;
				FVector Projected;
				if (UNavigationSystemV1::ProjectPointToNavigation(Goal, Projected, nullptr, nullptr, InQueryExtent))
				{
					TargetOnNav = Projected;
				}
				else
				{
					break; // 投射失败直接视为不可达
				}

				UNavigationPath NavPath = nullptr;
				if (NeonAI::QueryNavPathSync(PathOwner, Start, TargetOnNav, NavPath) && IsValid(NavPath))
				{
					Result.PathLength = NavPath.GetPathLength();
					Result.bReachable = !NavPath.IsPartial();

					TArray<FVector> Points = NavPath.PathPoints;
					if (!Points.IsEmpty())
					{
						Result.AdjustedGoal = Points.Last();
					}
				}
				break;
			}
			case ENeonPatrolReachabilityStrategy::PathfindDefaultNav:
			{
				FVector TargetOnNav = Goal;
				FVector Projected;
				if (UNavigationSystemV1::ProjectPointToNavigation(Goal, Projected, nullptr, nullptr, InQueryExtent))
				{
					TargetOnNav = Projected;
				}
				else
				{
					break; // 投射失败直接视为不可达
				}

				UNavigationPath NavPath = nullptr;
				if (NeonAI::QueryNavPathSyncWithDefaultNavData(Start, TargetOnNav, NavPath) && IsValid(NavPath))
				{
					Result.PathLength = NavPath.GetPathLength();
					Result.bReachable = !NavPath.IsPartial();

					TArray<FVector> Points = NavPath.PathPoints;
					if (!Points.IsEmpty())
					{
						Result.AdjustedGoal = Points.Last();
					}
				}
				break;
			}
			default:
				break;
		}

		return Result;
	}

	void CleanupStaleParties(float DeltaTime)
	{
		if (PartyRuntimes.IsEmpty())
			return;

		TArray<int32> PartiesToRemove;
		TArray<int32> Keys;
		PartyRuntimes.GetKeys(Keys);

		for (int32 PartyId : Keys)
		{
			if (!PartyRuntimes.Contains(PartyId))
				continue;

			FPatrolPartyRuntime& Runtime = PartyRuntimes[PartyId];

			if (Runtime.bTooFarAwayFromPlayer)
			{
				PartiesToRemove.Add(PartyId);
				if (bDebug)
					VLogTxt(f"[PatrolSystem] Stale Too Far Party {PartyId} removed.");
				continue;
			}

			// Validate Members
			bool bHasValidActor = false;
			for (int32 i = Runtime.Members.Num() - 1; i >= 0; i--)
			{
				if (IsValid(Runtime.Members[i]))
				{
					bHasValidActor = true;
				}
				else
				{
					Runtime.Members.RemoveAt(i);
				}
			}
			// Validate Mass Handles (Entities might remain even if Actors are gone? For now assume Entity logic handled externally/Spawner or simple cleanup)
			// Ideally System tracks Entities too if they are part of Party.
			// For now, simplify: if no Actors, consider it empty/stale counter starts.

			if (bHasValidActor)
			{
				Runtime.NoObjectTime = 0.f;
			}
			else
			{
				Runtime.NoObjectTime += DeltaTime;
			}

			// PartyRuntimes[PartyId] = Runtime; // Commit back struct

			if (Runtime.NoObjectTime >= Runtime.StaleCleanupTime)
			{
				PartiesToRemove.Add(PartyId);
				if (bDebug)
					VLogTxt(f"[PatrolSystem] Stale Party {PartyId} removed.");
			}
		}

		for (int32 PartyId : PartiesToRemove)
		{
			RecycleParty(PartyId);
		}
	}

	void RecycleParty(int32 PartyId)
	{
		if (!PartyRuntimes.Contains(PartyId))
			return;
		FPatrolPartyRuntime& Runtime = PartyRuntimes[PartyId];

		// 1. Despawn Entities (if any tracked) - Spawner logic had MassEntity support,
		// System should ideally hold Handles too if we want full parity.
		// Adding Handles to struct.
		UNeonMassAIEntitySubsystem MassSubsystem = UNeonMassAIEntitySubsystem::Get();
		if (IsValid(MassSubsystem) && !Runtime.EntityHandles.IsEmpty())
		{
			MassSubsystem.DespawnEntities(Runtime.EntityHandles);
		}
		for (FMassEntityHandle Handle : Runtime.EntityHandles)
		{
			EntityToPartyMap.Remove(Handle);
		}

		// 2. Destroy/Kill Actors
		for (AActor Member : Runtime.Members)
		{
			if (!IsValid(Member))
				continue;

			// 解绑委托，避免在死亡时触发事件，动态修改Runtime.Member，造成迭代报错
			UnbindMemberEvents(Member);

			ANeonAICharacter AIChar = Cast<ANeonAICharacter>(Member);
			if (IsValid(AIChar))
			{
				AIChar.KillSelf("PatrolSystemRecycle");
			}
			else
			{
				Member.DestroyActor();
			}

			// Cleanup map
			ActorToPartyMap.Remove(Member);
		}

		// 3. Disband Squad
		if (Runtime.SquadId != -1)
		{
			UNeonSquadManagerSubsystem SquadManager = UNeonSquadManagerSubsystem::Get();
			if (IsValid(SquadManager))
			{
				SquadManager.DisbandSquad(Runtime.SquadId);
			}
		}

		PartyRuntimes.Remove(PartyId);
	}

	// ---- Logic Reuse from Spawner ----

	bool ProcessPartyTargetValidity(FPatrolPartyRuntime& Party, float DeltaTime)
	{
		// 简化逻辑：只检测 Leader 或 成员 平均位置
		FVector ReferencePos = FVector::ZeroVector;
		bool bRefFound = false;

		UNeonSquadManagerSubsystem SquadManager = UNeonSquadManagerSubsystem::Get();
		if (IsValid(SquadManager) && Party.SquadId != -1)
		{
			UNeonSquadController SquadController = SquadManager.GetSquadController(Party.SquadId);
			if (IsValid(SquadController))
			{
				AActor Leader = SquadController.GetLeader();
				if (IsValid(Leader))
				{
					ReferencePos = Leader.GetActorLocation();
					bRefFound = true;
				}
			}
		}

		if (!bRefFound && !Party.Members.IsEmpty())
		{
			FVector Sum = FVector::ZeroVector;
			int32 Count = 0;
			for (AActor M : Party.Members)
			{
				if (IsValid(M))
				{
					Sum += M.GetActorLocation();
					Count++;
				}
			}
			if (Count > 0)
			{
				ReferencePos = Sum / float(Count);
				bRefFound = true;
			}
		}

		if (!bRefFound)
			return false; // No members active

		// Check Distance to Players (for culling)
		// Need to replicate 'CollectValidPlayers' or assume culling is important.
		// Assuming GetMinDistanceToPlayers logic:
		bool bHasValidPlayer = true;
		float MinDistToPlayers = GetDistanceToNearestPlayer(ReferencePos, bHasValidPlayer);
		float TargetDistToPlayers = GetDistanceToNearestPlayer(Party.TargetLocation, bHasValidPlayer);

		// Calculate Thresholds (could be cached or passed in)
		// Hardcoding/Computing based on config
		// Need access to Spawner configs? Or System has its own copy (added to System properties).

		// Use user-defined properties in System
		// Logic A: Max Distance Check (Use Runtime.MaxPatrolDistance)
		float DespawnDist = Party.MaxPatrolDistance * TargetDistanceScale;
		DespawnDist = Math::Max(DespawnDist, 2000.f); // Safety floor

		if (MinDistToPlayers > DespawnDist && TargetDistToPlayers > DespawnDist)
		{
			if (bDebug)
				VLogTxt(f"Recycle Party {Party.PartyId} due to distance ({MinDistToPlayers} > {DespawnDist})");
			Party.bTooFarAwayFromPlayer = true;
			return false;
		}

		// Logic B: Forward Progression
		if (DynamicTargetMode == ENeonPatrolDynamicTargetMode::ForwardProgression)
		{
			float DistSq = (ReferencePos - Party.TargetLocation).SizeSquared2D();
			if (DistSq < Math::Square(TargetReachedThreshold))
			{
				if (Party.bIsStuck)
					return false;

				FVector NewTarget;
				if (FindNextProgressionTarget(Party, NewTarget))
				{
					ANeonAIPoint_SpawnExclude HitExcludePoint;
					TArray<ANeonAIPoint_SpawnExclude> SpawnExcludePoints = NeonAIScriptCommon::CollectSpawnExcludePoints(this, ENeonAISpawnType::Patrol);
					if (NeonAIScriptCommon::IsLocationInSpawnExcludePoints(NewTarget, SpawnExcludePoints, HitExcludePoint))
					{
						// 巡逻找新的点处于剔除范围内
						if (bDebug)
						{
							VLogTxt(f"Party {Party.PartyId} InExcludePoint {NewTarget}");
						}
						return true;
					}

					if (bDebug)
						VLogTxt(f"Party {Party.PartyId} progressing to {NewTarget}");

					// History update
					if (!Party.HistoryLocations.Contains(NewTarget))
					{
						Party.HistoryLocations.Add(NewTarget);
						if (Party.HistoryLocations.Num() > 5)
							Party.HistoryLocations.RemoveAt(0);
					}

					UpdatePartyTarget(Party, NewTarget, Party.TargetLocation);
					Party.StuckTimer = 0.f;
					Party.bIsStuck = false;
					Party.bInSweepSearch = false;
					return true;
				}
				else
				{
					Party.StuckTimer += DeltaTime;
					if (Party.StuckTimer >= MaxProgressionRetryTime || !Party.bInSweepSearch)
					{
						Party.bIsStuck = true;

						// Recovery Logic
						if (bBackToHistoryPointOnStuck)
						{
							// Recover to history point
							// 最近的一个历史点就是当前接近的历史点，取再上一个点作为恢复点
							FVector Recovery = Party.HistoryLocations.Num() < 2 ? Party.SpawnLocation : Party.HistoryLocations[Party.HistoryLocations.Num() - 2];
							if (bDebug)
								VLogSeg(ReferencePos, Recovery, "Recovery Line", FLinearColor::Green);
							if (bDebug)
								VLogTxt(f"Party {Party.PartyId} STUCK ~ Recovering to History Point {Recovery}.");
							UpdatePartyTarget(Party, Recovery, Party.TargetLocation);

							// Reset Stuck State so they can move to the new target (and eventually try again)
							Party.StuckTimer = 0.f;
							Party.bIsStuck = false;
							Party.bInSweepSearch = false;
							return false;
						}
					}

					if (Party.bInSweepSearch)
					{
						// 正在扫描中，我们需要下一帧立即继续 Tick 以完成扫描
						return true;
					}

					// 扫描/尝试失败，进入长间隔等待。
					// 补偿等待时间到 StuckTimer，否则 StuckTimer 每次只加一帧的时间，导致即使卡住很久也无法触发超时。
					Party.StuckTimer += TargetCheckInterval;

					return false;
				}
			}
		}

		return false;
	}

	void UpdatePartyTarget(FPatrolPartyRuntime& Party, FVector NewTarget, FVector Origin)
	{
		Party.OriginLocation = Origin;
		Party.TargetLocation = NewTarget;
		// Apply to members
		for (AActor Member : Party.Members)
		{
			ApplyPatrolTargetToActor(Member, NewTarget);
		}
	}

	void ApplyPatrolTargetToActor(AActor Actor, FVector Target)
	{
		ANeonAICharacter AIChar = Cast<ANeonAICharacter>(Actor);
		if (IsValid(AIChar))
		{
			AAIController AIC = Cast<AAIController>(AIChar.GetController());
			if (IsValid(AIC) && IsValid(AIC.Blackboard))
			{
				AIC.Blackboard.SetValueAsVector(n"PatrolPartyLocation", Target);
			}
		}
	}

	bool FindNextProgressionTarget(FPatrolPartyRuntime& Party, FVector& OutTarget)
	{
		UNavigationSystemV1 NavSys = UNavigationSystemV1::GetNavigationSystem();
		FVector QueryExtent(50, 50, 2000.f); // Z轴使用较大避免起伏不定的地形
		AActor PathOwner = GetPathOwnerForParty(Party);
		// 1. 如果不在扫描中，先尝试正前方 (0°) 并初始化扫描状态
		if (!Party.bInSweepSearch)
		{
			FVector CurrentTarget = Party.TargetLocation;
			FVector Origin = Party.OriginLocation;
			FVector Dir = (CurrentTarget - Origin).GetSafeNormal2D();
			if (Dir.IsNearlyZero())
				Dir = FVector::ForwardVector;

			FVector Candidate = CurrentTarget + Dir * ForwardProgressionStep;
			if (bDebug)
			{
				VLogSeg(CurrentTarget, Candidate, "ProgressionTry", FLinearColor::Blue);
			}
			FPatrolReachabilityResult Reach = EvaluateReachability(CurrentTarget, Candidate, ProgressionReachabilityStrategy, QueryExtent, PathOwner);

			if (Reach.bReachable)
			{
				OutTarget = Reach.AdjustedGoal;
				if (bDebug)
				{
					VLogSeg(CurrentTarget, Candidate, "ProgressionPass", FLinearColor::Green);
					VLogTxt(f"Party {Party.PartyId} 0 deg PASS");
				}
				return true;
			}
			else
			{
				// 正向阻挡，锁定状态启动扫描
				Party.bInSweepSearch = true;
				// 增加一个随机抖动偏移量 (0 到步长之间)，确保多轮扫描之间的采样点不会完全重合
				Party.SweepJitter = Math::RandRange(0.f, ProgressionSearchStep);
				Party.CurrentSweepIndex = 0;
				Party.SearchOrigin = CurrentTarget; // 锁定扫描中心
				Party.SearchDir = Dir;				// 锁定扫描航向
				if (bDebug)
				{
					VLogSeg(CurrentTarget, Candidate, "ProgressionBlocked", FLinearColor::Red);
					VLogTxt(f"Party {Party.PartyId} 0 deg BLOCKED");
				}
			}
		}

		// 2. 增量扫描逻辑 (使用锁定的 Origin/Dir，确保角度跨帧推进)
		FVector ScanCenter = Party.SearchOrigin;
		FVector ScanDir = Party.SearchDir;

		for (int32 i = 0; i < MaxProgressionSearchPerUpdate; i++)
		{
			float BaseAngle = float(Math::IntegerDivisionTrunc(Party.CurrentSweepIndex, 2) + 1) * ProgressionSearchStep;
			float Sign = (Party.CurrentSweepIndex % 2 == 0) ? 1.f : -1.f;
			float Angle = (BaseAngle * Sign) + Party.SweepJitter;

			if (Math::Abs(Angle) > ProgressionSearchSpread)
			{
				// 扫了一圈（中心扩散到了最大阔度）都没找到
				Party.bInSweepSearch = false;
				return false;
			}

			Party.CurrentSweepIndex++;

			FVector TestDir = ScanDir.RotateAngleAxis(Angle, FVector::UpVector);
			FVector Candidate = ScanCenter + TestDir * ForwardProgressionStep;
			if (bDebug)
			{
				VLogSeg(ScanCenter, Candidate, "SweepTry", FLinearColor::Blue);
			}

			FPatrolReachabilityResult Reach = EvaluateReachability(ScanCenter, Candidate, ProgressionReachabilityStrategy, QueryExtent, PathOwner);

			if (Reach.bReachable)
			{
				OutTarget = Reach.AdjustedGoal;
				if (bDebug)
				{
					VLogSeg(ScanCenter, Reach.AdjustedGoal, "SweepHit", FLinearColor::Yellow);
					VLogTxt(f"Party {Party.PartyId} Sweep HIT {Angle} deg");
				}
				Party.bInSweepSearch = false; // 找到并重置
				return true;
			}
		}

		// 本轮尝试的点都失败了，等待下一次循环接着上一个角度扫
		return false;
	}

	float GetDistanceToNearestPlayer(FVector Loc, bool&out bHasValidPlayer)
	{
		float MinDistSq = MAX_flt;
		TArray<APlayerController> PCs;

		AGameStateBase GameState = Gameplay::GetGameState();
		for (auto& Ele : GameState.PlayerArray)
		{
			if (!IsValid(Ele.Get()))
			{
				continue;
			}

			APlayerController PlayerController = Ele.Get().GetPlayerController();
			if (!IsValid(PlayerController))
			{
				continue;
			}
			PCs.Add(PlayerController);
		}

		bHasValidPlayer = !PCs.IsEmpty();
		for (APlayerController PC : PCs)
		{
			FVector PlayerViewPointLoc;
			FRotator PlayerViewPointRot;
			PC.GetPlayerViewPoint(PlayerViewPointLoc, PlayerViewPointRot);
			float D = (PlayerViewPointLoc - Loc).SizeSquared2D();
			if (D < MinDistSq)
				MinDistSq = D;
		}
		return Math::Sqrt(MinDistSq);
	}

	AActor GetPathOwnerForParty(const FPatrolPartyRuntime& Party)
	{
		UNeonSquadManagerSubsystem SquadManager = UNeonSquadManagerSubsystem::Get();
		if (IsValid(SquadManager) && Party.SquadId != -1)
		{
			UNeonSquadController SquadController = SquadManager.GetSquadController(Party.SquadId);
			if (IsValid(SquadController))
			{
				AActor Leader = SquadController.GetLeader();
				if (IsValid(Leader))
				{
					return Leader;
				}
			}
		}

		for (AActor Member : Party.Members)
		{
			if (IsValid(Member))
			{
				return Member;
			}
		}

		return nullptr;
	}

	// ---- VLog ----
	void VLogTxt(FString Text)
	{
		// 同时写入 VisualLogger 与普通日志，便于包内排查
		VisualLogger::LogText(this, Text, n"LogNeonSquad");
		Log(f"[PatrolParty] {Text}");
	}

	void VLogSeg(FVector Start, FVector End, FString Text, FLinearColor Color, float Thickness = 1.f, float Lifetime = 1.f, AActor Owner = nullptr)
	{
		VisualLogger::LogSegment(this, Start, End, Text, Color, Thickness, n"LogNeonSquad");
	}

	void VLogLoc(FVector Loc, FString Text, FLinearColor Color, float Radius = 30.f, AActor Owner = nullptr)
	{
		VisualLogger::LogLocation(this, Loc, Text, Color, Radius, n"LogNeonSquad");
	}
}
