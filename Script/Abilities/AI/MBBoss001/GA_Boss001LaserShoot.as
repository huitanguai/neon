
// MBBoss001 激光射击
UCLASS(meta = (DisplayName = "MBBoss001激光射击"))
class UScriptGameplayAbility_Boss001LaserShoot_AS : UNeonAIAbilityMontageBase
{

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "远程技能资源")
	TSubclassOf<AScriptNeonAISkill_LaserShoot_AS> RangeSkill;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "收到蓄力Loop的EventTag")
	FGameplayTagContainer ChargeLoopTag;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "蓄力结束EventTag")
	FGameplayTagContainer ChargeEndTag;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "收到喷射激光的EventTag")
	FGameplayTagContainer StartLaserSectionTag;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "地面碰撞类型")
	TArray<EObjectTypeQuery> ObjectTypes;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "收到显示特效的EventTag")
	FGameplayTagContainer ShowEffectEventTag;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "特效资源")
	TSoftObjectPtr<UNiagaraSystem> EffectAsset;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "是否开启射线检测 描绘激光正确方向")
	EDrawDebugTrace DebugType = EDrawDebugTrace::None;

	UPROPERTY()
	ANeonAICharacter Owner = nullptr;

	// 远程技能的实体
	UPROPERTY()
	TMap<FName, AScriptNeonAISkill_LaserShoot_AS> RangeSkillEntitys;

	// MBBoss001 攻击机制管理组件
	UPROPERTY()
	UNeonAIMBBoss001Component BossComponent = nullptr;

	UScriptGameplayAbility_Boss001LaserShoot_AS()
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
		BossComponent = Owner.GetComponentByClass(UNeonAIMBBoss001Component);
		if (!IsValid(BossComponent))
		{
			EndAbility();
			return;
		}
		RangeSkillEntitys.Reset();
	}

	UFUNCTION(BlueprintOverride)
	void OnReceivedGameplayEvent(FGameplayTag EventTag, FGameplayEventData EventData)
	{
		if (!Owner.HasAuthority())
		{
			return;
		}

		if (ChargeLoopTag.HasTag(EventTag))
		{
			// 蓄力阶段 Boss每个眼球锁定玩家的位置
			BossComponent.LaserSkillFilterTarget();
			BossComponent.StartOrEndRecordLocation(true);
		}
		if (ChargeEndTag.HasTag(EventTag))
		{
			//蓄力结束
			BossComponent.StartOrEndRecordLocation(false);
		}
		if (ShowEffectEventTag.HasTag(EventTag))
		{
			BossComponent.ActivateChargeEffectByEvent(EffectAsset, true, false);
		}
		if (StartLaserSectionTag.HasTag(EventTag))
		{
			// 激光喷射阶段
			BossComponent.ActivateChargeEffectByEvent(EffectAsset, false, false);
			FHitResult HitResult;
			TArray<AActor> IgnoreTargets;
			IgnoreTargets.Add(Owner);

			for (auto& LockTarget : BossComponent.GetLockTargetInfo())
			{
				FVector StartLocation = Owner.Mesh.GetSocketLocation(LockTarget.GetValue().SocketName);
				FVector Dir = LockTarget.GetValue().FinalLocation - StartLocation;

				FVector EndLocation = StartLocation + Dir.GetSafeNormal() * 10000.0f;

				FVector LockTargetLocation = LockTarget.GetValue().FinalLocation;
				bool bIsHit = System::LineTraceSingleForObjects(StartLocation, EndLocation, ObjectTypes, false, IgnoreTargets, DebugType, HitResult, true);
				if (bIsHit)
				{
					LockTargetLocation = HitResult.ImpactPoint;
				}

				AScriptNeonAISkill_LaserShoot_AS RangeSkillEntity = SpawnActor(RangeSkill, FVector(), FRotator());
				if (!IsValid(RangeSkillEntity))
				{
					return;
				}
				RangeSkillEntity.SetActorLocation(StartLocation);
				RangeSkillEntity.InitData(Owner, LockTarget.GetValue().TargetActor, LockTargetLocation);
				RangeSkillEntitys.Add(LockTarget.GetKey(), RangeSkillEntity);
			}

			BossComponent.StartOrEndRecordLocation(false);
		}
	}


	UFUNCTION(BlueprintOverride)
	void OnEndAbility(bool bWasCancelled)
	{
		BossComponent.StartOrEndRecordLocation(false);
	}
};