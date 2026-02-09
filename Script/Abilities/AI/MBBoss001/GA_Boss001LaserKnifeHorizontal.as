

// MBBoss001 激光梨刀 横向版
UCLASS(meta = (DisplayName = "MBBoss001激光梨刀 横向版"))
class UScriptGameplayAbility_Boss001LaserKnifeHorizontal_AS : UNeonAIAbilityMontageBase
{

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "远程技能资源")
	TSubclassOf<AScriptNeonAISkill_Laser_AS> RangeSkill;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "收到蓄力Loop的EventTag")
	FGameplayTagContainer ChargeLoopTag;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "蓄力结束EventTag")
	FGameplayTagContainer ChargeEndTag;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "收到喷射激光的EventTag")
	FGameplayTagContainer StartLaserTag;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "横向激光 两个终点的长度2D")
	float LaserEndDist = 1000.0f;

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
	TMap<FName, AScriptNeonAISkill_Laser_AS> RangeSkillEntitys;

	UPROPERTY()
	UNeonAIMBBoss001Component BossComponent = nullptr;

	UScriptGameplayAbility_Boss001LaserKnifeHorizontal_AS()
	{
	}

	UFUNCTION()
	void OnPartStateChange(FName PartName, bool State)
	{
		if (!State)
		{
			AScriptNeonAISkill_Laser_AS LaserEntity;
			if (RangeSkillEntitys.Find(PartName, LaserEntity))
			{
				if (IsValid(LaserEntity))
				{
					LaserEntity.DestroyActor();
				}
			}
		}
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
		BossComponent.PartStateChangeDelegate.AddUFunction(this, FName("OnPartStateChange"));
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
		if (ShowEffectEventTag.HasTag(EventTag))
		{
			BossComponent.ActivateChargeEffectByEvent(EffectAsset, true, true);
		}
		if (ChargeEndTag.HasTag(EventTag))
		{
			// 蓄力结束
			BossComponent.StartOrEndRecordLocation(false);
		}
		if (StartLaserTag.HasTag(EventTag))
		{
			// 激光喷射阶段
			BossComponent.ActivateChargeEffectByEvent(EffectAsset, false, true);
			for (auto LockTarget : BossComponent.GetLockTargetInfoByHorizontalLaser())
			{
				AScriptNeonAISkill_Laser_AS RangeSkillEntity = SpawnActor(RangeSkill, FVector(), FRotator());
				if (!IsValid(RangeSkillEntity))
				{
					return;
				}

				FVector CurLocation = Owner.Mesh.GetSocketLocation(LockTarget.GetValue().SocketName);
				RangeSkillEntity.SetActorLocation(CurLocation);

				FVector Dir = LockTarget.GetValue().FinalLocation - CurLocation;
				FRotator LookRotation = Dir.ToOrientationRotator();

				FVector RightVector = LookRotation.GetRightVector();

				float Temp = LockTarget.GetValue().LeftOrRight ? 1.0 : -1.0;
				FVector FocusStart = LockTarget.GetValue().FinalLocation - RightVector * LaserEndDist * 0.5f * Temp;
				FVector FocusEnd = LockTarget.GetValue().FinalLocation + RightVector * LaserEndDist * 0.5f * Temp;

				RangeSkillEntity.InitData(Owner, GetTargetActor(), FocusStart, FocusEnd);

				RangeSkillEntitys.Add(LockTarget.GetKey(), RangeSkillEntity);
			}

			BossComponent.StartOrEndRecordLocation(false);
		}
	}

	UFUNCTION(BlueprintOverride)
	void OnEndAbility(bool bWasCancelled)
	{
		BossComponent.StartOrEndRecordLocation(false);
		BossComponent.PartStateChangeDelegate.Unbind(this, FName("OnPartStateChange"));
	}
};