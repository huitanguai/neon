class ADetonationCord : AActor
{
	access Internal = private;

	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent DefaultSceneRoot;

	UPROPERTY(DefaultComponent, Attach = DefaultSceneRoot)
	UCableComponent DetonationCordComponent;

	UPROPERTY(EditDefaultsOnly, Category = "DetonationCord")
	UShinAbilityConfig AbilityConfig;

	UPROPERTY(EditDefaultsOnly, Category = "DetonationCord")
	float WobbleFrequency = 30.0f;

	UPROPERTY(EditDefaultsOnly, Category = "DetonationCord")
	float WobbleAmplitude = 5000.0f;

	FName CacheDetonationCordSocketName = n"DetonationCordSocket";
	UMaterialInstanceDynamic DetonationCordMaterialInstance;
	float CurFlyTime = 0.f;

	default DetonationCordComponent.EndLocation = FVector(0.0f, 0.0f, 0.0f);
	default DetonationCordComponent.NumSegments = 20;
	default DetonationCordComponent.SolverIterations = 16;
	default DetonationCordComponent.CableGravityScale = 0.0f;
	default DetonationCordComponent.CableLength = 100.0f;
	default DetonationCordComponent.CableWidth = 1.0f;
	default DetonationCordComponent.SetCollisionEnabled(ECollisionEnabled::NoCollision);
	default DetonationCordComponent.bEnableStiffness = true;

	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		DefaultSceneRoot.SetAbsolute(false, true, true);
		DetonationCordMaterialInstance = DetonationCordComponent.CreateDynamicMaterialInstance(0, DetonationCordComponent.GetMaterial(0));
	}

	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaSeconds)
	{
		float SinValue = Math::Sin(WobbleFrequency * Gameplay::GetTimeSeconds());
		float CableForceZ = WobbleAmplitude * SinValue;
		FVector CableForce = FVector(CableForceZ, 0.f, 0.f);
		DetonationCordComponent.CableForce = CableForce;

		// 保持导爆索长度与导爆头距离一致
		if (DetonationCordComponent.GetAttachedActor().IsValid_())
		{
			FVector CurrLocation = GetActorLocation();
			FVector AttachedLocation = DetonationCordComponent.GetAttachedActor().GetActorLocation();
			float Distance = CurrLocation.Distance(AttachedLocation);
			DetonationCordComponent.CableLength = Distance;
		}

		// 更新材质进度
		if (DetonationCordMaterialInstance.IsValid_())
		{
			float TotalFlyTime = AbilityConfig.DetonationCordFlyTime;
			CurFlyTime = Math::Min(CurFlyTime + DeltaSeconds, TotalFlyTime);
			float CurPrograssValue = Math::Clamp(CurFlyTime / TotalFlyTime, 0.f, 1.f);
			DetonationCordMaterialInstance.SetScalarParameterValue(n"PrograssValue", 1 - CurPrograssValue);
		}
	}

	/**
	 * 初始化导爆索
	 * @param AttachParent 导爆索附着的父组件
	 * @param AttachEndComponent 导爆索附着的结束组件
	 * @param AttackParentSocketName 导爆索附着的父Actor的SocketName
	 * @param AttachEndSocketName 导爆索附着的结束组件的SocketName
	 */
	UFUNCTION(BlueprintCallable, NetMulticast)
	void MulticastAttachParentAndEndComponent(USceneComponent AttachParentComponent, USceneComponent AttachEndComponent, FName AttackParentSocketName = NAME_None, FName AttachEndSocketName = NAME_None)
	{
		AttachToComponent(AttachParentComponent, AttackParentSocketName, EAttachmentRule::KeepWorld);
		DetonationCordComponent.SetAttachEndToComponent(AttachEndComponent, AttachEndSocketName);
	}
}