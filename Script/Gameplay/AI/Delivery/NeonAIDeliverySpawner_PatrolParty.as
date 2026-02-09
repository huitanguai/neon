// Delivery-based patrol spawner. Reads existing patrol setting data and spawns patrol squads via DeliverySubsystem.

// 每帧最大生成AI数量（沿用 Delivery 常用的帧限）
const int32 CVarMaxSpawnAINumPerFrame = 5;
const int32 InvalidSquadID = -1;

// ENeonPatrolDynamicTargetMode moved to NeonAIPatrolPartySystem.as

USTRUCT()
struct FPatrolRuntimeData
{
	float Weight = 0.f;
	TArray<FPOIEntry> EntryList;
	int32 LevelOffset = 0;
};

USTRUCT()
struct FPatrolSpawnContext
{
	FVector TargetLocation;
	int32 PatrolDataIndex = -1;
	int32 PartyId = -1;
	int32 ExpectedCount = 0;
	FVector SpawnLocation;
	ENeonFormationType FormationType = ENeonFormationType::Wedge;
	float FormationSpacing = 50.f;
	float StaleCleanupTime = 20.f;
	FGameplayTag SquadTemplateTag;
};

// FPatrolPartyRuntime moved to NeonAIPatrolPartySystem.as

USTRUCT()
struct FPatrolPlayerGroup
{
	TArray<APawn> Players;
};

UCLASS(meta = (DisplayName = "Patrol Party Delivery Spawner"))
class UNeonAIDeliverySpawner_PatrolParty : UNeonAIDeliveryScriptSpawnerBase
{
	// 是否使用关卡的 SpawnPatrolSettingDatas 作为入口
	UPROPERTY(EditAnywhere, Category = "Config")
	bool bUseWorldSettings = true;

	// 可选覆盖配置（不填写则从 WorldSettings 读取）
	UPROPERTY(EditAnywhere, Category = "Config")
	TSoftObjectPtr<UScriptNeonAISpawnPatrolSettingData> OverrideSettingData;

	UPROPERTY(EditAnywhere, Category = "Config")
	bool bSpawnAsEntity = true;

	UPROPERTY(EditAnywhere, Category = "Config")
	ENeonFormationType PatrolFormation = ENeonFormationType::Wedge;

	UPROPERTY(EditAnywhere, Category = "Config")
	float PatrolFormationSpace = 50.f;

	UPROPERTY(EditAnywhere, Category = "Config", meta = (Categories = "AI.Squad"))
	FGameplayTag SquadTemplateTag;

	UPROPERTY(EditAnywhere, Category = "Config")
	bool bOverrideMonsterLevel = false;

	UPROPERTY(EditAnywhere, Category = "Config", Meta = (EditCondition = "bOverrideMonsterLevel", ClampMin = "1", UIMin = "1"))
	int32 OverrideMonsterLevel = 1;

	// Runtime properties moved to System, Config kept here for potential handshake or simple removal if unused by spawner logic directly except for passing to system (which we are not doing dynamically right now, assuming System Config)

	// 生成中心点的导航查询大小
	UPROPERTY(EditAnywhere, Category = "SpawnValidation")
	FVector NavQueryExtent = FVector(100.f, 100.f, 2000.f);

	// 生成位置重试次数
	UPROPERTY(EditAnywhere, Category = "SpawnValidation")
	int32 MaxSpawnRetryTimes = 5;

	// 是否启用调试日志/绘制
	UPROPERTY(EditAnywhere, Category = "Debug")
	bool bForceDebug = true;

	UPROPERTY(Transient, NotVisible)
	TObjectPtr<UScriptNeonAISpawnPatrolPartyData> PatrolDataAsset;

	// 运行时缓存的数据
	UPROPERTY(Transient, NotVisible)
	TArray<FPatrolRuntimeData> RuntimePatrolDatas;

	UPROPERTY(Transient, NotVisible)
	float TotalWeight = 0.f;

	// 生成巡逻队怪物信息
	UPROPERTY(Transient, NotVisible)
	TArray<FNeonAIDeliverySpawnParam> SpawnParams;

	//
	UPROPERTY(Transient, NotVisible)
	TArray<FPatrolSpawnContext> SpawnContexts;

	// 当前生成的巡逻队怪
	UPROPERTY(Transient, NotVisible)
	int32 SpawnParamCursor = 0;

	UPROPERTY(Transient, NotVisible)
	int32 NextPartyId = 1;

	// 是否启用巡逻队日志
	UPROPERTY(Transient, NotVisible)
	bool bDebug = false;

	// 巡逻队在无有效对象存在时的清理阈值（秒）
	UPROPERTY(EditAnywhere, Category = "Cleanup")
	float PartyStaleCleanupTime = 20.f;

	// 巡逻队默认BehaviorTag
	UPROPERTY(Transient, NotVisible)
	FGameplayTag PatrolBehaviorTag;

	// 巡逻队难度配置
	UPROPERTY(Transient, NotVisible)
	FNeonAIDifficultyConfig_Patrol PatrolDifficultyConfig;

	// 每个玩家的热力值
	UPROPERTY(Transient, NotVisible)
	TMap<APawn, float> PlayerHeatValue;

	UFUNCTION(BlueprintOverride)
	void Initialize(UNeonAISpawnerSubsystemBase DeliverySubsystem)
	{
		ResetInternal();
		LoadDifficultyConfig();
		LoadPatrolData();
	}

	UFUNCTION(BlueprintOverride)
	void Reset()
	{
		ResetInternal();
	}

	void ResetInternal()
	{
		SpawnParams.Reset();
		SpawnContexts.Reset();
		SpawnParamCursor = 0;

		PatrolDataAsset = nullptr;

		const UNeonAIBehaviorSettings BehaviorSettings = UNeonAIBehaviorSettings.GetDefaultObject();
		if (IsValid(BehaviorSettings))
		{
			PatrolBehaviorTag = BehaviorSettings.BehaviorPatrolPartyTag;
		}
	}

	UFUNCTION(BlueprintOverride)
	bool IsActive() const
	{
		return IsValid(PatrolDataAsset.Get()) && TransformGenerator != nullptr;
	}

	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaTime)
	{
		if (!IsValid(PatrolDataAsset.Get()) || TransformGenerator == nullptr)
		{
			return;
		}
	}

	UFUNCTION(BlueprintOverride)
	bool ShouldGenerateLocation() const
	{
		if (!IsValid(PatrolDataAsset.Get()) || TransformGenerator == nullptr)
		{
			return false;
		}

		return true;
	}

	UFUNCTION(BlueprintOverride)
	bool GenerateLocation_Sync(float DeltaTime)
	{
		if (!IsValid(CachedDeliverySubsystem))
		{
			return false;
		}

		auto _World = FAngelscriptGameThreadScopeWorldContext(CachedDeliverySubsystem.GetWorld());

		UNeonAISpawnSubsystem SpawnSubsystem = UNeonAISpawnSubsystem::Get();
		UNeonAIManager AIManager = UNeonAIManager::Get();
		UNeonAIPatrolPartySystem PatrolSystem = UNeonAIPatrolPartySystem::Get();

		if (!IsValid(SpawnSubsystem) || !IsValid(AIManager) || !IsValid(PatrolSystem))
		{
			return false;
		}

        //检测当前世界的玩家 清理旧Pawn
        CheckCurrentPlayer();
        if (PlayerHeatValue.Num() == 0)
        {
            //当前世界没有玩家
            return false;
        }

		// 计算每个玩家当前的热力值
		TArray<APawn> Candidates = CalculatePlayerHeatValue(DeltaTime);

		if (Candidates.Num() == 0)
		{
			// 所有的玩家都在剔除范围内
			// if (bDebug)
			// {
			// 	VLogTxt("巡逻队日志：所有玩家都在剔除范围内");
			// }
			return false;
		}

		// 距离较近的玩家视为一个组
		TArray<FPatrolPlayerGroup> PlayerGroups = GroupPlayersByDistance(Candidates, PatrolDataAsset.Get().PlayerDistanceInterval);

		// 判定当前玩家组的热力值是否达到阈值
		for (int32 GroupIdx = 0; GroupIdx < PlayerGroups.Num(); GroupIdx++)
		{
			TArray<APawn>& CurrentGroupPlayers = PlayerGroups[GroupIdx].Players;
			float Max = -1.0f;
			for (auto& Ele : CurrentGroupPlayers)
			{
				if (PlayerHeatValue[Ele] > Max)
				{
					Max = PlayerHeatValue[Ele];
				}
			}

			if (Max < PatrolDataAsset.Get().MaxHeatValue)
			{
				// 当前组内的玩家最大热力值未超过阈值 不触发刷怪
				continue;
			}

			// 获取当前组玩家们的中心位置
			FVector GroupCenter = GetGroupCenter(CurrentGroupPlayers);

			// 根据配置对中心点位置做偏移
			FVector TargetLocation = GetTargetLocation(GroupCenter);

			FVector ProjectedTarget;
			// 检测点  是否在导航内
			if (!UNavigationSystemV1::ProjectPointToNavigation(TargetLocation, ProjectedTarget, nullptr, nullptr, NavQueryExtent))
			{
				// TargetLocation未在导航内
				if (bDebug)
				{
					VLogTxt("巡逻队日志：巡逻队游荡到  当前组玩家的中心位置 未在导航网格内");
				}
				continue;
			}
			TargetLocation = ProjectedTarget;

			TArray<ANeonAIPoint_SpawnExclude> SpawnExcludePoints = NeonAIScriptCommon::CollectSpawnExcludePoints(CachedDeliverySubsystem, ENeonAISpawnType::Patrol);
			ANeonAIPoint_SpawnExclude HitExcludePoint;
			if (NeonAIScriptCommon::IsLocationInSpawnExcludePoints(TargetLocation, SpawnExcludePoints, HitExcludePoint))
			{
				// TargetLocation处在剔除范围内  TargetLocation为 怪物生成后  第一次游荡到玩家的位置
				if (bDebug)
				{
					VLogTxt(f"巡逻队日志：巡逻队游荡到  当前组玩家的中心位置 处于剔除范围内, 剔除点的Actor为 {HitExcludePoint.GetName()} 位置为 {HitExcludePoint.GetActorLocation().ToString()}");
				}
				continue;
			}

			FPatrolRuntimeData RuntimeData;
			int32 PatrolDataIndex = 0;
			if (!SelectPatrolData(RuntimeData, PatrolDataIndex))
			{
				continue;
			}

			FVector ValidNavSpawnPos = FVector::ZeroVector;
            TArray<APawn> AllPlayer;
            PlayerHeatValue.GetKeys(AllPlayer);
			if (!GetSpawnLocation(TargetLocation, AllPlayer, ValidNavSpawnPos))
			{
				// 找生成中心点失败
				if (bDebug)
				{
					VLogTxt(f"巡逻队日志：巡逻队寻找出生点失败");
				}
				continue;
			}

			FNeonAITransformGeneratorParam TransformParam = GetSpawnInfo(ValidNavSpawnPos, RuntimeData);
			if (TransformParam.AgentParams.IsEmpty())
			{
				// 无有效 agent 则跳过
				if (bDebug)
				{
					VLogTxt(f"巡逻队日志：巡逻队生成信息获取无效");
				}
				continue;
			}

			// 清空一下生成器之前的残余信息
			TransformGenerator.Reset();
			TArray<FNeonAIDeliverySpawnParam> GeneratedParams;
			TransformGenerator.GenerateTransforms(CachedDeliverySubsystem.GetWorld(), TransformParam, GeneratedParams);
			if (GeneratedParams.IsEmpty())
			{
				if (bDebug)
				{
					VLogTxt(f"巡逻队日志：巡逻队生成器对生成位置做调整后为空");
				}
				continue;
			}

			// 生成点过滤：落在剔除范围内则尝试使用回退点，回退点无效则整组失败
			bool bRejectedByExclude = false;
			if (!SpawnExcludePoints.IsEmpty())
			{
				// 如果生成点在剔除范围内做个标记
				bool bFallbackInExclude = NeonAIScriptCommon::IsLocationInSpawnExcludePoints(ValidNavSpawnPos, SpawnExcludePoints, HitExcludePoint);

				for (int32 ParamIdx = 0; ParamIdx < GeneratedParams.Num(); ParamIdx++)
				{
					FNeonAIDeliverySpawnParam& GeneratedParam = GeneratedParams[ParamIdx];
					FVector SpawnLoc = GeneratedParam.Transform.GetLocation();
					if (NeonAIScriptCommon::IsLocationInSpawnExcludePoints(SpawnLoc, SpawnExcludePoints, HitExcludePoint))
					{
						// 通过生成器找出来的点也在剔除范围内
						if (bFallbackInExclude)
						{
							if (bDebug)
							{
								VLogTxt(f"巡逻队日志：巡逻队生成器对生成位置做调整后的位置 处在剔除范围内 {HitExcludePoint.GetName()} 位置为 {HitExcludePoint.GetActorLocation().ToString()}");
							}
							bRejectedByExclude = true;
							break;
						}
						GeneratedParam.Transform.SetLocation(ValidNavSpawnPos);
					}
				}
			}

			if (bRejectedByExclude)
			{
				// 生成中心点和生成器找出来的点都在剔除点范围
				continue;
			}

			TMap<FGameplayTag, int32> TypeGeneratedCount;
			for (const FNeonAIDeliverySpawnParam& Param : GeneratedParams)
			{
				if (TypeGeneratedCount.Contains(Param.Type))
				{
					TypeGeneratedCount[Param.Type]++;
				}
				else
				{
					TypeGeneratedCount.Add(Param.Type, 1);
				}
			}

			// Check against requests and fill holes
			for (const auto& AgentParam : TransformParam.AgentParams)
			{
				int32 ActualCount = 0;
				if (TypeGeneratedCount.Contains(AgentParam.Type))
				{
					ActualCount = TypeGeneratedCount[AgentParam.Type];
				}

				int32 WantedCount = AgentParam.RequestNum;
				if (ActualCount < WantedCount)
				{
					int32 NumToFill = WantedCount - ActualCount;
					if (NumToFill > 0)
					{
						Warning(f"[PatrolDeliverySpawner] Group Generation Partial Failure. Type:{AgentParam.Type} Wanted:{WantedCount} Got:{ActualCount}. Filling {NumToFill} with Anchor Pos.");

						FVector DirToTarget = TargetLocation - ValidNavSpawnPos;
						DirToTarget.Z = 0.f;
						FRotator FallbackRot = DirToTarget.Rotation();

						for (int32 i = 0; i < NumToFill; ++i)
						{
							FNeonAIDeliverySpawnParam FallbackParam;
							FallbackParam.Type = AgentParam.Type;
							FallbackParam.Transform.SetLocation(ValidNavSpawnPos);
							FallbackParam.Transform.SetRotation(FallbackRot.Quaternion());
							GeneratedParams.Add(FallbackParam);
						}
					}
				}
			}

			const int32 PartyId = NextPartyId;
			NextPartyId++;
			const int32 PartyContextStart = SpawnParams.Num();

			// 3. Accept all generated transforms (Group Cohesion)
			for (int32 NewIdx = 0; NewIdx < GeneratedParams.Num(); NewIdx++)
			{
				FNeonAIDeliverySpawnParam Param = GeneratedParams[NewIdx];
				FPatrolSpawnContext Context;
				Context.TargetLocation = TargetLocation;
				Context.PatrolDataIndex = PatrolDataIndex;
				Context.PartyId = PartyId;
				Context.SpawnLocation = ValidNavSpawnPos;
				Context.FormationType = PatrolFormation;
				Context.FormationSpacing = PatrolFormationSpace;
				Context.StaleCleanupTime = PartyStaleCleanupTime;
				Context.SquadTemplateTag = SquadTemplateTag;

				// 生成朝向：面向巡逻目标
				FVector SpawnLoc = Param.Transform.GetLocation();
				FVector DirToTarget = TargetLocation - SpawnLoc;
				DirToTarget.Z = 0.f;
				if (!DirToTarget.IsNearlyZero())
				{
					FRotator LookAtRot = DirToTarget.Rotation();
					Param.Transform.SetRotation(LookAtRot.Quaternion());
				}

				SpawnParams.Add(Param);
				SpawnContexts.Add(Context);

				if (bDebug)
				{
					VLogSeg(Param.Transform.GetLocation(), TargetLocation, "ToTarget", FLinearColor::Blue);
				}
			}

			const int32 PartyParamCount = SpawnParams.Num() - PartyContextStart;
			if (PartyParamCount > 0)
			{
				for (int32 CtxIdx = PartyContextStart; CtxIdx < SpawnContexts.Num(); CtxIdx++)
				{
					SpawnContexts[CtxIdx].ExpectedCount = PartyParamCount;
				}

				PatrolSystem.RegisterParty(PartyId, TargetLocation, ValidNavSpawnPos, ValidNavSpawnPos, InvalidSquadID, PatrolDataAsset.Get().DistanceFromPlayersMax, PatrolFormation, PatrolFormationSpace, PartyStaleCleanupTime, SquadTemplateTag);
			}

			// 扣除当前组的所有热力值
			for (auto& Ele : CurrentGroupPlayers)
			{
				PlayerHeatValue.Add(Ele, 0);
			}

            if (bDebug)
			{
				VLogTxt(f"巡逻队日志：巡逻队生成成功，生成的怪物数量为{GeneratedParams.Num()}");
			}
		}

		return true;
	}

	UFUNCTION(BlueprintOverride)
	bool ShouldProcessSpawning() const
	{
		return SpawnParamCursor < SpawnParams.Num();
	}

	UFUNCTION(BlueprintOverride)
	void ProcessSpawning(float DeltaTime)
	{
		auto _World = FAngelscriptGameThreadScopeWorldContext(CachedDeliverySubsystem.GetWorld());

		int32 TrySpawnTimes = 0;
		while (SpawnParamCursor < SpawnParams.Num() && TrySpawnTimes < CVarMaxSpawnAINumPerFrame)
		{
			TrySpawnTimes++;
			const int32 PendingIdx = SpawnParamCursor;
			FNeonAIDeliverySpawnParam SpawnParam = SpawnParams[PendingIdx];
			FPatrolSpawnContext Context = SpawnContexts.IsValidIndex(PendingIdx) ? SpawnContexts[PendingIdx] : FPatrolSpawnContext();

			FNeonAIDeliverySpawnAdditionalParams AdditionalParams;
			AdditionalParams.BehaviorState = PatrolBehaviorTag;
			AdditionalParams.SpawnType = ENeonAISpawnType::Patrol;
			AdditionalParams.bSpawnAsEntity = bSpawnAsEntity;
			int32 DefaultLevel = 1;
			if (IsValid(CachedDeliverySubsystem))
			{
				UNeonAIManager AIManager = UNeonAIManager::Get();
				if (IsValid(AIManager))
				{
					DefaultLevel = AIManager.GetDifficultConfigDefaultMonsterLevel();
				}
			}

			int32 FinalLevel = bOverrideMonsterLevel ? CachedDeliverySubsystem.ResolveMonsterLevel(bOverrideMonsterLevel, OverrideMonsterLevel, DefaultLevel) : DefaultLevel;
			if (RuntimePatrolDatas.IsValidIndex(Context.PatrolDataIndex))
			{
				FinalLevel += RuntimePatrolDatas[Context.PatrolDataIndex].LevelOffset;
			}
			AdditionalParams.Level = FinalLevel;

			FNeonAIDeliverySpawnResult SpawnResult = CachedDeliverySubsystem.SpawnAI(SpawnParam, AdditionalParams);

			HandlePostSpawn(SpawnResult, Context);

			if (bDebug)
			{
				FVector SpawnLoc = SpawnParam.Transform.GetLocation();
				VLogLoc(SpawnLoc, "Patrol Party SpawnAI", FLinearColor::Blue);
			}

			SpawnParamCursor++;
		}

		// 队列处理完后清空
		if (SpawnParamCursor >= SpawnParams.Num())
		{
			SpawnParams.Reset();
			SpawnContexts.Reset();
			SpawnParamCursor = 0;
		}
	}

	// ---- Helpers ----
	void LoadDifficultyConfig()
	{
		UNeonAISpawnSubsystem SpawnSubsystem = UNeonAISpawnSubsystem::Get();
		if (IsValid(SpawnSubsystem))
		{
			PatrolDifficultyConfig = SpawnSubsystem.GetPatrolSpawnConfig();
		}
	}

	void LoadPatrolData()
	{
		UWorld World = CachedDeliverySubsystem.GetWorld();
		auto _World = FAngelscriptGameThreadScopeWorldContext(World);

		PatrolDataAsset = nullptr;
		if (!bUseWorldSettings && OverrideSettingData.IsNull())
		{
			return;
		}

		UScriptNeonAISpawnPatrolSettingData SettingData = nullptr;
		if (OverrideSettingData.IsValid())
		{
			SettingData = Cast<UScriptNeonAISpawnPatrolSettingData>(OverrideSettingData.Get());
		}

		if (!IsValid(SettingData))
		{
			ALyraWorldSettings WorldSettings = Cast<ALyraWorldSettings>(World.GetWorldSettings());
			if (IsValid(WorldSettings) && !WorldSettings.SpawnPatrolSettingDatas.IsEmpty())
			{
				// 选择第一个含有效难度项的配置
				for (int32 Index = 0; Index < WorldSettings.SpawnPatrolSettingDatas.Num(); Index++)
				{
					UScriptNeonAISpawnPatrolSettingData Candidate = Cast<UScriptNeonAISpawnPatrolSettingData>(WorldSettings.SpawnPatrolSettingDatas[Index].Get());
					if (IsValid(Candidate))
					{
						SettingData = Candidate;
						break;
					}
				}
			}
		}

		if (!IsValid(SettingData))
		{
			Warning("[PatrolDeliverySpawner] 未找到有效的巡逻配置 SettingData");
			return;
		}

		const EGameDifficultyLevel Difficulty = Neon::GetGameDifficultyLevel();
		UScriptNeonAISpawnPatrolPartyData PatrolData;
		if (!SettingData.SpawnPatrolDatas.Find(Difficulty, PatrolData))
		{
			for (auto It : SettingData.SpawnPatrolDatas)
			{
				PatrolData = It.GetValue();
				break;
			}
		}

		if (!IsValid(PatrolData))
		{
			Warning("[PatrolDeliverySpawner] 难度未匹配到巡逻数据，也未找到备选配置");
			return;
		}

		PatrolDataAsset = PatrolData;
		BuildRuntimeDataFromAsset(PatrolDataAsset);
	}

	void BuildRuntimeDataFromAsset(UScriptNeonAISpawnPatrolPartyData PatrolData)
	{
		RuntimePatrolDatas.Reset();
		TotalWeight = 0.f;

		// RetargetDistanceScale = 1.0f; // Default value should match UPROPERTY?
		// Logic: Keep existing property value or load from config if data asset had it (it doesn't).

		bDebug = PatrolData.bIsDebug || bForceDebug;

		for (int32 Index = 0; Index < PatrolData.PatrolDatas.Num(); Index++)
		{
			const FPatrolPartyData& PatrolEntry = PatrolData.PatrolDatas[Index];
			FPOIGeneralTableRow TemplateRow;
			if (!PatrolEntry.Template.GetRow(TemplateRow))
			{
				Warning(f"[PatrolDeliverySpawner] 未能从模板加载巡逻 EntryList Index={Index}");
				continue;
			}

			float Weight = PatrolEntry.PatrolSelectgWeight;
			if (Weight <= 0.f)
			{
				Warning(f"[PatrolDeliverySpawner] 巡逻配置权重无效 Index={Index}");
				continue;
			}

			FPatrolRuntimeData RuntimeData;
			RuntimeData.Weight = Weight;
			RuntimeData.LevelOffset = PatrolEntry.LevelOffset;

			for (int32 EntryIdx = 0; EntryIdx < TemplateRow.EntryList.Num(); EntryIdx++)
			{
				TemplateRow.EntryList[EntryIdx].NumRange.EnsureValid();
				TemplateRow.EntryList[EntryIdx].SpawnKeepTime.EnsureValid();
				RuntimeData.EntryList.Add(TemplateRow.EntryList[EntryIdx]);
			}

			if (RuntimeData.EntryList.IsEmpty())
			{
				continue;
			}

			TotalWeight += RuntimeData.Weight;
			RuntimePatrolDatas.Add(RuntimeData);
		}

		if (RuntimePatrolDatas.IsEmpty())
		{
			Warning("[PatrolDeliverySpawner] 未构建到有效的巡逻模板数据");
		}
	}

	// 计算单个玩家的热力值,包含影响热力值计算的区域,并且返回有效玩家
	TArray<APawn> CalculatePlayerHeatValue(float DeltaTime)
	{
		TArray<ANeonAIPoint_SpawnExclude> SpawnExcludePoints = NeonAIScriptCommon::CollectSpawnExcludePoints(CachedDeliverySubsystem, ENeonAISpawnType::Patrol);
		TArray<ANeonAIPoint_HeatArea> HeatAreaPoints = NeonAIScriptCommon::CollectHeatAreaPoints(CachedDeliverySubsystem);

		TArray<APawn> Candidates;
		for (auto& Ele : PlayerHeatValue)
		{
			// 如果玩家处在剔除体积范围内 则过滤掉玩家
			ANeonAIPoint_SpawnExclude HitExcludePoint;
			if (!NeonAIScriptCommon::IsLocationInSpawnExcludePoints(Ele.GetKey().GetActorLocation(), SpawnExcludePoints, HitExcludePoint))
			{
				ANeonAIPoint_HeatArea HitHeatAreaPoint;
				float HeatMultiplier = 1.0f;
				if (NeonAIScriptCommon::IsLocationInHeatAreaPoints(Ele.GetKey().GetActorLocation(), HeatAreaPoints, HitHeatAreaPoint))
				{
					HeatMultiplier = HitHeatAreaPoint.HeatMultiplier;
				}

				float NewHeatValue = Ele.GetValue() + DeltaTime * PatrolDataAsset.Get().HeatValueIncreaseSpeed * HeatMultiplier;
				Ele.SetValue(NewHeatValue);

				Candidates.Add(Ele.GetKey());
			}
		}
		return Candidates;
	}

	// 获取怪物生成中心点
	bool GetSpawnLocation(FVector TargetLocation, const TArray<APawn>& Candidates, FVector& ValidNavSpawnPos)
	{
		bool bFoundValidAnchor = false;

		for (int32 Attempt = 0; Attempt < MaxSpawnRetryTimes; Attempt++)
		{

			FVector RandomDir = Math::VRand();
			RandomDir.Z = 0.f;
			RandomDir.Normalize();
			const float Dist = Math::RandRange(PatrolDataAsset.Get().DistanceFromPlayersMin, PatrolDataAsset.Get().DistanceFromPlayersMax);
			FVector CandidatePos = TargetLocation + RandomDir * Dist;

			// 以TargetLocation为起点  向随机方向  DistanceFromPlayersMin和DistanceFromPlayersMax内 取一个随机点
			FPatrolReachabilityResult Reachability = UNeonAIPatrolPartySystem::Get().EvaluateReachability(TargetLocation, CandidatePos, ENeonPatrolReachabilityStrategy::PathfindDefaultNav, NavQueryExtent);

			if (!Reachability.bReachable)
			{
				// 两个导航区域未联通  或者Cost太大
                if (bDebug)
				{
					VLogTxt(f"巡逻队日志：寻找有效生成点失败, 当前的DistMin为{PatrolDataAsset.Get().DistanceFromPlayersMin}  DistMax为{PatrolDataAsset.Get().DistanceFromPlayersMax}, 当前尝试次数为{Attempt}");
				}
				continue;
			}

			FVector NavSpawnPos = Reachability.AdjustedGoal;

			if (IsTooCloseToPlayers(NavSpawnPos, Candidates, PatrolDataAsset.Get().IgnoreAnyPlayerDistance))
			{
				// 生成点离玩家太近
                if (bDebug)
				{
					VLogTxt(f"巡逻队日志：寻找有效生成点失败, 生成点离玩家太近, 检测距离为{PatrolDataAsset.Get().IgnoreAnyPlayerDistance}, 当前尝试次数为{Attempt}");
				}
				continue;
			}

			ValidNavSpawnPos = NavSpawnPos;
			bFoundValidAnchor = true;
			break;
		}

		if (!bFoundValidAnchor)
		{
			// MaxSpawnRetryTimes次查询内  查找的生成点都失效
			return false;
		}
		return true;
	}

	// 获取怪物生成信息
	FNeonAITransformGeneratorParam GetSpawnInfo(FVector SpawnPos, const FPatrolRuntimeData& RuntimeData)
	{
		FNeonAITransformGeneratorParam TransformParam;
		TransformParam.Center = SpawnPos;
		TransformParam.MinRadius = 0;
		TransformParam.MaxRadius = 0;
		TransformParam.AgentParams.Reserve(RuntimeData.EntryList.Num());

		for (int32 EntryIdx = 0; EntryIdx < RuntimeData.EntryList.Num(); EntryIdx++)
		{
			FPOIEntry Entry = RuntimeData.EntryList[EntryIdx];
			if (!Entry.MonsterType.IsValid())
			{
				continue;
			}

			ENeonMonsterSizeType MonsterSizeType = UNeonAIManager::Get().GetMonsterSizeByTag(Entry.MonsterType);
			const FNeonAIDifficultyConfig_GeneralSpawn& GeneralConfig = UNeonAISpawnSubsystem::Get().GetGeneralSpawnConfig(MonsterSizeType);

			// 过滤掉禁用生成的怪
			if (!GeneralConfig.SpawnLimitInfo.bEnableSpawn)
			{
				continue;
			}

			const int32 SpawnCount = Math::RoundToInt(Entry.NumRange.GetRandomIntValue() * GeneralConfig.SpawnNumModifyInfo.NumScale);

			if (SpawnCount <= 0)
			{
				continue;
			}

			FNeonAITransformGeneratorParam_AgentParam AgentParam;
			AgentParam.Type = Entry.MonsterType;
			AgentParam.RequestNum = SpawnCount;
			AgentParam.AgentProperties = UNeonAISpawnSubsystem::Get().GetNavAgentPropertiesRefBySpawnTag(AgentParam.Type);

			TransformParam.AgentParams.Add(AgentParam);
		}
		return TransformParam;
	}

	bool SelectPatrolData(FPatrolRuntimeData& OutData, int32& OutIndex) const
	{
		if (RuntimePatrolDatas.IsEmpty() || TotalWeight <= 0.f)
		{
			return false;
		}
		float RandomValue = Math::RandRange(0.f, TotalWeight);
		float AccWeight = 0.f;
		for (int32 Index = 0; Index < RuntimePatrolDatas.Num(); Index++)
		{
			AccWeight += RuntimePatrolDatas[Index].Weight;
			if (RandomValue <= AccWeight)
			{
				OutData = RuntimePatrolDatas[Index];
				OutIndex = Index;
				return true;
			}
		}
		// fallback
		OutData = RuntimePatrolDatas.Last();
		OutIndex = RuntimePatrolDatas.Num() - 1;
		return true;
	}

	FVector GetGroupCenter(const TArray<APawn>& Group) const
	{
		FVector Center = FVector::ZeroVector;
		if (Group.IsEmpty())
		{
			return Center;
		}
		for (APawn Pawn : Group)
		{
			if (IsValid(Pawn))
			{
				Center += Pawn.GetActorLocation();
			}
		}
		Center /= Group.Num();
		return Center;
	}

	FVector GetTargetLocation(const FVector& GroupCenter) const
	{
		FVector Offset = Math::VRand();
		Offset.Z = 0.f;
		Offset = Offset.GetSafeNormal();
		Offset *= PatrolDataAsset.Get().PatrolPositionOffset;
		return GroupCenter + Offset;
	}

	bool IsTooCloseToPlayers(const FVector& Location, const TArray<APawn>& Players, float MinDistance) const
	{
		if (MinDistance <= 0.f)
		{
			return false;
		}
		const float MinDistanceSq = MinDistance * MinDistance;
		for (APawn Pawn : Players)
		{
			if (!IsValid(Pawn))
			{
				continue;
			}
			const float DistSq = (Pawn.GetActorLocation() - Location).SizeSquared2D();
			if (DistSq < MinDistanceSq)
			{
				return true;
			}
		}
		return false;
	}

	float GetMinDistanceToPlayers(const FVector& Location, const TArray<APawn>& Players) const
	{
		float MinDistSq = MAX_flt;
		for (APawn Pawn : Players)
		{
			if (!IsValid(Pawn))
			{
				continue;
			}
			const float DistSq = (Pawn.GetActorLocation() - Location).SizeSquared2D();
			if (DistSq < MinDistSq)
			{
				MinDistSq = DistSq;
			}
		}
		return Math::Sqrt(MinDistSq);
	}

	// 设置当前世界的玩家
	bool CheckCurrentPlayer()
	{
		TSet<APawn> CurrentPlayers;
		UWorld World = CachedDeliverySubsystem.GetWorld();
		if (!IsValid(World))
		{
			PlayerHeatValue.Reset();
			return false;
		}
		auto _World = FAngelscriptGameThreadScopeWorldContext(World);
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

			APawn Player = PlayerController.GetControlledPawn();
			if (!IsValid(Player))
			{
				continue;
			}
			CurrentPlayers.Add(Player);
		}

		if (CurrentPlayers.Num() == 0)
		{
			PlayerHeatValue.Reset();
			return false;
		}
        TMap<APawn, float> Temp = PlayerHeatValue;
		for (auto Ele : Temp)
		{
			if (!CurrentPlayers.Contains(Ele.GetKey()))
			{
				// 旧Player可能无了或者 Conotroller未Possess到这个Pawn身上
				PlayerHeatValue.Remove(Ele.GetKey());
			}
		}

		for (auto Ele : CurrentPlayers)
		{
			if (!PlayerHeatValue.Contains(Ele))
			{
				// 新添加的玩家 设置初始热力值
				PlayerHeatValue.Add(Ele, PatrolDataAsset.Get().BaseHeatValue);
			}
		}

		return true;
	}

	TArray<FPatrolPlayerGroup> GroupPlayersByDistance(const TArray<APawn>& Players, float MaxDistance) const
	{
		TArray<FPatrolPlayerGroup> Groups;
		int32 Count = Players.Num();
		if (Count <= 0)
		{
			return Groups;
		}

		TArray<bool> Visited;
		Visited.SetNum(Count);
		for (int32 i = 0; i < Count; i++)
		{
			Visited[i] = false;
		}

		const float MaxDistanceSq = MaxDistance * MaxDistance;

		for (int32 i = 0; i < Count; i++)
		{
			if (Visited[i])
				continue;

			// New Group
			FPatrolPlayerGroup CurrentGroup;
			TArray<int32> Queue;

			Queue.Add(i);
			Visited[i] = true;
			CurrentGroup.Players.Add(Players[i]);

			int32 QueueIndex = 0;
			while (QueueIndex < Queue.Num())
			{
				int32 CurrIdx = Queue[QueueIndex];
				QueueIndex++;
				APawn CurrPawn = Players[CurrIdx];

				if (!IsValid(CurrPawn))
					continue;

				for (int32 j = 0; j < Count; j++)
				{
					if (Visited[j])
						continue;

					APawn OtherPawn = Players[j];
					if (!IsValid(OtherPawn))
						continue;

					if ((CurrPawn.GetActorLocation() - OtherPawn.GetActorLocation()).SizeSquared2D() <= MaxDistanceSq)
					{
						Visited[j] = true;
						Queue.Add(j);
						CurrentGroup.Players.Add(OtherPawn);
					}
				}
			}
			Groups.Add(CurrentGroup);
		}

		return Groups;
	}

	bool IsAuthorityWorld() const
	{
		if (!IsValid(CachedDeliverySubsystem))
		{
			return false;
		}
		UWorld World = CachedDeliverySubsystem.GetWorld();
		return IsValid(World) && World.GetNetMode() != ENetMode::NM_Client;
	}

	UNeonSquadManagerSubsystem GetSquadManager() const
	{
		if (!IsValid(CachedDeliverySubsystem))
		{
			return nullptr;
		}
		UWorld World = CachedDeliverySubsystem.GetWorld();
		if (!IsValid(World))
		{
			return nullptr;
		}
		auto _World = FAngelscriptGameThreadScopeWorldContext(CachedDeliverySubsystem.GetWorld());
		return UNeonSquadManagerSubsystem::Get();
	}

	void HandlePostSpawn(const FNeonAIDeliverySpawnResult& SpawnResult, const FPatrolSpawnContext& Context)
	{
		auto _World = FAngelscriptGameThreadScopeWorldContext(CachedDeliverySubsystem.GetWorld());
		if (IsValid(SpawnResult.SpawnedObject.Get()))
		{
			AActor SpawnedActor = Cast<AActor>(SpawnResult.SpawnedObject.Get());
			if (IsValid(SpawnedActor))
			{
				UNeonAIPatrolPartySystem PatrolSystem = UNeonAIPatrolPartySystem::Get();
				if (IsValid(PatrolSystem))
				{
					// Actor 直接生成时由系统注册并下发初始目标
					PatrolSystem.RegisterMember(Context.PartyId, SpawnedActor);
				}
			}
		}
		else if (NeonMassAI::IsValidEntityHandle(SpawnResult.EntityHandle))
		{
			// 把实体句柄注册到巡逻系统，便于延迟生成的 Actor 由系统统一绑定
			UNeonAIPatrolPartySystem PatrolSystem = UNeonAIPatrolPartySystem::Get();
			if (IsValid(PatrolSystem))
			{
				PatrolSystem.RegisterEntityHandle(Context.PartyId, SpawnResult.EntityHandle);
			}

			if (bDebug)
			{
				VLogTxt(f"Pending Mass Context Added for Entity Party {Context.PartyId}");
			}
		}
	}

	// ---- VLog Helpers ----
	// Note: Commented out due to signature mismatch in blind environment.
	// User please verify signature in VisualLoggerKismetLibrary.h and uncomment.
	void VLogLoc(FVector Loc, FString Text, FLinearColor Color, AActor Owner = nullptr)
	{
		VisualLogger::LogLocation(CachedDeliverySubsystem, Loc, Text, Color, 30.f, n"LogNeonAI");
	}

	void VLogSeg(FVector Start, FVector End, FString Text, FLinearColor Color, AActor Owner = nullptr)
	{
		VisualLogger::LogSegment(CachedDeliverySubsystem, Start, End, Text, Color, 1.f, n"LogNeonAI");
	}

	void VLogTxt(FString Text)
	{
		VisualLogger::LogText(CachedDeliverySubsystem, Text, n"LogNeonAI");
		Log(f"[PatrolParty] {Text}");
	}
}
