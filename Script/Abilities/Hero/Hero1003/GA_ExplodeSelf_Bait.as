class UScriptNeonGameplayAbility_Bait_ExplodeSelf : UNeonGameplayAbility_Bait_ExplodeSelf
{
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Config|AbilityConfig")
	UShinAbilityConfig AbilityConfig;

	UPROPERTY(BlueprintReadOnly, VisibleAnywhere, Category = "Config|Explosion")
	FBaitExplosionData ExplosionData;

	default InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	default NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;
	default ActivationPolicy = ELyraAbilityActivationPolicy::OnInputTriggered;
	default CooldownPolicy = EAbilityCooldownPolicy::NoCooldown;

	UFUNCTION(BlueprintOverride)
	void InitAbilityConfig()
	{
		if (ensure(AbilityConfig != nullptr))
		{
			ExplosionData = AbilityConfig.BaitExplosionData;
		}
	}

	UFUNCTION(BlueprintOverride)
	void ActivateAbility()
	{
		// 对周围一片区域产生类似手雷爆炸的伤害和摧毁效果（可摧毁虫巢）
		ApplyExplosionDamage();
	}

	/** 造成爆炸伤害 */
	void ApplyExplosionDamage()
	{
		if (!HasAuthority())
			return;

		// 获取爆炸范围内的所有Actor
		TArray<AActor> PotentialTargets = GlobalFunctionLibrary::GetActorsInSphere(ECollisionChannel::ECC_Pawn, GetAvatarActorFromActorInfo().GetActorLocation(), ExplosionData.ExplosionRadius);
		if (PotentialTargets.Num() == 0)
			return;

		TArray<AActor> ActorsToIgnore = PotentialTargets;
		for (AActor Target : PotentialTargets)
		{
			if (!IsValid(Target))
				continue;

			FHitResult InitialHitResult;
			const auto DebugType = IsDebugTrace() ? EDrawDebugTrace::ForDuration : EDrawDebugTrace::None;
			// 对爆炸范围内的Actor进行射线检测
			if (GlobalFunctionLibrary::CheckLineOfSight(Target, GetLyraCharacterFromActorInfo().GetActorLocation(), Target.GetActorLocation(), ECollisionChannel::ECC_Visibility, DebugType, InitialHitResult, ActorsToIgnore) || ExplosionData.bIgnoreLineTrace)
			{
				// 施加伤害到Actor
				ApplyDamageToTarget(Target, InitialHitResult);
			}
		}
	}

	/**
	 *
	 * @param DamageRatio 伤害比例, 爆炸内圈和外圈不一样
	 */
	void CalculateDamageRatio(const FHitResult& HitResult, float& DamageRatio)
	{
		float Distance = HitResult.Distance;
		DamageRatio = 1.0f;
		if (Distance > ExplosionData.InnerRadius)
		{
			if (ExplosionData.AttenuationCurve != nullptr)
			{
				const float RangePercent = GlobalFunctionLibrary::GetRangePct(ExplosionData.InnerRadius, ExplosionData.ExplosionRadius, Distance);
				DamageRatio = Math::Max(0.0f, ExplosionData.AttenuationCurve.GetFloatValue(RangePercent));
			}
			else
			{
				DamageRatio = GlobalFunctionLibrary::GetRangePct(ExplosionData.InnerRadius, ExplosionData.ExplosionRadius, Distance);
			}
		}
	}

	/**
	 * 对周围一片区域产生类似于手雷的爆炸伤害
	 *
	 * @param Target	造成伤害的Actor
	 * @param HitResult 射线检测结果
	 */
	void ApplyDamageToTarget(AActor Target, const FHitResult& HitResult)
	{
		// 爆炸内圈外圈距离衰减
		float DamageRatio = 1.0;
		CalculateDamageRatio(HitResult, DamageRatio);

		FNeonDamageContext DamageContext;
		DamageContext.Instigator = GetLyraCharacterFromActorInfo().GetActorInstigator();
		DamageContext.DamageCauser = GetLyraCharacterFromActorInfo();
		DamageContext.DamageHitResult = HitResult;
		DamageContext.Damage = CommonDamageConfig.Damage * DamageRatio;
		DamageContext.CommonDamageInfo = CommonDamageConfig.CommonDamageInfo;

		float Distance = HitResult.Distance;

		if (CommonDamageConfig.bSeparateInnerOuterEffect)
		{
			if (Distance > ExplosionData.InnerRadius)
			{ // 外圈伤害
				DamageContext.DamageTypeTag = CommonDamageConfig.OuterDamageTypeTag;
				DamageContext.DamageCauserExtendInfo.DamageRadius = ExplosionData.ExplosionRadius;
			}
			else
			{ // 内圈伤害
				DamageContext.DamageTypeTag = CommonDamageConfig.InnerDamageTypeTag;
				DamageContext.DamageCauserExtendInfo.DamageRadius = ExplosionData.InnerRadius;
			}
		}
		else
		{ // 不区分内外圈的话，一个Tag就够了
			DamageContext.DamageTypeTag = CommonDamageConfig.DamageTypeTag;
		}
		DamageContext.DamageCauserExtendInfo.CauserOrigin = HitResult.TraceStart;

		UNeonHitCommon::ApplyDamage(Target, DamageContext);
	}
}