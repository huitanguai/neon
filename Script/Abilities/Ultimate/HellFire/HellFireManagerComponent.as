UFUNCTION(BlueprintCallable)
UScriptNeonHellFireManagerComponent FindScriptHellFireManagerComponent(AActor Actor)
{
	return IsValid(Actor) ? Actor.GetComponentByClass(UScriptNeonHellFireManagerComponent) : nullptr;
}

// 地狱火管理组件 挂载在BP_HellFireMgr上, 生命周期与BP_HellFireMgr一致
class UScriptNeonHellFireManagerComponent : UNeonHellFireManagerComponent
{
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config")
	UHellFireSkillConfig HellFireSkillConfig;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config")
	UNiagaraSystem HellFireMissileNiagaraEffect;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config")
	UNiagaraSystem FireNiagaraEffect;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config")
	float RotationYawOffset = 0.f;

	UPROPERTY(BlueprintReadOnly, NotVisible)
	TArray<UNiagaraComponent> HellFireMissileNiagaraComponents;

	UPROPERTY(BlueprintReadOnly, NotVisible)
	TArray<UNiagaraComponent> FireNiagaraComponents;

	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly)
	bool bIsLocallyControlled = false;

	// 组件所属玩家的PlayerController
	private ALyraPlayerController PlayerController;
	private APawn PlayerControlledPawn;
	private ALyraPlayerState PlayerState;
	UNeonScriptFlamezDecalControllerComponent FlamezDecalComponent;
	int TeamID;

	// 组件所属玩家的UID
	private int64 PlayerUID = -1;
	// 爆炸的位置数组
	TArray<FVector> ExplosionLocations;
	// 第一颗母弹的空爆点
	FVector FirstMissileExplosionLocation;

	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		if (ensure(HellFireSkillConfig != nullptr))
		{
			if (HellFireSkillConfig.DamageConfig.AttenuationCurve.IsPending())
			{
				HellFireSkillConfig.DamageConfig.AttenuationCurve.LoadAsync(FOnSoftObjectLoaded());
			}
		}

		// 缓存该组件所属玩家索引
		if (GetOwner().IsValid_() && GetOwner().GetOwner().IsValid_())
		{
			PlayerController = Cast<ALyraPlayerController>(GetOwner().GetOwner());
			PlayerState = PlayerController.GetLyraPlayerState();
			if (PlayerController.IsValid_() && PlayerState.IsValid_())
			{
				PlayerControlledPawn = PlayerController.GetControlledPawn();
				bIsLocallyControlled = PlayerController.IsLocalController();
				PlayerUID = PlayerState.GetPlayerUID();
				TeamID = Neon::GetTeamIDFromObject(PlayerControlledPawn);
			}
		}

		// 只在服务器生成该组件, 它会复制到客户端
		if (Neon::IsDedicatedServerOrStandalone(this))
		{
			FlamezDecalComponent = UNeonScriptFlamezDecalControllerComponent::Create(GetOwner());
		}
	}

	UFUNCTION(BlueprintOverride)
	void EndPlay(EEndPlayReason EndPlayReason)
	{
		if (HellFireMissileNiagaraComponents.IsEmpty() == false)
		{
			for (UNiagaraComponent NiagaraComp : HellFireMissileNiagaraComponents)
			{
				if (NiagaraComp.IsValid_())
				{
					NiagaraComp.DestroyComponent();
				}
			}
			HellFireMissileNiagaraComponents.Empty();
		}

		if (FireNiagaraComponents.IsEmpty() == false)
		{
			for (UNiagaraComponent NiagaraComp : FireNiagaraComponents)
			{
				if (NiagaraComp.IsValid_())
				{
					NiagaraComp.Deactivate();
				}
			}
			FireNiagaraComponents.Empty();
		}

		if (FlamezDecalComponent.IsValid_())
		{
			FlamezDecalComponent.DestroyComponent();
		}
	}

	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaSeconds)
	{
		if (Neon::IsClientOrStandalone(PlayerController) && PlayerController.IsValid_() && PlayerController.IsLocalController())
		{
		// #region REGION 设置粒子朝向
			for (UNiagaraComponent NiagaraComp : HellFireMissileNiagaraComponents)
			{
				if (NiagaraComp != nullptr)
				{
					FRotator LookAtRotation = GetLookAtRotation(NiagaraComp.GetWorldLocation());
					NiagaraComp.SetWorldRotation(LookAtRotation);
				}
			}
		// #endregion REGION 设置粒子朝向
		}
	}

	/**
	 *
	 * @param DamageRatio 伤害比例
	 */
	private void CalculateDamageRatio(const FHitResult& HitResult, float& DamageRatio)
	{
		float Distance = HitResult.Distance;
		DamageRatio = 1.0f;
		if (Distance > HellFireSkillConfig.DamageConfig.InnerRadius)
		{
			if (HellFireSkillConfig.DamageConfig.AttenuationCurve.IsValid())
			{
				const float RangePercent = GlobalFunctionLibrary::GetRangePct(HellFireSkillConfig.DamageConfig.InnerRadius, HellFireSkillConfig.DamageConfig.ExplosionRadius, Distance);
				DamageRatio = Math::Max(0.0f, HellFireSkillConfig.DamageConfig.AttenuationCurve.Get().GetFloatValue(RangePercent));
			}
			else
			{
				DamageRatio = GlobalFunctionLibrary::GetRangePct(HellFireSkillConfig.DamageConfig.InnerRadius, HellFireSkillConfig.DamageConfig.ExplosionRadius, Distance);
			}
		}
	}

	private void ApplyDamageToTarget(AActor Target, FHitResult HitResult)
	{
		// 爆炸内圈外圈距离衰减
		float DamageRatio = 1.0;
		CalculateDamageRatio(HitResult, DamageRatio);

		FNeonDamageContext DamageContext;
		// 这里用玩家作为伤害来源可能出现造成伤害时玩家以及死亡的情况, 先把PlayerController作为伤害来源
		DamageContext.Instigator = PlayerControlledPawn;
		DamageContext.DamageCauser = PlayerControlledPawn;
		DamageContext.DamageHitResult = HitResult;
		DamageContext.Damage = HellFireSkillConfig.DamageConfig.CommonDamageConfig.Damage * DamageRatio;
		DamageContext.CommonDamageInfo = HellFireSkillConfig.DamageConfig.CommonDamageConfig.CommonDamageInfo;
		DamageContext.TeamID = TeamID;

		float Distance = HitResult.Distance;

		if (HellFireSkillConfig.DamageConfig.CommonDamageConfig.bSeparateInnerOuterEffect)
		{
			if (Distance > HellFireSkillConfig.DamageConfig.InnerRadius)
			{ // 外圈伤害
				DamageContext.DamageTypeTag = HellFireSkillConfig.DamageConfig.CommonDamageConfig.OuterDamageTypeTag;
				DamageContext.DamageCauserExtendInfo.DamageRadius = HellFireSkillConfig.DamageConfig.ExplosionRadius;
			}
			else
			{ // 内圈伤害
				DamageContext.DamageTypeTag = HellFireSkillConfig.DamageConfig.CommonDamageConfig.InnerDamageTypeTag;
				DamageContext.DamageCauserExtendInfo.DamageRadius = HellFireSkillConfig.DamageConfig.InnerRadius;
			}
		}
		else
		{ // 不区分内外圈的话，一个Tag就够了
			DamageContext.DamageTypeTag = HellFireSkillConfig.DamageConfig.CommonDamageConfig.DamageTypeTag;
		}

		DamageContext.DamageCauserExtendInfo.CauserOrigin = HitResult.TraceStart;
		UNeonHitCommon::ApplyDamage(Target, DamageContext);
	}

	private void ApplyBurnBuff(AActor Target, FHitResult HitResult)
	{
		UNeonBuffManagerSubsystem BuffManager = UNeonBuffManagerSubsystem::Get();
		if (IsValid(BuffManager))
		{
			if (HellFireSkillConfig.DamageConfig.bIsApplyBurnBuff)
			{
				FBuffContext BuffContext;
				// 这里用玩家作为伤害来源可能出现造成伤害时玩家以及死亡的情况, 先把PlayerController作为伤害来源
				BuffManager.AddBuff(Target, HellFireSkillConfig.DamageConfig.BurnBuffConfig, BuffContext, PlayerControlledPawn, TeamID);
			}
		}
	}

	UFUNCTION(BlueprintAuthorityOnly)
	void ApplyExplodeDamageAndBuff(const FVector& ExplodeLocation)
	{
		// 获取爆炸范围内的所有Actor
		TArray<AActor> PotentialTargets = GlobalFunctionLibrary::GetActorsInSphere(ECollisionChannel::ECC_Pawn, ExplodeLocation, HellFireSkillConfig.DamageConfig.ExplosionRadius);
		if (PotentialTargets.Num() == 0)
			return;

		TArray<AActor> ActorsToIgnore = PotentialTargets;
		for (AActor Target : PotentialTargets)
		{
			if (!IsValid(Target))
				continue;

			FHitResult InitialHitResult;
			// 对爆炸范围内的Actor进行射线检测
			if (GlobalFunctionLibrary::CheckLineOfSight(Target, ExplodeLocation, Target.GetActorLocation(), ECollisionChannel::ECC_Visibility, EDrawDebugTrace::None, InitialHitResult, ActorsToIgnore, false))
			{
				// 施加伤害到Actor
				ApplyDamageToTarget(Target, InitialHitResult);
				ApplyBurnBuff(Target, InitialHitResult);
			}
		}
	}

	UFUNCTION(Server, BlueprintCallable, BlueprintAuthorityOnly)
	void ServerPassBackExplosionLocationToNiagaraSystem(const FVector& ExplodeLocation)
	{
		MulticastPassBackExplosionLocationToNiagaraSystem(ExplodeLocation);
	}

	UFUNCTION(NetMulticast)
	void MulticastPassBackExplosionLocationToNiagaraSystem(const FVector& ExplodeLocation)
	{
		ExplosionLocations.AddUnique(ExplodeLocation);
		for (UNiagaraComponent NiagaraComp : FireNiagaraComponents)
		{
			NiagaraDataInterfaceArray::SetNiagaraArrayPosition(NiagaraComp, n"BombLocation", ExplosionLocations);
		}
	}

	UFUNCTION(Server, BlueprintCallable, BlueprintAuthorityOnly)
	void ServerReportExplosion(const FVector& ExplodeLocation)
	{
		ApplyExplodeDamageAndBuff(ExplodeLocation);
	}

	/**
	 * @param `ExplodeLoc` - 母弹分裂爆炸的坐标
	 * @param `HomingLoc`	- 选中的导弹落点
	 *
	 * @returns 成功生成的落点数量
	 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly)
	int CalculateSubmissilePaths(const FVector& ExplosionLoc, const FVector& HomingLoc, TArray<FVector>&out OutLocPoints)
	{
		OutLocPoints.Empty();

		const float HalfAreaRange = HellFireSkillConfig.SpreadConfig.AreaRange / 2.0f;
		const int32 MaxRetriesPerPoint = HellFireSkillConfig.SpreadConfig.MaxRetriesPerPoint; // 为每个落点设置最大重试次数，防止无限循环
		const int32 NumOfSubmissiles = HellFireSkillConfig.SpreadConfig.NumOfSubmissiles;
		const float MaxTraceDistance = HellFireSkillConfig.SpreadConfig.MaxTraceDistance;
		bool bIsFixedNumOfSubmissilesPerPoint = HellFireSkillConfig.SpreadConfig.bFixedSubmissilesPerPoint;
		bool bIsRandomNumOfSubmissilesPerPoint = HellFireSkillConfig.SpreadConfig.bRandomNumOfSubmissilesPerPoint;

		if (HellFireSkillConfig.SpreadConfig.bDrawDebug)
		{
			System::DrawDebugBox(HomingLoc, FVector(HalfAreaRange, HalfAreaRange, 10000.0f), FLinearColor::Red, FRotator(), 10.f, 50.f);
		}

		for (int32 Index = 0; Index < NumOfSubmissiles; ++Index)
		{
			bool bFoundValidPoint = false;
			int32 RetryCount = 0;

			// 使用while循环来实现重试机制
			while (!bFoundValidPoint && RetryCount < MaxRetriesPerPoint)
			{
				// 在HomingLoc周围随机选择一个目标XY坐标
				const float RandomX = Math::RandRange(-HalfAreaRange, HalfAreaRange);
				const float RandomY = Math::RandRange(-HalfAreaRange, HalfAreaRange);

				// 使用HomingLoc.Z作为初始目标点的Z值，这只用于安全地计算方向
				const FVector PotentialTargetPoint(HomingLoc.X + RandomX, HomingLoc.Y + RandomY, HomingLoc.Z);
				// 计算母弹爆炸点到子弹目标落点的距离
				const float DistanceToPotentialTarget = ExplosionLoc.Distance(PotentialTargetPoint);

				// 计算从爆炸点到这个虚拟目标点的方向向量
				const FVector Direction = (PotentialTargetPoint - ExplosionLoc).GetSafeNormal();
				const FVector TraceStart = ExplosionLoc;
				// 射线的终点是沿着计算出的方向延伸足够远的距离
				const FVector TraceEnd = TraceStart + Direction * (MaxTraceDistance + DistanceToPotentialTarget);

				FHitResult HitResult;
				FCollisionQueryParams CollisionParams;

				// 用ECC_Camera是不希望射线打到Pawn身上
				if (System::LineTraceSingleByChannel(HitResult, TraceStart, TraceEnd, ECollisionChannel::ECC_Camera, CollisionParams))
				{
					bFoundValidPoint = true; // 标记已找到有效点，退出while循环
					FVector LocPoint;
					// HitResult.Location 选点坐标
					LocPoint.X = RandomX;
					LocPoint.Y = RandomY;
					LocPoint.Z = HitResult.Location.Z - ExplosionLoc.Z - 1000;

					// 随机每个点的子弹数量
					if (bIsRandomNumOfSubmissilesPerPoint)
					{
						// 每个点的子弹数量随机范围, 最小值
						int32 MinNumOfSubmissilesPerPoint = HellFireSkillConfig.SpreadConfig.MinNumOfSubmissilesPerPoint;
						// 每个点的子弹数量随机范围, 最大值
						int32 MaxNumOfSubmissilesPerPoint = HellFireSkillConfig.SpreadConfig.MaxNumOfSubmissilesPerPoint;
						// 每个点的子弹数量随机值
						int32 RandomNumOfSubmissilesPerPoint = Math::RandRange(MinNumOfSubmissilesPerPoint, MaxNumOfSubmissilesPerPoint);
						// 每个点的子弹数量随机值, 加入到数组中
						for (int32 j = 0; j < RandomNumOfSubmissilesPerPoint; ++j)
						{
							OutLocPoints.Add(LocPoint);
						}
					}
					else if (bIsFixedNumOfSubmissilesPerPoint)
					{
						// 从数组中获取每个点的子弹数量
						TArray<int32> FixedNumOfSubmissilesPerPointArray = HellFireSkillConfig.SpreadConfig.FixedNumOfSubmissilesPerPointArray;
						if (FixedNumOfSubmissilesPerPointArray.IsValidIndex(Index))
						{
							int32 NumOfSubmissilesPerPoint = FixedNumOfSubmissilesPerPointArray[Index];
							for (int32 j = 0; j < NumOfSubmissilesPerPoint; ++j)
							{
								OutLocPoints.Add(LocPoint);
							}
						}
					}
					else
					{
						TMap<int32, int32> FixedNumOfSubmissilesPerPointMap = HellFireSkillConfig.SpreadConfig.FixedNumOfSubmissilesPerPointMap;
						if (FixedNumOfSubmissilesPerPointMap.Contains(Index))
						{
							int32 NumOfSubmissilesPerPoint = FixedNumOfSubmissilesPerPointMap[Index];
							for (int32 j = 0; j < NumOfSubmissilesPerPoint; ++j)
							{
								OutLocPoints.Add(LocPoint);
							}
						}
						else
						{
							// 每个点的子弹数量随机范围, 最小值
							int32 MinNumOfSubmissilesPerPoint = HellFireSkillConfig.SpreadConfig.MinNumOfSubmissilesPerPoint;
							// 每个点的子弹数量随机范围, 最大值
							int32 MaxNumOfSubmissilesPerPoint = HellFireSkillConfig.SpreadConfig.MaxNumOfSubmissilesPerPoint;
							// 每个点的子弹数量随机值
							int32 RandomNumOfSubmissilesPerPoint = Math::RandRange(MinNumOfSubmissilesPerPoint, MaxNumOfSubmissilesPerPoint);
							// 每个点的子弹数量随机值, 加入到数组中
							for (int32 j = 0; j < RandomNumOfSubmissilesPerPoint; ++j)
							{
								OutLocPoints.Add(LocPoint);
							}
						}
					}

					if (HellFireSkillConfig.SpreadConfig.bDrawDebug)
					{
						System::DrawDebugLine(TraceStart, HitResult.Location, FLinearColor::Green, 5.f, 1.f);
						System::DrawDebugSphere(HitResult.Location, 30.f, 12, FLinearColor::Blue, 5.f, 1.f);
					}
				}
				else
				{
					// --- 未命中 ---
					// 增加重试计数器，循环将继续，尝试一个新的随机方向
					RetryCount++;

					if (HellFireSkillConfig.SpreadConfig.bDrawDebug)
					{
						System::DrawDebugLine(TraceStart, TraceEnd, FLinearColor::Red, 5.f, 1.f);
					}
				}
			}

			if (!bFoundValidPoint)
			{
				// 如果在达到最大重试次数后仍然没有找到有效点，记录一条警告
				// 这通常意味着散布区域内有大片“虚空”或地形碰撞设置问题
				Warning(n"LogHellFire", f"CalculateSubmissilePaths: Submissile {Index + 1} failed to find a landing point after {MaxRetriesPerPoint} retries.");
			}
		}

		Log(n"LogHellFire", f"Successfully calculated {OutLocPoints.Num()} landing points out of {HellFireSkillConfig.SpreadConfig.NumOfSubmissiles} requested.");

		// 返回最终成功生成的落点数量
		return OutLocPoints.Num();
	}

	void SpawnHellFireMissileNiagara(const FVector&in SpawnLocation, const FVector&in HomingLocation)
	{
		TArray<FVector> LocPoints;
		CalculateSubmissilePaths(SpawnLocation, HomingLocation, LocPoints);
		MulticastSpawnHellMissileNiagara(SpawnLocation, LocPoints);
	}

	UFUNCTION(BlueprintOverride)
	void OnSpawnHellFire(FGameplayTag Channel, const FMissileLaunchEvent& Payload)
	{
		if (Payload.MissileType == EEmitPayload::HellFire && Payload.MissilePtr.IsValid_() && Payload.PlayerUID == PlayerUID)
		{
			if (Payload.MissileStage == ENeonMissileStage::ToComplete)
			{
				AActor Owner = GetOwner();
				AActor MissileOwner = Payload.MissilePtr.GetOwner();
				// 确认该导弹是由该组件所属的管理器发射的
				if (Owner.IsValid_() && MissileOwner.IsValid_() && Owner == MissileOwner)
				{
					// 播放分裂音效
					MulticastPlayScatterAudioEvent(Payload.MissileIndex, Payload.SpawnLocation);
					SpawnHellFireMissileNiagara(Payload.SpawnLocation, Payload.HomingLocation);
					// 销毁地狱火导弹
					Payload.MissilePtr.DestroyActor();
					// 最后一枚导弹爆炸时, 延迟销毁BP_HellFireMgr
					if (Payload.bIsLastOne)
					{
						Owner.SetLifeSpan(HellFireSkillConfig.LifeSpan);
					}

					// 第一轮导弹提前打射线存储点用于生成贴花
					if (Payload.MissileIndex == 0)
					{
						// 生成火焰贴花区域
						SpawnFireDecalArea(Payload.SpawnLocation, Payload.HomingLocation);
						FirstMissileExplosionLocation = Payload.SpawnLocation;
					}
				}
			}
		}
	}

	UFUNCTION(NetMulticast)
	void MulticastPlayScatterAudioEvent(int32 MissileIndex, const FVector&in SpawnLocation)
	{
		// 每次分裂都需要播放分裂音效
		AkGameplay::PostEventAtLocation(HellFireSkillConfig.AudioEventConfig.ScatterAudioEvent, SpawnLocation, FRotator::ZeroRotator);
		// 播放第一次分裂的爆炸音效 se_cmnskl_hellfire_falling/se_cmnskl_hellfire_boom
		if (MissileIndex == 1)
		{
			AkGameplay::PostEventAtLocation(HellFireSkillConfig.AudioEventConfig.FallingAudioEvent, SpawnLocation, FRotator::ZeroRotator);
			AkGameplay::PostEventAtLocation(HellFireSkillConfig.AudioEventConfig.BoomAudioEvent, SpawnLocation, FRotator::ZeroRotator);
		}
	}

	UFUNCTION(NetMulticast)
	void MulticastSpawnHellMissileNiagara(const FVector&in SpawnLocation, TArray<FVector> InLocPoints)
	{
		// 服务器不生成特效
		if (Neon::IsClientOrStandalone(this))
		{
			SpawnHellFireMissileNiagaraImpl(SpawnLocation, InLocPoints);
		}
	}

	private void SpawnHellFireMissileNiagaraImpl(const FVector&in SpawnLocation, TArray<FVector> InLocPoints)
	{
		APlayerController LocalPlayerController = Gameplay::GetPlayerController(0);
		APawn LocalControlledPawn = LocalPlayerController.GetControlledPawn();
		if (!LocalControlledPawn.IsValid_())
			return;

		// 计算导弹爆炸时与主控客户端的朝向, 设置为粒子特效的朝向
		FRotator LookAtRotation = GetLookAtRotation(SpawnLocation);
		UNiagaraComponent NiagaraComp = Niagara::SpawnSystemAtLocation(HellFireMissileNiagaraEffect, SpawnLocation, LookAtRotation);
		NiagaraComp.SetTranslucencySortDistanceOffset(500.0f);//Force the flame to draw first
		NiagaraComp.SetVariableObject(n"User.Object_TD", this);
		NiagaraDataInterfaceArray::SetNiagaraArrayPosition(NiagaraComp, n"XYZ", InLocPoints);

		HellFireMissileNiagaraComponents.AddUnique(NiagaraComp);
	}

	private FRotator GetLookAtRotation(const FVector&in SpawnLocation)
	{
		APlayerController LocalPlayerController = Gameplay::GetPlayerController(0);
		APawn LocalControlledPawn = LocalPlayerController.GetControlledPawn();
		if (!LocalControlledPawn.IsValid_())
			return FRotator::ZeroRotator;

		FRotator LookAtRotation = Neon::FindLookAtRotation(SpawnLocation, LocalControlledPawn.GetActorLocation());
		LookAtRotation.Pitch = 0.f;
		LookAtRotation.Yaw += RotationYawOffset;
		return LookAtRotation;
	}

	UFUNCTION(Server, BlueprintCallable, BlueprintAuthorityOnly)
	void ServerReportSpawnFireNiagaraEffect()
	{
		MulticastSpawnFireNiagaraEffect(FirstMissileExplosionLocation);
	}

	UFUNCTION(NetMulticast)
	void MulticastSpawnFireNiagaraEffect(const FVector&in SpawnLocation)
	{
		if (Neon::IsClientOrStandalone(this))
		{
			SpawnFireNiagaraImpl(SpawnLocation);
		}
	}

	void SpawnFireNiagaraImpl(const FVector&in SpawnLocation)
	{
		UNiagaraComponent NiagaraComp = Niagara::SpawnSystemAtLocation(FireNiagaraEffect, SpawnLocation);
		NiagaraComp.SetVariableObject(n"User.Object_TD", this);
		NiagaraComp.SetVariablePosition(n"ExplosionLocation", SpawnLocation);
		FireNiagaraComponents.AddUnique(NiagaraComp);
	}

	/** 
	 * @brief 生成地狱火区域贴花
	 * @param ExplosionLocation 地狱火爆炸位置
	 */
	void SpawnFireDecalArea(const FVector&in ExplosionLocation, const FVector&in HomingLocation)
	{
		if (FlamezDecalComponent.IsValid_())
		{
			FlamezDecalComponent.MulticastSpawnFireDecalArea(ExplosionLocation, HomingLocation, TeamID, PlayerControlledPawn);
		}
	}
}