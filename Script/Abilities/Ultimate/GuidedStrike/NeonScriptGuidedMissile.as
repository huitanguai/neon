// 飞行状态
UENUM()
enum EMissileFlightState
{
	Cruising,
	Tracking,
	Impacted
};

class ANeonScriptGuidedMissile : ANeonGuidedMissile
{
// #region REGION Properties
	access Internal = private;

	default bReplicates = true;
	default bAlwaysRelevant = true;
	// default bReplicateMovement = true; // 不同步移动, 同步移动会导致服务器一直拉扯客户端的位置

	UPROPERTY(DefaultComponent, RootComponent)
	UBoxComponent BoxComponent;

	UPROPERTY(DefaultComponent, Attach = BoxComponent)
	UStaticMeshComponent MissileMesh;

	default ProjectileMovement.bRotationFollowsVelocity = true;
	default ProjectileMovement.ProjectileGravityScale = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Config")
	TObjectPtr<UGuidedStrikeData> GuidedStrikeData;

	access:Internal
	EMissileFlightState CurrentFlightState;

	// 巡航目标点
	access:Internal
	FVector CruiseTargetPoint;

	// 追踪目标点
	UPROPERTY(Replicated)
	FVector TrackingTargetLocation;
	
	UPROPERTY(Replicated)
	bool CanUpdateTargetLocation = true;

	UPROPERTY()
	FVector TrackingTargetNormal;

	// 导弹飞行速度
	UPROPERTY()
	FVector Velocity;

	UPROPERTY()
	bool BlockByGround = false;

	UPROPERTY()
	bool IsExplode = false;

	bool IsOnTraceExplode = false;

	UPROPERTY()
	UNiagaraComponent SpawnTailComponent;

	UPROPERTY()
	UNiagaraComponent SpawnTailInComponent;

	FVector FinalTargetLocation;
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		if(GetLocalRole() == ENetRole::ROLE_SimulatedProxy)
		{
			Launch(Cast<ALyraCharacter>(GetOwner()));
		}

		ProjectileMovement.OnProjectileStop.AddUFunction(this,n"OnProjectileStop");
	}

	UFUNCTION(BlueprintOverride)
	void EndPlay(EEndPlayReason EndPlayReason)
	{
/* 		if(IsValid(SpawnTailComponent))
		{
			SpawnTailComponent.DetachFromParent();
			//SpawnTailComponent;
			SpawnTailComponent = nullptr;
		} */
	}

	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaSeconds)
	{
		switch (CurrentFlightState)
		{
			case EMissileFlightState::Cruising:
				Tick_Cruising(DeltaSeconds);
				break;
			case EMissileFlightState::Tracking:
				Tick_Tracking(DeltaSeconds);
				break;
			default:
				break;
		}
			
			
		if((GetActorLocation() - TrackingTargetLocation).Size() <= GuidedStrikeData.Get().ExplodeDistance && !IsOnTraceExplode)
		{
			IsOnTraceExplode = true;
			FinalTargetLocation = TrackingTargetLocation;

			BoxComponent.SetWorldScale3D(FVector(0.2));
			if(CanUpdateTargetLocation)
			{
				FVector TraceStart = GetActorLocation();
				FVector TraceDir = ProjectileMovement.Velocity.GetSafeNormal();
				float Distance = (GetActorLocation() - TrackingTargetLocation).Size();
				FHitResult HitData;
				System::LineTraceSingleByChannel(HitData,TraceStart,TraceStart + TraceDir * Distance,ECollisionChannel::Visibility);
				if(HitData.GetbBlockingHit())
				{
					FinalTargetLocation = HitData.Location;
				}
			}

			FRotator SpawnRotator = (FinalTargetLocation - GetActorLocation()).GetSafeNormal().Rotation();
			SetActorRotation(SpawnRotator);

			ProjectileMovement.Velocity = (FinalTargetLocation - GetActorLocation()).GetSafeNormal() * GuidedStrikeData.Get().ExplodeSpeed;
			TrackingTargetNormal = ProjectileMovement.Velocity.GetSafeNormal() * -1;
			if(!IsValid(SpawnTailComponent))
			{
				SpawnRotator = FRotator(SpawnRotator.Pitch + 90,SpawnRotator.Yaw,SpawnRotator.Roll);
				Niagara::SpawnSystemAtLocation(GuidedStrikeData.Get().AccelerateNiagara,GetActorLocation(),SpawnRotator);
				SpawnTailComponent = Niagara::SpawnSystemAttached(GuidedStrikeData.Get().TailNiagara,GetRootComponent(),NAME_None,GetActorLocation(),FRotator(0.f),EAttachLocation::KeepRelativeOffset,true);
				if(IsValid(SpawnTailComponent))
				{
					SpawnTailComponent.SetRelativeLocation(FVector(0.f));
				}
			}

			CanUpdateTargetLocation = false;
		}
		if(IsOnTraceExplode)
		{
			FVector Dir = (FinalTargetLocation - GetActorLocation()).GetSafeNormal();
			if(GetActorForwardVector().DotProduct(Dir) <=0)
			{  
				FHitResult HitResult;
				HitResult.ImpactNormal = Dir;
				DoExplodeEffect(HitResult,true);
			}
		}
	}

	UFUNCTION(BlueprintCallable)
	void UpdateTargetLocation(const FVector& NewLocation)
	{
		if(CanUpdateTargetLocation)
		{
			TrackingTargetLocation = NewLocation;
		}
	}

	UFUNCTION(BlueprintCallable)
	void Launch(ALyraCharacter FiringPlayer)
	{
		if (!FiringPlayer.IsValid_())
		{
			DestroyActor();
			return;
		}

		SetLifeSpan(20.f);

		// 计算巡航目标点：发射时玩家位置的头顶上方
		FVector PlayerLocationAtLaunch = FiringPlayer.GetActorLocation();
		// 计算导弹到玩家的方向向量
		FVector ToPlayerDiretion = GetActorLocation() - PlayerLocationAtLaunch;
		// 计算导弹到玩家的2D方向向量
		FVector2D ToPlayerDiretion2D = FVector2D(ToPlayerDiretion.X, ToPlayerDiretion.Y).GetSafeNormal();
		// 计算导弹到玩家的距离
		float Distance = PlayerLocationAtLaunch.Dist2D(GetActorLocation());
		// 巡航距离取导弹到玩家距离和配置距离的较小值
		float CruiseDistance = Math::Min(Distance, GuidedStrikeData.Get().CruiseDistance);

		// 巡航目标点 = 玩家位置 + 导弹到玩家的2D方向向量 * 巡航距离 + 巡航高度
		CruiseTargetPoint = PlayerLocationAtLaunch + FVector(ToPlayerDiretion2D.X * CruiseDistance, ToPlayerDiretion2D.Y * CruiseDistance, GuidedStrikeData.Get().CruiseAltitude);

		if (GuidedStrikeData.Get().bDrawDebug)
		{
			System::DrawDebugSphere(CruiseTargetPoint, 1000.f, 10, FLinearColor::Red, 1000, 10);
		}

		// 2. 设置初始状态和速度
		CurrentFlightState = EMissileFlightState::Cruising;
		ProjectileMovement.InitialSpeed  = GuidedStrikeData.Get().CruiseSpeed;
		ProjectileMovement.MaxSpeed = GuidedStrikeData.Get().CruiseSpeed;

		// 3. 让导弹朝向巡航目标点
		FVector Direction = (CruiseTargetPoint - GetActorLocation()).GetSafeNormal();
		Velocity = Direction * GuidedStrikeData.Get().CruiseSpeed;
		ProjectileMovement.Velocity = Velocity;
	}

	void Tick_Cruising(float DeltaSeconds)
	{
		// 检查是否到达巡航目标点
    	float DistanceToTarget = CruiseTargetPoint.Distance(GetActorLocation());
		// 使用一个阈值来判断是否到达巡航目标点
		if (DistanceToTarget < GuidedStrikeData.Get().CruiseEndDistanceThreshold)
		{
			// 切换到追踪状态
			CurrentFlightState = EMissileFlightState::Tracking;
			// 更新速度
			ProjectileMovement.MaxSpeed = GuidedStrikeData.Get().TrackingSpeed;
		}
		else
		{
			// 在巡航阶段也进行轻微的转向，以防目标点过于偏离初始方向
			FVector Direction = (CruiseTargetPoint - GetActorLocation()).GetSafeNormal();
			Velocity = Direction * GuidedStrikeData.Get().CruiseSpeed;
			ProjectileMovement.Velocity = Velocity;
		}
	}

	void Tick_Tracking(float DeltaSeconds)
	{
		// 1. 计算理想方向
		FVector TargetDirection = (TrackingTargetLocation - GetActorLocation()).GetSafeNormal();

		// 2. 获取当前速度方向
		FVector CurrentDirection = ProjectileMovement.Velocity.GetSafeNormal();

		// 3. 使用VInterpTo_Constant平滑地插值速度方向
		FVector NewDirection = Math::VInterpConstantTo(
			CurrentDirection,
			TargetDirection,
			DeltaSeconds,
			Math::DegreesToRadians(GuidedStrikeData.Get().MaxAngularSpeed) // 注意需要转为弧度
		);

		// 4. 只更新速度矢量！旋转交给组件自己处理。
		Velocity = NewDirection * GuidedStrikeData.Get().TrackingSpeed;
		ProjectileMovement.Velocity = Velocity;
	}

	UFUNCTION(BlueprintEvent)
	void OnProjectileStop(const FHitResult&in HitResult)
	{
		DoExplodeEffect(HitResult,false);
	}

	UFUNCTION()
	void DoExplodeEffect(const FHitResult&in HitResult,bool TraceExplode)
	{
		if(!IsExplode)
		{
			IsExplode = true;
			if(TraceExplode)
			{
				SpawnTailInComponent = Niagara::SpawnSystemAttached(GuidedStrikeData.Get().TailNiagara_In,GetRootComponent(),NAME_None,GetActorLocation(),GetActorRotation(),EAttachLocation::KeepRelativeOffset,true);
				if(IsValid(SpawnTailInComponent))
				{
					SpawnTailInComponent.SetRelativeLocation(FVector(0.f));
				}
				Niagara::SpawnSystemAtLocation(GuidedStrikeData.Get().ExplodeNiagara,FinalTargetLocation,FRotator(HitResult.ImpactNormal.Rotation().Pitch -90,HitResult.ImpactNormal.Rotation().Yaw,HitResult.ImpactNormal.Rotation().Roll));
			}
			else
			{
				FinalTargetLocation = HitResult.ImpactPoint;
				TrackingTargetNormal = HitResult.ImpactNormal;
				Niagara::SpawnSystemAtLocation(GuidedStrikeData.Get().ExplodeNiagara,FinalTargetLocation,FRotator(TrackingTargetNormal.Rotation().Pitch -90,TrackingTargetNormal.Rotation().Yaw,TrackingTargetNormal.Rotation().Roll));
				CanUpdateTargetLocation = false;
				BlockByGround = true;
			}
			if(IsValid(GuidedStrikeData.Get().ExplosionCameraShake))
			{
				APlayerController TargetPC = Neon::GetLocalPlayerController(this);
				if(IsValid(TargetPC) && Neon::GetPlayerIsStandaloneOrAutonomousProxy(TargetPC.GetControlledPawn()))
				{
					ANeonPlayerCameraManager PlayerManager = Neon::GetNeonPlayerCameraManager();
					if(IsValid(PlayerManager))
					{
						float Intensity = 1.f;
						if(IsValid(GuidedStrikeData.Get().IntensityCurve))
						{
							float Distance = GetActorLocation().Distance(TargetPC.GetControlledPawn().GetActorLocation());
							Intensity = Math::GetMappedRangeValueClamped(FVector2D(0,GuidedStrikeData.Get().ExplosionShakeRadius),FVector2D(1,0),Distance);
							Intensity = GuidedStrikeData.Get().IntensityCurve.GetFloatValue(Intensity);
						}
						PlayerManager.StartCameraShake(GuidedStrikeData.Get().ExplosionCameraShake,Intensity,ECameraShakePlaySpace::CameraLocal, FRotator::ZeroRotator);
					}
				}
			}
			MissileMesh.SetVisibility(false);
			SetActorTickEnabled(false);
			SetLifeSpan(5);
			LaunchComplete();
		}
	}
}