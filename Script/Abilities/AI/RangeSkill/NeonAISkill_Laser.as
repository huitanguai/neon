// 激光方向变化方式
UENUM()
enum ELaserMoveStyle
{
	FollowParent UMETA(Displayname = "附加在骨骼上 随骨骼方向动态变化"),

	FixStartAndFixDirection UMETA(Displayname = "起点固定在骨骼上， 激光由固定起始方向转到固定终点方向"),

	FixStartAndFixFocus UMETA(Displayname = "起点固定在骨骼上， 激光终点由固定位置平移到另外一个固定位置"),
};

// 方向会变动的激光
UCLASS(meta = (DisplayName = "方向会变化的激光"))
class AScriptNeonAISkill_Laser_AS : AActor
{

	default bReplicates = true;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "激光运动方式")
	ELaserMoveStyle LaserMoveStyle;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "激光移动初始角速度", meta = (EditCondition = "LaserMoveStyle == ELaserMoveStyle::FixStartAndFixDirection", EditConditionHides))
	float OffsetSpeed = 30.0f;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "激光移动角加速度", meta = (EditCondition = "LaserMoveStyle == ELaserMoveStyle::FixStartAndFixDirection", EditConditionHides))
	float Acceleration = .0f;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "激光终点在地面2D的移动速度", meta = (EditCondition = "LaserMoveStyle == ELaserMoveStyle::FixStartAndFixFocus", EditConditionHides))
	float MoveSpeed = 1000.0f;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "横向激光检测地面 射线起点 偏离锁定位置Z轴上多少", meta = (EditCondition = "LaserMoveStyle == ELaserMoveStyle::FixStartAndFixFocus", EditConditionHides))
	float LineTraceUpDist = 500.0f;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "激光在目标Z轴 射线终点 偏离锁定位置Z轴下多少", meta = (EditCondition = "LaserMoveStyle == ELaserMoveStyle::FixStartAndFixFocus", EditConditionHides))
	float LineTraceDownDist = 500.0f;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "激光特效资源")
	TSoftObjectPtr<UNiagaraSystem> Laser;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "激光特效大小")
	FVector LaserScale = FVector::OneVector;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "激光生效距离")
	float LaserMaxLength = 100.0f;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "激光伤害横向半径")
	float DamageRadius = 100.0f;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "是否使用激光地面末端处造成范围伤害, 和激光直射共享伤害间隔")
	bool bUseRadiusDamageOnHitLocation = false;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "地面额外伤害范围", meta = (EditCondition = "bUseRadiusDamageOnHitLocation", EditConditionHides))
	float Radius = 100.0f;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "地面额外伤害中心点偏移 X表示前后,Y表示左右,Z表示上下", meta = (EditCondition = "bUseRadiusDamageOnHitLocation", EditConditionHides))
	FVector Offset;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config", DisplayName = "激光伤害配置")
	FNeonUnifiedDamageConfig LaserDamageConfig;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config", DisplayName = "激光伤害间隔时间")
	float DamageInterval = 0.3f;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "激光射线检查目标碰撞类型")
	ETraceTypeQuery TraceType;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "激光能够对哪些碰撞类型物体留下痕迹")
	TArray<EObjectTypeQuery> ObjectTypes;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "激光命中地面特效")
	TSoftObjectPtr<UNiagaraSystem> LaserHitGround;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "激光划过的痕迹资源")
	TSubclassOf<AScriptNeonAISkill_LaserTrace_AS> LaserTrace;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "激光拖尾时长")
	float TailTime = 2.0f;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "射线检测Debug类型")
	EDrawDebugTrace DebugTraceType = EDrawDebugTrace::None;

	// 激光特效
	UPROPERTY()
	UNiagaraComponent LaserComponent = nullptr;

	// 激光命中地面的特效
	UPROPERTY()
	UNiagaraComponent HitGroundComponent = nullptr;

	UPROPERTY()
	const AActor TargetActor = nullptr;

	UPROPERTY()
	AScriptNeonAISkill_LaserTrace_AS LaserTraceEntity = nullptr;

	bool bUseSecondExplode = false;

	bool StartTail = false;

	float LifeSpan = .0f;

	UPROPERTY(Replicated)
	FRotator StartRotation;

	UPROPERTY(Replicated)
	FRotator TargetRotation;

	FRotator CurRotation;

	UPROPERTY(Replicated)
	FVector StartFocusLocation;

	UPROPERTY(Replicated)
	FVector EndFocusLocation;

	FVector CurLocation;

	float CurTime = .0f;

	// 激光上次命中目标的时间
	UPROPERTY()
	TMap<AActor, float> LastDamageTime;

	AScriptNeonAISkill_Laser_AS()
	{
	}

	void InitData(AActor Owner, const AActor AimActor, FRotator Start = FRotator::ZeroRotator, FRotator Target = FRotator::ZeroRotator)
	{
		SetOwner(Owner);
		TargetActor = AimActor;

		StartRotation = Start;
		TargetRotation = Target;
		CurRotation = Start;
	}

	void InitData(AActor Owner, const AActor AimActor, FVector FocusStart, FVector FocusEnd)
	{
		SetOwner(Owner);
		TargetActor = AimActor;

		StartFocusLocation = FocusStart;
		EndFocusLocation = FocusEnd;
		CurLocation = FocusStart;
		CurTime = .0f;
	}

	void ClearData()
	{
		if (TailTime > 0)
		{
			SetLifeSpan(TailTime);
		}
		else
		{
			DestroyActor();
			return;
		}

		LaserDie();
	}

	UFUNCTION(NetMulticast)
	void LaserDie()
	{
		StartTail = true;
		LifeSpan = .0f;
		if (IsValid(HitGroundComponent))
		{
			HitGroundComponent.DestroyComponent();
		}

		if (IsValid(LaserTraceEntity))
		{
			LaserTraceEntity.LaserDie();
		}
	}

	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		if (Neon::IsClientOrStandalone(GetWorld()))
		{
			UNiagaraSystem Temp = Cast<UNiagaraSystem>(Laser.ToSoftObjectPath().TryLoad());
			if (IsValid(Temp))
			{
				LaserComponent = Niagara::SpawnSystemAttached(Temp, GetRootComponent(), FName("Root"), FVector(), FRotator(), EAttachLocation::KeepRelativeOffset, true);
				if (!IsValid(LaserComponent))
				{
					DestroyActor();
					return;
				}
				SetActorScale3D(LaserScale);
			}
			CurRotation = StartRotation;
			CurLocation = StartFocusLocation;
		}

		if (Neon::IsDedicatedServerOrStandalone(GetWorld()))
		{
			if (IsValid(LaserTrace.GetDefaultObject()))
			{
				bUseSecondExplode = LaserTrace.GetDefaultObject().bUseTraceExplode;
			}
		}
	}

	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaSeconds)
	{
		// 计算激光的EndPoint
		if (Neon::IsDedicatedServerOrStandalone(GetWorld()))
		{
			// 服务器上控制 筛选框范围目标 施加效果
			if (!IsValid(GetOwner()))
			{
				return;
			}

			UpdateServerTrace(DeltaSeconds);
		}

		if (Neon::IsClientOrStandalone(GetWorld()))
		{
			UpdateClientTrace(DeltaSeconds);
		}
	}

	void UpdateServerTrace(float DeltaSeconds)
	{
		if (StartTail)
		{
			return;
		}

		bool bHitGround = false;
		FHitResult HitGroundResult;

		TArray<AActor> IgnoreTargets;
		IgnoreTargets.Add(GetOwner());

		// 计算激光终点 EndPoint
		FVector EndPoint = GetActorLocation() + GetActorForwardVector() * LaserMaxLength;
		if (LaserMoveStyle == ELaserMoveStyle::FixStartAndFixDirection)
		{
			if (CurRotation.Equals(TargetRotation))
			{
				ClearData();
			}
			CurRotation = Math::RInterpConstantTo(CurRotation, TargetRotation, DeltaSeconds, OffsetSpeed);
			OffsetSpeed += DeltaSeconds * Acceleration;
			EndPoint = GetActorLocation() + CurRotation.Vector() * LaserMaxLength;
		}
		else if (LaserMoveStyle == ELaserMoveStyle::FixStartAndFixFocus)
		{
			bHitGround = System::LineTraceSingleForObjects(FVector(CurLocation.X, CurLocation.Y, CurLocation.Z + LineTraceUpDist), FVector(CurLocation.X, CurLocation.Y, CurLocation.Z - LineTraceDownDist), ObjectTypes, false, IgnoreTargets, DebugTraceType, HitGroundResult, true);
			if (bHitGround)
			{
				EndPoint = HitGroundResult.ImpactPoint;
			}
			else
			{
				EndPoint = CurLocation;
			}

			CurTime += DeltaSeconds;
			float DeltaDist = MoveSpeed * CurTime;
			FVector Dir = EndFocusLocation - StartFocusLocation;
			if (DeltaDist * DeltaDist > Dir.SizeSquared())
			{
				CurLocation = EndFocusLocation;
				ClearData();
			}
			else
			{
				CurLocation = StartFocusLocation + Dir.GetSafeNormal() * DeltaDist;
			}
		}

		//获取当前帧 激光从头到尾扫描到的目标
		TArray<FHitResult> DamageHitResults;
		System::SphereTraceMulti(GetActorLocation(), EndPoint, DamageRadius, TraceType, false, IgnoreTargets, DebugTraceType, DamageHitResults, true);

		if (!bHitGround)
		{
			//LaserMoveStyle == ELaserMoveStyle::FixStartAndFixFocus 可能已经查询了激光命中地面的位置
			if (bUseRadiusDamageOnHitLocation || bUseSecondExplode)
			{
				bHitGround = System::LineTraceSingleForObjects(GetActorLocation(), EndPoint,  ObjectTypes, false, IgnoreTargets, DebugTraceType, HitGroundResult, true);
			}
		}

		if (bHitGround)
		{
			if (bUseSecondExplode)
			{
				if (!IsValid(LaserTraceEntity))
				{
					LaserTraceEntity = SpawnActor(LaserTrace, HitGroundResult.ImpactPoint);
					LaserTraceEntity.InitData(GetOwner());
				}
				// 注入激光命中地面痕迹的爆炸点
				LaserTraceEntity.UpdateExplodeDirection(HitGroundResult.ImpactPoint);
			}

			if (bUseRadiusDamageOnHitLocation)
			{
				// 激光末端 额外做一次范围检测目标
				TArray<FHitResult> ExtraHitResults;
				
				FVector TargetDir = HitGroundResult.ImpactPoint - GetActorLocation();
				TargetDir.Z = .0f;

				//前后
				FVector Forward = TargetDir.GetSafeNormal();
				HitGroundResult.ImpactPoint = HitGroundResult.ImpactPoint + Forward * Offset.X;
				
				//左右
				FVector Right = FVector(Forward.X, -Forward.Y, .0f); 
				HitGroundResult.ImpactPoint = HitGroundResult.ImpactPoint + Right * Offset.Y;

				//上下
				HitGroundResult.ImpactPoint.Z += Offset.Z;

				System::SphereTraceMulti(HitGroundResult.ImpactPoint, HitGroundResult.ImpactPoint, Radius, TraceType, false, IgnoreTargets, DebugTraceType, ExtraHitResults, true);
				DamageHitResults.Append(ExtraHitResults);
			}
		}

		//应用目标伤害
		for (auto& Ele : DamageHitResults)
		{
			// 命中了玩家 附加伤害
			bool bTriggerDamage = false;
			float LastTime = .0f;
			if (LastDamageTime.Find(Ele.GetActor(), LastTime))
			{
				float Temp = GetWorld().GetTimeSeconds() - LastTime;
				if (Temp >= DamageInterval)
				{
					bTriggerDamage = true;
					LastDamageTime.Add(Ele.GetActor(), GetWorld().GetTimeSeconds());
				}
			}
			else
			{
				bTriggerDamage = true;
				LastDamageTime.Add(Ele.GetActor(), GetWorld().GetTimeSeconds());
			}
			if (bTriggerDamage)
			{
				FNeonDamageContext DamageContext;
				DamageContext.Damage = LaserDamageConfig.Damage;
				DamageContext.DamageTypeTag = LaserDamageConfig.DamageTypeTag;

				DamageContext.Instigator = GetOwner();
				DamageContext.DamageCauser = GetOwner();
				DamageContext.CommonDamageInfo = LaserDamageConfig.CommonDamageInfo;
				UNeonHitCommon::ApplyDamage(Ele.GetActor(), DamageContext);
			}
		}
	}

	void UpdateClientTrace(float DeltaSeconds)
	{
		// 更新客户端激光表现
		bool bHitGround = false;
		TArray<AActor> IgnoreTargets;
		FHitResult HitResult;
		IgnoreTargets.Add(GetOwner());

		FVector EndPoint = GetActorLocation() + GetActorForwardVector() * LaserMaxLength;
		if (LaserMoveStyle == ELaserMoveStyle::FixStartAndFixDirection)
		{
			if (!StartTail && CurRotation.Equals(TargetRotation))
			{
				StartTail = true;
			}
			CurRotation = Math::RInterpConstantTo(CurRotation, TargetRotation, DeltaSeconds, OffsetSpeed);
			OffsetSpeed += DeltaSeconds * Acceleration;
			EndPoint = GetActorLocation() + CurRotation.Vector() * LaserMaxLength;
		}
		else if (LaserMoveStyle == ELaserMoveStyle::FixStartAndFixFocus)
		{
			bHitGround = System::LineTraceSingleForObjects(FVector(CurLocation.X, CurLocation.Y, CurLocation.Z + LineTraceUpDist), FVector(CurLocation.X, CurLocation.Y, CurLocation.Z - LineTraceDownDist), ObjectTypes, false, IgnoreTargets, DebugTraceType, HitResult, true);
			if (bHitGround)
			{
				EndPoint = HitResult.ImpactPoint;
			}
			else
			{
				EndPoint = CurLocation;
			}

			if (!StartTail)
			{
				CurTime += DeltaSeconds;
				float DeltaDist = MoveSpeed * CurTime;
				FVector Dir = EndFocusLocation - StartFocusLocation;
				if (DeltaDist * DeltaDist > Dir.SizeSquared())
				{
					CurLocation = EndFocusLocation;
					StartTail = true;
				}
				else
				{
					CurLocation = StartFocusLocation + Dir.GetSafeNormal() * DeltaDist;
				}
			}
		}

		LaserComponent.SetVariableVec3(FName("LaserHitPosition"), EndPoint);

		if (StartTail)
		{
			// 客户端渐变消失
			LifeSpan += DeltaSeconds;
			LifeSpan = Math::Min(LifeSpan, TailTime);
			LaserComponent.SetVariableFloat(FName("Width"), 1.0f - LifeSpan / TailTime);
			return;
		}

		if (LaserMoveStyle != ELaserMoveStyle::FixStartAndFixFocus)
		{
			bHitGround = System::LineTraceSingleForObjects(GetActorLocation(), EndPoint, ObjectTypes, false, IgnoreTargets, DebugTraceType, HitResult, true);
		}

		if (bHitGround)
		{
			// 命中了地面
			if (!LaserHitGround.IsNull())
			{
				// 命中位置生成特效
				if (IsValid(HitGroundComponent))
				{
					HitGroundComponent.SetWorldLocation(HitResult.ImpactPoint);
					HitGroundComponent.SetHiddenInGame(false);
				}
				else
				{
					UNiagaraSystem Temp = Cast<UNiagaraSystem>(LaserHitGround.ToSoftObjectPath().TryLoad());
					if (IsValid(Temp))
					{
						HitGroundComponent = Niagara::SpawnSystemAtLocation(Temp, HitResult.ImpactPoint, FRotator(), FVector::OneVector, false);
					}
				}
			}

			if (LaserTrace.IsValid())
			{
				// 处理痕迹表现
				if (!IsValid(LaserTraceEntity))
				{
					LaserTraceEntity = SpawnActor(LaserTrace, HitResult.ImpactPoint);
				}
				LaserTraceEntity.UpdateExplodeDirection(HitResult.ImpactPoint);
			}
		}
		else
		{
			if (IsValid(HitGroundComponent))
			{
				HitGroundComponent.SetHiddenInGame(true);
			}
		}
	}

	UFUNCTION(BlueprintOverride)
	void EndPlay(EEndPlayReason EndPlayReason)
	{
		if (IsValid(LaserComponent))
		{
			LaserComponent.DestroyComponent();
		}

		if (IsValid(HitGroundComponent))
		{
			HitGroundComponent.DestroyComponent();
		}

		if (IsValid(LaserTraceEntity))
		{
			LaserTraceEntity.LaserDie();
		}
	}
};