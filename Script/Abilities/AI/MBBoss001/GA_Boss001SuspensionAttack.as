
// MBBoss001 悬吊攻击
UCLASS(meta = (DisplayName = "MBBoss001悬吊攻击"))
class UScriptGameplayAbility_Boss001SuspensionAttack_AS : UNeonAIAbilityMontageBase
{

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "开始撞击")
	FGameplayTagContainer StartImpactTag;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "伤害生成中心点偏移")
	FVector DamageOffset;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "内圈范围")
	float InnerCircleRange = 300.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config", DisplayName = "内圈伤害配置")
	FNeonUnifiedDamageConfig InnerCircleDamageConfig;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "外圈范围")
	float OuterCircleRange = 800.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config", DisplayName = "外圈伤害配置")
	FNeonUnifiedDamageConfig OuterCircleDamageConfig;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "悬吊攻击检查目标碰撞类型")
	ETraceTypeQuery TraceType;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "是否开启射线检测 攻击范围")
	EDrawDebugTrace DebugType = EDrawDebugTrace::None;

	UPROPERTY()
	ANeonAICharacter Owner = nullptr;

	UScriptGameplayAbility_Boss001SuspensionAttack_AS()
	{
	}

	UFUNCTION(BlueprintOverride)
	void ActivateAbility()
	{
		AActor AbilityActor = GetAvatarActorFromActorInfo();
		if (!IsValid(AbilityActor))
		{
			return;
		}
		ANeonAICharacter AbilityCharacter = Cast<ANeonAICharacter>(AbilityActor);

		if (!IsValid(AbilityCharacter))
		{
			return;
		}

		Owner = AbilityCharacter;
	}

	UFUNCTION(BlueprintOverride)
	void OnReceivedGameplayEvent(FGameplayTag EventTag, FGameplayEventData EventData)
	{
		if (!Owner.HasAuthority())
		{
			return;
		}

		if (StartImpactTag.HasTag(EventTag))
		{
			// 收到撞击通知
			TArray<AActor> IgnoreTargets;
			IgnoreTargets.Add(Owner);
			TArray<FHitResult> HitResults;

			FVector DamagePoint = Owner.GetActorLocation() + DamageOffset;
			bool bIsHit = System::SphereTraceMulti(DamagePoint, DamagePoint, OuterCircleRange, TraceType, false, IgnoreTargets, DebugType, HitResults, true);
			if (bIsHit)
			{
				TSet<AActor> HitTargets;
				for (auto& Ele : HitResults)
				{
					HitTargets.Add(Ele.GetActor());
				}

				for (auto Ele : HitTargets)
				{
					FVector2D TargetLocation2D = FVector2D(Ele.GetActorLocation().X, Ele.GetActorLocation().Y);
					FVector2D DamageLocation2D = FVector2D(DamagePoint.X, DamagePoint.Y);

					FNeonDamageContext DamageContext;
					DamageContext.Instigator = Owner;
					DamageContext.DamageCauser = Owner;

					if (TargetLocation2D.DistSquared(DamageLocation2D) <= InnerCircleRange * InnerCircleRange)
					{
						// 内圈伤害
						DamageContext.Damage = InnerCircleDamageConfig.Damage;

						DamageContext.DamageTypeTag = InnerCircleDamageConfig.DamageTypeTag;
						DamageContext.CommonDamageInfo = InnerCircleDamageConfig.CommonDamageInfo;
					}
					else
					{
						// 外圈伤害
						DamageContext.Damage = OuterCircleDamageConfig.Damage;
						DamageContext.DamageTypeTag = OuterCircleDamageConfig.DamageTypeTag;
						DamageContext.CommonDamageInfo = OuterCircleDamageConfig.CommonDamageInfo;
					}

					UNeonHitCommon::ApplyDamage(Ele, DamageContext);
				}
			}
		}
	}
};