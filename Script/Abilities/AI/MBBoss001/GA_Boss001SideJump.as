

// 主动侧跳技能
UCLASS()
class UScriptGameplayAbility_Boss001SideJump_AS : UNeonAIAbilityBase
{

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "角度对应动画， 以怪物朝向玩家方向为基础朝向, 如果配置的60 代表以这个基础朝向顺时针转60度")
	TMap<int32, UAnimMontage> AngleMontage;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "检测阻挡的距离")
	float CheckBlockDist = 200.0f;

	UFUNCTION()
	void OnAnimMontageTaskCompleted(FGameplayTag EventTag, FGameplayEventData EventData)
	{
		EndAbility();
	}

	UFUNCTION(BlueprintOverride)
	void ActivateAbility()
	{
		AActor Owner = GetAvatarActorFromActorInfo();
		ANeonAICharacter OwnerCharcter = Cast<ANeonAICharacter>(Owner);
		if (!IsValid(OwnerCharcter))
		{
			EndAbility();
			return;
		}

		const AActor Target = GetTargetActor();
		if (!IsValid(Target))
		{
			EndAbility();
			return;
		}

		FVector TargetDir = Target.GetActorLocation() - OwnerCharcter.GetActorLocation();
		TargetDir.Z = 0;
		FRotator LookRotator = TargetDir.ToOrientationRotator();

		TArray<int32> ValidDir;

		FRotator TempRotator = LookRotator;
		FName ProfileName = OwnerCharcter.CapsuleComponent.GetCollisionProfileName();

		TArray<AActor> ActorsToIgnore;
		ActorsToIgnore.Add(OwnerCharcter);
		for (auto& Ele : AngleMontage)
		{
			TempRotator.Yaw = LookRotator.Yaw + Ele.GetKey();
			FVector EndPos = OwnerCharcter.GetActorLocation() + TempRotator.Vector() * CheckBlockDist;

			FHitResult HitResult;
			if (!System::LineTraceSingleByProfile(OwnerCharcter.GetActorLocation(), EndPos, ProfileName, false, ActorsToIgnore, EDrawDebugTrace::None, HitResult, true))
			{
				ValidDir.Add(Ele.GetKey());
			}
		}

		if (ValidDir.Num() == 0)
		{
			EndAbility();
			return;
		}

		int32 RandIndex = Math::RandRange(0, ValidDir.Num() - 1);
		//
		UAnimMontage DirMontage = AngleMontage[ValidDir[RandIndex]];
		//
		if (IsValid(DirMontage))
		{
			OwnerCharcter.SetActorRotation(LookRotator);
			UNeonAbilityTask_PlayMontageWaitForEvent Task = Neon::PlayMontageAndWaitForEvent(this, n"SideJump", DirMontage, FGameplayTagContainer());
			if (IsValid(Task))
			{
				Task.OnCompleted.AddUFunction(this, n"OnAnimMontageTaskCompleted");
				Task.OnBlendOut.AddUFunction(this, n"OnAnimMontageTaskCompleted");
				Task.OnCancelled.AddUFunction(this, n"OnAnimMontageTaskCompleted");
				Task.OnInterrupted.AddUFunction(this, n"OnAnimMontageTaskCompleted");
                Task.ReadyForActivation();
			}
            else
            {
                EndAbility();
            }
		}
	}
}

// 被动侧跳
UCLASS()
class UScriptGameplayAbility_Boss001PassiveSideJump_AS : UNeonAIAbilityBase
{

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "受到多少伤害尝试主动激活侧跳技能")
	float AccumulateDamage = 1000.0f;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "满足伤害条件后 激活技能的概率条件 (0-1之间的一个小数)", Meta = (ClampMin = 0.f, ClampMax = 1.f))
	float Probability = 0.5f;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "满足伤害条件后 激活技能的距离条件 默认小于")
	float DistLimit = 600.0f;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "满足伤害条件后 激活技能的角度条件 默认小于")
	float AngleLimit = 60.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Config", DisplayName = "侧跳技能的GATag")
	FGameplayTagContainer SideJumpGATag;

	float CurAccumulateDamage = .0f;

	UFUNCTION()
	void OnReceiveDamage(const FRepDamageInfo&in DamageInfo)
	{
		const AActor Target = GetTargetActor();
		AActor Owner = GetAvatarActorFromActorInfo();

		CurAccumulateDamage += DamageInfo.Damage;
		if (!IsValid(Target) || !IsValid(Owner))
		{
			return;
		}

		if (CurAccumulateDamage >= AccumulateDamage)
		{
			float RandValue = Math::RandRange(.0f, 1.0f);
			if (RandValue <= Probability)
			{
				float DistSqr = Owner.GetActorLocation().DistSquared(Target.GetActorLocation());
				if (DistSqr <= DistLimit * DistLimit)
				{
					FVector TargetDir = Target.GetActorLocation() - Owner.GetActorLocation();
					TargetDir.Z = 0;
					TargetDir = TargetDir.GetSafeNormal();

					float CrossValue = TargetDir.DotProduct(Owner.GetActorForwardVector());
					float Radian = Math::Acos(CrossValue);
					float Angle = Math::RadiansToDegrees(Radian);
					if (Angle <= AngleLimit)
					{
						GetAbilitySystemComponentFromActorInfo().TryActivateAbilitiesByTag(SideJumpGATag);
						CurAccumulateDamage = .0f;
					}
				}
			}
		}
	}

	UFUNCTION(BlueprintOverride)
	void ActivateAbility()
	{
		AActor Owner = GetAvatarActorFromActorInfo();
		ANeonAICharacter OwnerCharcter = Cast<ANeonAICharacter>(Owner);
		if (!IsValid(OwnerCharcter))
		{
			return;
		}

		UHitReactionComponent HitComponent = OwnerCharcter.GetComponentByClass(UHitReactionComponent);
		if (!IsValid(HitComponent))
		{
			return;
		}

		CurAccumulateDamage = .0f;
		HitComponent.OnDamageEventReceived.AddUFunction(this, FName("OnReceiveDamage"));
	}

	UFUNCTION(BlueprintOverride)
	void OnEndAbility(bool bWasCancelled)
	{
		AActor Owner = GetAvatarActorFromActorInfo();
		ANeonAICharacter OwnerCharcter = Cast<ANeonAICharacter>(Owner);
		if (!IsValid(OwnerCharcter))
		{
			return;
		}

		UHitReactionComponent HitComponent = OwnerCharcter.GetComponentByClass(UHitReactionComponent);
		if (!IsValid(HitComponent))
		{
			return;
		}

		HitComponent.OnDamageEventReceived.Unbind(this, FName("OnReceiveDamage"));
	}
}