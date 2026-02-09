UCLASS(meta = (DisplayName = "Explode, 不带动画", Category = "NeonAI|Ability"))
class UNeonAIAbility_Explode : UNeonAIAbilityBase
{

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "自杀的Tag")
	FGameplayTag KillSelfTag = GameplayTags::Damage_AI_KillSelf_ExplodeEffect;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "特效的tag")
	FGameplayTag KillSelfGameplayCueTag;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "伤害半径")
	float ExplodeRadius = 300.0f;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "配置体型怪同样走爆炸流程(Hit表)")
	TSet<ENeonMonsterSizeType> InludeExplodeMonsterType;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "是否死亡立马隐藏怪物")
	bool IsDeathHidden = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config", DisplayName = "爆炸伤害配置")
	FNeonUnifiedDamageConfig ExplodeDamageConfig;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "爆炸点碰撞检测类型")
	ETraceTypeQuery TraceType = ETraceTypeQuery::Lyra_TraceChannel_Weapon;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "Draw类型")
	EDrawDebugTrace DebugType = EDrawDebugTrace::None;

	UFUNCTION()
	void StartExplode()
	{
		AActor Owner = GetAvatarActorFromActorInfo();
		if (!IsValid(Owner))
		{
			return;
		}

		TArray<AActor> IgnoreTargets;
		IgnoreTargets.Add(Owner);
		TArray<FHitResult> HitResults;

		System::SphereTraceMulti(Owner.GetActorLocation(), Owner.GetActorLocation(), ExplodeRadius, TraceType, false, IgnoreTargets, DebugType, HitResults, true);

		FGameplayCueParameters CueParameters;
		CueParameters.Location = Owner.GetActorLocation();
		GetAbilitySystemComponentFromActorInfo().ExecuteGameplayCueWithParameters(KillSelfGameplayCueTag, CueParameters);

		TSet<AActor> HitTargets;
		for (auto& Ele : HitResults)
		{
			if (!HitTargets.Contains(Ele.GetActor()))
			{
				FNeonDamageContext DamageContext;
				DamageContext.Damage = ExplodeDamageConfig.Damage;
				DamageContext.DamageTypeTag = ExplodeDamageConfig.DamageTypeTag;

				ANeonAICharacter Monster = Cast<ANeonAICharacter>(Ele.GetActor());
				if (IsValid(Monster))
				{
					if (InludeExplodeMonsterType.Contains(Monster.MonsterSizeType))
					{
						//被炸到的怪会走爆炸特殊流程
						DamageContext.Damage = Monster.GetMaxHealth() * 10;
						DamageContext.DamageTypeTag = KillSelfTag;
					}
				}

				DamageContext.Instigator = Owner;
				DamageContext.DamageCauser = Owner;
				DamageContext.CommonDamageInfo = ExplodeDamageConfig.CommonDamageInfo;
				DamageContext.DamageHitResult = Ele;
				UNeonHitCommon::ApplyDamage(Ele.GetActor(), DamageContext);
				HitTargets.Add(Ele.GetActor());
			}
		}

		ANeonAICharacter NeonAICharacter = Cast<ANeonAICharacter>(Owner);

		FNeonDamageContext DamageContext;
		DamageContext.Damage = NeonAICharacter.GetMaxHealth() * 10;
		DamageContext.DamageTypeTag = KillSelfTag;
		DamageContext.Instigator = NeonAICharacter;
		DamageContext.DamageCauser = NeonAICharacter;
		FHitResult FakeHitResult(NeonAICharacter, NeonAICharacter.Mesh, NeonAICharacter.GetActorLocation(), NeonAICharacter.GetActorForwardVector());
		DamageContext.DamageHitResult = FakeHitResult;
		DamageContext.DamageCauserExtendInfo.CauserOrigin = NeonAICharacter.GetActorLocation();
		DamageContext.DamageCauserExtendInfo.DamageRadius = 500;
		DamageContext.CommonDamageInfo.AttackLevel = 9999;
		UNeonHitCommon::ApplyDamage(NeonAICharacter, DamageContext);
		if (IsDeathHidden)
		{
			NeonAICharacter.SetHiddenByPriority(ENeonAIVisibilityPriority::Dead);
		}
	}

	UFUNCTION(BlueprintOverride)
	void ActivateAbility()
	{
		AActor Owner = GetAvatarActorFromActorInfo();
		if (!IsValid(Owner))
		{
			EndAbility();
			return;
		}

		StartExplode();
		EndAbility();
	}
};