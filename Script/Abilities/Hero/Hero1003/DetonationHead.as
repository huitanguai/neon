class ADetonationHead : AActor
{
	access Internal = private;

	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent DefaultSceneRoot;

	UPROPERTY(DefaultComponent)
	UProjectileMovementComponent ProjectileMovement;

	/**
	 * 导爆头模型, 位置与ProjectileUpdateComponent一致
	 * 如果用该组件作为UpdatedComponent和CableComponent的AttachEndComponent
	 * 当玩家移动时模型角度不会旋转, 而如果设置它的旋转会导致CableComponent的角度也会旋转, 即导爆索会跟着旋转
	 * 于是将ProjectileUpdateComponent作为UpdatedComponent和CableComponent的AttachEndComponent, 该组件实时更新位置和旋转角度
	 */
	UPROPERTY(DefaultComponent, Attach = DefaultSceneRoot)
	USkeletalMeshComponent DetonationHeadMesh;

	UPROPERTY(DefaultComponent, Attach = DetonationHeadMesh)
	UNiagaraComponent LeftWakeFlameNiagara;

	UPROPERTY(DefaultComponent, Attach = DetonationHeadMesh)
	UNiagaraComponent RightWakeFlameNiagara;

	UPROPERTY(Replicated, BlueprintSetter = "SetFlyTime")
	float FlyTime = 0.2f;

	/** 导爆索飞出去的极限距离 */
	access:Internal
	UPROPERTY(Replicated)
	float LimitDistance = 0.f;

	FName CacheDetonationCordSocketName = n"DetonationCordSocket";
	FVector StartLocation;

	default ProjectileMovement.ProjectileGravityScale = 0.0f;
	default RightWakeFlameNiagara.RelativeRotation = FRotator(0.f, 230.f, 0.f);
	default LeftWakeFlameNiagara.RelativeRotation = FRotator(0.f, 130.f, 0.f);

	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		ProjectileMovement.SetUpdatedComponent(DefaultSceneRoot);
		StartLocation = GetActorLocation();
	}

	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaSeconds)
	{
		if (LimitDistance <= 0.f)
			return;

		// 保持导爆头和更新组件的位置一致
		DetonationHeadMesh.SetWorldLocation(GetActorLocation());
		float Distance = GetActorLocation().Distance(StartLocation);
		if (Distance > LimitDistance)
		{
			SetActorLocation(StartLocation + (GetActorLocation() - StartLocation).GetSafeNormal() * LimitDistance);
			DetonationHeadMesh.SetWorldLocation(StartLocation + (GetActorLocation() - StartLocation).GetSafeNormal() * LimitDistance);
			ProjectileMovement.StopMovementImmediately();

			// 飞到指定位置后发生爆炸, 造成伤害且销毁导爆索
			FNeonMessageWithBool ApplyDamageMessage;
			ApplyDamageMessage.Channel = GameplayTags::Event_Montage_ChargeAttack_ApplyDamage;
			ApplyDamageMessage.Instigator = GetOwner();
			UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::Event_Montage_ChargeAttack_ApplyDamage, ApplyDamageMessage);
		}

		if (Neon::IsClientOrStandalone(this))
		{
			USkeletalMeshComponent SkillDeviceComponent = GetOwner().FindComponentByTag(USkeletalMeshComponent, n"SkillDevice");
			if (SkillDeviceComponent.IsValid_())
			{
				FVector SkillDeviceLocation = SkillDeviceComponent.GetSocketLocation(CacheDetonationCordSocketName);
				FVector DetonationHeadLocation = DetonationHeadMesh.GetWorldLocation();
				FRotator LookAtRotation = Neon::FindLookAtRotation(SkillDeviceLocation, DetonationHeadLocation);
				LookAtRotation.Pitch += DeltaSeconds * 100000.f;
				SetActorRotation(LookAtRotation);
			}
		}
	}

	UFUNCTION()
	void SetLimitDistanceAndCalculateVelocity(float NewLimitDistance, FVector Direction)
	{
		LimitDistance = NewLimitDistance;
		float Speed = LimitDistance / FlyTime;
		ProjectileMovement.MaxSpeed = Speed;
		ProjectileMovement.InitialSpeed = Speed;
		ProjectileMovement.Velocity = Direction * Speed;
	}

	UFUNCTION()
	void SetFlyTime(float NewFlyTime)
	{
		FlyTime = NewFlyTime;
	}
}