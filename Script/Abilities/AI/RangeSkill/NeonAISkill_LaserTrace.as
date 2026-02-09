
USTRUCT()
struct FDecalInfo
{
	UPROPERTY()
	UDecalComponent ExplodeComponent;

	float RemainTime;

	float DissolveTime = .0f;

	float OpacityTime = .0f;

}

// 激光命中地面的痕迹类
class AScriptNeonAISkill_LaserTrace_AS : AActor
{

	UPROPERTY()
	USplineComponent TraceSplineComponent;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "激光痕迹音效")
	UAkAudioEvent TraceSound = nullptr;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "激光痕迹Stop音效")
	UAkAudioEvent StopSound = nullptr;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "激光划过的痕迹贴花材质")
	UMaterialInterface LaserTrace;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "痕迹特效大小")
	FVector LaserTraceScale = FVector(128.0f, 256.0f, 256.0f);

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "痕迹贴花之间的间隔")
	float IntervalDistance = 80.0f;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "单个痕迹贴花生命周期")
	float LaserTraceLifeSpan = 3.0f;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "贴花消失控制曲线Dissolve")
	UCurveFloat DissolveCurve;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "贴花消失控制曲线Opacity")
	UCurveFloat OpacityCurve;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "单个痕迹随机最小值")
	float MinRandomScale = 0.85f;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "单个痕迹随机最大值")
	float MaxRandomScale = 1.15f;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "是否启用二次爆炸")
	bool bUseTraceExplode = true;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "激光轨迹二次爆炸的特效", meta = (EditCondition = "bUseTraceExplode", EditConditionHides = true))
	TSoftObjectPtr<UNiagaraSystem> LaserTraceExplode = nullptr;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "激光轨迹二次爆炸特效的大小", meta = (EditCondition = "bUseTraceExplode", EditConditionHides = true))
	FVector LaserTraceExplodeScale = FVector::OneVector;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config", DisplayName = "激光轨迹二次爆炸伤害配置", meta = (EditCondition = "bUseTraceExplode", EditConditionHides = true))
	FNeonUnifiedDamageConfig LaserTraceExplodeDamageConfig;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "爆炸点距离间隔", meta = (EditCondition = "bUseTraceExplode", EditConditionHides = true))
	float LaserExplodeInterval = 200.0f;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "爆炸时间间隔", meta = (EditCondition = "bUseTraceExplode", EditConditionHides = true))
	float IntervalTime = 0.1f;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "爆炸点范围半径", meta = (EditCondition = "bUseTraceExplode", EditConditionHides = true))
	float ExplodeDamageRadius = 50.0f;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "爆炸点碰撞检测类型", meta = (EditCondition = "bUseTraceExplode", EditConditionHides = true))
	ETraceTypeQuery TraceType;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "爆炸音效", meta = (EditCondition = "bUseTraceExplode", EditConditionHides = true))
	TSoftObjectPtr<UAkAudioEvent> ExplodeSound;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "爆炸点球形检测框类型", meta = (EditCondition = "bUseTraceExplode", EditConditionHides = true))
	EDrawDebugTrace DebugType;

	// 当前贴花生成距离
	float CurLaserTraceDist = .0f;

	// 当前爆炸生成的距离
	float CurExplodeDist = .0f;

	// 当前生成的贴花下标
	int32 CurIndex = 0;

	// 当前生成的爆炸下标
	int32 CurExplodeIndex = 0;

	// 记录爆炸点时间
	float CurExplodeTime = .0f;

	// 所有的贴花
	TArray<FVector> AllDecalPoints;

	// 所有的爆炸埋点
	TArray<FVector> ALLExplodePoints;

	FVector LastExplodeLocation;

	UPROPERTY()
	TArray<FDecalInfo> AllDecalComponent;

	UPROPERTY()
	AActor SourceActor = nullptr;

	UPROPERTY()
	AActor MoveSoundActor = nullptr;

	bool bStartExplode = false;

	// 服务器客户端公用类  非Replicated
	AScriptNeonAISkill_LaserTrace_AS()
	{
	}

	void InitData(AActor Owner)
	{
		SourceActor = Owner;
	}

	UFUNCTION()
	void UpdateExplodeDirection(FVector ExplodeLocation)
	{
		if (!IsValid(TraceSplineComponent))
		{
			TraceSplineComponent = CreateComponent(USplineComponent, FName("Root"));
		}

		if (LastExplodeLocation.DistSquared(ExplodeLocation) > 10)
		{
			LastExplodeLocation = ExplodeLocation;
			// 将激光射线 Hit地面的点加入到 SplineComponent上
			TraceSplineComponent.AddSplinePoint(ExplodeLocation, ESplineCoordinateSpace::World);
		}
		if (Neon::IsClientOrStandalone(GetWorld()))
		{
			// 处理音效
			if (IsValid(TraceSound))
			{
				if (!IsValid(MoveSoundActor))
				{
					MoveSoundActor = SpawnActor(AActor);
					USceneComponent SceneComponent = MoveSoundActor.CreateComponent(USceneComponent);
					MoveSoundActor.AttachRootComponentTo(SceneComponent, n"Root");
					AkGameplay::PostEvent(TraceSound, MoveSoundActor, 0);
				}
				if (IsValid(MoveSoundActor))
				{
					MoveSoundActor.SetActorLocation(ExplodeLocation);
				}
			}
		}
	}

	void StopMoveSound()
	{
		if (IsValid(MoveSoundActor))
		{
			if (IsValid(StopSound))
			{
				AkGameplay::PostEvent(StopSound, MoveSoundActor, 0);
			}
			MoveSoundActor.DestroyActor();
		}
	}

	void LaserDie()
	{
		StopMoveSound();

		if (bStartExplode)
		{
			return;
		}
		
		bStartExplode = true;
		SetLifeSpan(ALLExplodePoints.Num() * IntervalTime + 7.0f);
	}

	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
	}

	UFUNCTION(BlueprintOverride)
	void EndPlay(EEndPlayReason EndPlayReason)
	{
		StopMoveSound();
	}

	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaSeconds)
	{
		if (bUseTraceExplode)
		{
			UpdateExplodeTrace(DeltaSeconds);
		}

		if (Neon::IsClientOrStandalone(GetWorld()))
		{
			// 更新贴花轨迹
			UpdateDecalTrace(DeltaSeconds);
		}
	}

	void UpdateExplodeTrace(float DeltaSeconds)
	{
		// 整个Spline线上 从起点开始每间隔 LaserExplodeInterval 距离 生成一个爆炸埋点

		FVector NewLocation;
		if (CurExplodeDist == .0f)
		{
			CurExplodeDist = LaserExplodeInterval;
			NewLocation = TraceSplineComponent.GetLocationAtDistanceAlongSpline(0, ESplineCoordinateSpace::World);
			ALLExplodePoints.Add(NewLocation);
		}
		else
		{
			if (TraceSplineComponent.GetSplineLength() > CurExplodeDist)
			{
				float MoveDist = TraceSplineComponent.GetSplineLength() - CurExplodeDist;
				int32 LoopIndex = Math::FloorToInt(MoveDist / LaserExplodeInterval);
				for (int32 Index = 0; Index < LoopIndex; ++Index)
				{
					CurExplodeDist = CurExplodeDist + LaserExplodeInterval;
					NewLocation = TraceSplineComponent.GetLocationAtDistanceAlongSpline(CurExplodeDist, ESplineCoordinateSpace::World);

					FHitResult HitResult;
					FVector TraceStart = NewLocation + FVector(.0f, .0f, 100.0f);
					FVector TraceEnd = NewLocation + FVector(.0f, .0f, -100.0f);

					bool bIsHit = System::LineTraceSingleByChannel(HitResult, TraceStart, TraceEnd, ECollisionChannel::ECC_Visibility);
					if (bIsHit)
					{
						ALLExplodePoints.Add(NewLocation);
					}
				}
			}
		}

		// 激光发射结束后 从头开始按照 间隔时间 爆炸
		UpdateExplode(DeltaSeconds);
	}

	void UpdateDecalTrace(float DeltaSeconds)
	{
		// 整个Spline线上 从起点开始每间隔 IntervalDistance 距离 生成一个贴花组件
		FVector NewLocation;
		if (CurLaserTraceDist == .0f)
		{
			CurLaserTraceDist = IntervalDistance;
			NewLocation = TraceSplineComponent.GetLocationAtDistanceAlongSpline(0, ESplineCoordinateSpace::World);
			AllDecalPoints.Add(NewLocation);
		}
		else
		{
			if (TraceSplineComponent.GetSplineLength() > CurLaserTraceDist)
			{
				float MoveDist = TraceSplineComponent.GetSplineLength() - CurLaserTraceDist;
				int32 LoopIndex = Math::FloorToInt(MoveDist / IntervalDistance);
				for (int32 Index = 0; Index < LoopIndex; ++Index)
				{
					CurLaserTraceDist = CurLaserTraceDist + IntervalDistance;
					NewLocation = TraceSplineComponent.GetLocationAtDistanceAlongSpline(CurLaserTraceDist, ESplineCoordinateSpace::World);
					AllDecalPoints.Add(NewLocation);
				}
			}
		}

		UpdateDecal(DeltaSeconds);
		CreateDecal(DeltaSeconds);
	}

	// 更新激光命中地面贴花的渐出效果
	void UpdateDecal(float DeltaSeconds)
	{
		for (int32 Index = 0; Index < AllDecalComponent.Num(); ++Index)
		{
			float RemainTime = AllDecalComponent[Index].RemainTime - DeltaSeconds;
			if (RemainTime < .0f)
			{
				// 开始渐变
				if (IsValid(AllDecalComponent[Index].ExplodeComponent))
				{
					UMaterialInstanceDynamic DynamicMaterialInstance = Cast<UMaterialInstanceDynamic>(AllDecalComponent[Index].ExplodeComponent.DecalMaterial);
					if (!IsValid(DynamicMaterialInstance))
					{
						DynamicMaterialInstance = AllDecalComponent[Index].ExplodeComponent.CreateDynamicMaterialInstance();
					}

					if (IsValid(DynamicMaterialInstance))
					{
						float CurDissolveTime = AllDecalComponent[Index].DissolveTime + DeltaSeconds;
						if (IsValid(DissolveCurve))
						{
							float32 Min = 1.0f;
							float32 MaxValue = 1.0f;
							DissolveCurve.GetTimeRange(Min, MaxValue);
							if (CurDissolveTime > MaxValue)
							{
								CurDissolveTime = MaxValue;
							}
							DynamicMaterialInstance.SetScalarParameterValue(FName("dissolve"), DissolveCurve.GetFloatValue(CurDissolveTime));
						}
						AllDecalComponent[Index].DissolveTime = CurDissolveTime;

						float CurOpacityTime = AllDecalComponent[Index].OpacityTime + DeltaSeconds;
						if (IsValid(OpacityCurve))
						{
							float32 Min, Max = 1.0f;
							OpacityCurve.GetTimeRange(Min, Max);
							if (CurOpacityTime > Max)
							{
								CurOpacityTime = Max;
							}
							DynamicMaterialInstance.SetScalarParameterValue(FName("Opacity"), OpacityCurve.GetFloatValue(CurOpacityTime));
						}
						AllDecalComponent[Index].OpacityTime = CurOpacityTime;
					}
				}
			}
			else
			{
				AllDecalComponent[Index].RemainTime = RemainTime;
			}
		}
	}

	// 创建激光命中地面贴花痕迹
	void CreateDecal(float DeltaSeconds)
	{
		if (AllDecalPoints.IsValidIndex(CurIndex))
		{
			FVector NewLocation = AllDecalPoints[CurIndex];
			FHitResult HitResult;
			FVector TraceStart = NewLocation + FVector(.0f, .0f, 100.0f);
			FVector TraceEnd = NewLocation + FVector(.0f, .0f, -100.0f);

			FRotator DecalRotation = FRotator(-90.0f, .0f, .0f);
			bool bIsHit = System::LineTraceSingleByChannel(HitResult, TraceStart, TraceEnd, ECollisionChannel::ECC_Visibility);
			if (bIsHit)
			{
				DecalRotation = (-HitResult.ImpactNormal).Rotation();
				DecalRotation = DecalRotation + FRotator(.0f, Math::RandRange(.0f, 360.0f), .0f);
				float Rand = Math::RandRange(MinRandomScale, MaxRandomScale);
				FVector RangScale = LaserTraceScale * Rand;

				float32 Min, Max = 1.0f;
				if (IsValid(DissolveCurve))
				{
					DissolveCurve.GetTimeRange(Min, Max);
				}

				UDecalComponent NewDecalComponent = Gameplay::SpawnDecalAtLocation(LaserTrace, RangScale, NewLocation, DecalRotation, LaserTraceLifeSpan + Max + 1.0f);
				FDecalInfo DecalInfo;
				DecalInfo.ExplodeComponent = NewDecalComponent;
				DecalInfo.RemainTime = LaserTraceLifeSpan;
				AllDecalComponent.Add(DecalInfo);
			}
			CurIndex += 1;
		}
	}

	// 更新爆炸点
	void UpdateExplode(float DeltaSeconds)
	{
		if (!bStartExplode)
		{
			return;
		}

		CurExplodeTime += DeltaSeconds;
		if (CurExplodeTime < IntervalTime)
		{
			return;
		}

		CurExplodeTime = .0f;

		if (ALLExplodePoints.IsValidIndex(CurExplodeIndex))
		{
			FVector NewLocation = ALLExplodePoints[CurExplodeIndex];

			// 服务器爆炸伤害检测
			if (Neon::IsDedicatedServerOrStandalone(GetWorld()))
			{
				TArray<AActor> IgnoreTargets;
				IgnoreTargets.Add(SourceActor);
				TArray<FHitResult> HitResults;

				System::SphereTraceMulti(NewLocation, NewLocation, ExplodeDamageRadius, TraceType, false, IgnoreTargets, DebugType, HitResults, true);
				TSet<AActor> AllTargets;
				for (FHitResult Ele : HitResults)
				{
					AllTargets.Add(Ele.GetActor());
				}

				for (AActor Ele : AllTargets)
				{
					// 命中了玩家 附加伤害
					FNeonDamageContext DamageContext;
					DamageContext.Damage = LaserTraceExplodeDamageConfig.Damage;
					DamageContext.DamageTypeTag = LaserTraceExplodeDamageConfig.DamageTypeTag;
					DamageContext.Instigator = SourceActor;
					DamageContext.DamageCauser = SourceActor;
					DamageContext.CommonDamageInfo = LaserTraceExplodeDamageConfig.CommonDamageInfo;
					UNeonHitCommon::ApplyDamage(Ele, DamageContext);
				}
			}

			// 客户端爆炸效果表现
			if (Neon::IsClientOrStandalone(GetWorld()))
			{
				UNiagaraSystem Template = Cast<UNiagaraSystem>(LaserTraceExplode.ToSoftObjectPath().TryLoad());
				if (IsValid(Template))
				{
					Niagara::SpawnSystemAtLocation(Template, NewLocation, FRotator(), LaserTraceExplodeScale);
				}

				// 爆炸音效
				UAkAudioEvent Sound = Cast<UAkAudioEvent>(ExplodeSound.ToSoftObjectPath().TryLoad());
				if (IsValid(Sound))
				{
					AkGameplay::PostEventAtLocation(Sound, NewLocation, FRotator::ZeroRotator);
				}
			}

			CurExplodeIndex += 1;
		}
	}
};