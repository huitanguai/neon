

USTRUCT()
struct FEyesInfo
{

	// 发射激光的数量
	UPROPERTY(BlueprintReadWrite, DisplayName = "眼睛发射激光的数量")
	int32 LaserNum = 1;

	// 多个激光的夹角
	UPROPERTY(BlueprintReadWrite, DisplayName = "眼睛发射多个激光之间的角度差")
	float DeltaAngle = 15.0f;

	UPROPERTY(BlueprintReadWrite, DisplayName = "低头角度")
	float DownAngle = 30.0f;

	UPROPERTY(BlueprintReadWrite, DisplayName = "抬头角度")
	float UpAngle = 90.0f;

}

USTRUCT()
struct FLaserPool
{
	UPROPERTY()
	TArray<AScriptNeonAISkill_Laser_AS> LaserPool;
}

// MBBoss001 激光梨刀 垂直版
UCLASS(meta = (DisplayName = "MBBoss001激光梨刀 直线版"))
class UScriptGameplayAbility_Boss001LaserLiDaoVertical_AS : UNeonAIAbilityMontageBase
{
	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "Boss眼睛部位名字对应的攻击角度限制")
	TMap<FName, FEyesInfo> BossAttackInfo;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "远程技能资源")
	TSubclassOf<AScriptNeonAISkill_Laser_AS> RangeSkill;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "收到蓄力Loop的EventTag")
	FGameplayTagContainer ChargeLoopTag;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "蓄力结束EventTag")
	FGameplayTagContainer ChargeEndTag;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "收到喷射激光的EventTag")
	FGameplayTagContainer StartLaserSectionTag;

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
	TMap<FName, FLaserPool> RangeSkillEntitys;

	UPROPERTY()
	UNeonAIMBBoss001Component BossComponent = nullptr;

	UScriptGameplayAbility_Boss001LaserLiDaoVertical_AS()
	{
	}

	UFUNCTION()
	void OnPartStateChange(FName PartName, bool State)
	{
		if (!State)
		{
			FLaserPool LaserPool;
			if (RangeSkillEntitys.Find(PartName, LaserPool))
			{
				for (auto& Ele : LaserPool.LaserPool)
				{
					if (IsValid(Ele))
					{
						Ele.DestroyActor();
					}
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
		if (ChargeEndTag.HasTag(EventTag))
		{
			// 蓄力结束
			BossComponent.StartOrEndRecordLocation(false);
		}

		if (ShowEffectEventTag.HasTag(EventTag))
		{
			BossComponent.ActivateChargeEffectByEvent(EffectAsset, true, false);
		}

		if (StartLaserSectionTag.HasTag(EventTag))
		{
			// 喷射激光
			BossComponent.ActivateChargeEffectByEvent(EffectAsset, false, false);
			for (auto LockTarget : BossComponent.GetLockTargetInfo())
			{
				FEyesInfo EyesInfo;
				if (BossAttackInfo.Find(LockTarget.GetKey(), EyesInfo))
				{
					FVector EyesLocation = Owner.Mesh.GetSocketLocation(LockTarget.GetValue().SocketName);
					FVector Dir = (LockTarget.GetValue().FinalLocation - EyesLocation).GetSafeNormal();
					FRotator DirRotator = Dir.ToOrientationRotator();
					FLaserPool AllLaser;
					for (int32 Index = 0; Index < EyesInfo.LaserNum; ++Index)
					{
						FRotator CurRotator = DirRotator;

						if (Index != 0)
						{
							bool OddNum = (Index + 1) % 2 == 0;
							int32 multiplier = Math::IntegerDivisionTrunc(Index + 1, 2);
							float OffsetAngle = multiplier * EyesInfo.DeltaAngle * (OddNum ? 1 : -1);
							CurRotator.Yaw = CurRotator.Yaw + OffsetAngle;
						}

						AScriptNeonAISkill_Laser_AS RangeSkillEntity = SpawnActor(RangeSkill, FVector(), FRotator());
						if (!IsValid(RangeSkillEntity))
						{
							continue;
						}
						RangeSkillEntity.SetActorLocation(EyesLocation);

						FVector DownVector = FVector(.0f, .0f, -1.0f);
						FRotator DownRotator = DownVector.ToOrientationRotator();
						DownRotator.Yaw = CurRotator.Yaw;

						FRotator StartRotator = DownRotator + FRotator(EyesInfo.DownAngle, .0f, .0f);
						FRotator TargetRotator = DownRotator + FRotator(EyesInfo.UpAngle, .0f, .0f);

						RangeSkillEntity.InitData(Owner, GetTargetActor(), StartRotator, TargetRotator);
						AllLaser.LaserPool.Add(RangeSkillEntity);
					}
					RangeSkillEntitys.Add(LockTarget.GetKey(), AllLaser);
				}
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