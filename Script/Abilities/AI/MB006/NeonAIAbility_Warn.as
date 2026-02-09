UCLASS(meta = (DisplayName = "Warn", Category = "NeonAI|Ability"))
class UNeonAIAbility_Warn : UNeonAIAbilityBase
{
	default IsTickEveryFrame = true;

	UPROPERTY(EditDefaultsOnly, Category = "Config", DisplayName = "远距离")
	float FarDist = 1500.f;

	UPROPERTY(EditDefaultsOnly, Category = "Config", DisplayName = "表现GC", meta = (Categories = "GameplayCue"))
	FGameplayTag DistAppearanceGCTag;

	bool bIsFarOrClose = true;

	bool bFirst = true;

	UPROPERTY()
	APawn LastClosePawn = nullptr;


	void SynGC(float DistSqr, APawn ClosePawn)
	{
		FGameplayCueParameters GameplayCueParameters;
		GameplayCueParameters.AbilityLevel = bIsFarOrClose ? 1 : 0;
		GameplayCueParameters.SetInstigator(GetAvatarActorFromActorInfo());
		GameplayCueParameters.RawMagnitude = Math::Sqrt(DistSqr);
		GameplayCueParameters.SetEffectCauser(ClosePawn);
		GetAbilitySystemComponentFromActorInfo().AddGameplayCueWithParameters(DistAppearanceGCTag, GameplayCueParameters);
	}

	UFUNCTION(BlueprintOverride)
	void OnTick(float DeltaTime)
	{
		AGameStateBase GameStateBase = Gameplay::GetGameState();
		if (!IsValid(GameStateBase))
		{
			return;
		}
		APawn ClosePawn = nullptr;
		float MinDistSqr = FarDist * FarDist + 10000.0f;
		for (auto& Ele : GameStateBase.PlayerArray)
		{
			if (!IsValid(Ele.Get()))
			{
				continue;
			}

			if (!IsValid(Ele.Get().GetPlayerController()))
			{
				continue;
			}

			APawn Pawn = Ele.Get().GetPlayerController().GetControlledPawn();
			if (!IsValid(Pawn))
			{
				continue;
			}
			AActor Owner = GetAvatarActorFromActorInfo();
			float DistSqr = Pawn.GetActorLocation().DistSquared(Owner.GetActorLocation());
			if (DistSqr < MinDistSqr)
			{
				MinDistSqr = DistSqr;
				ClosePawn = Pawn;
			}
		}

		bool bIsFar = MinDistSqr > FarDist * FarDist;
		if (bFirst)
		{
			LastClosePawn = ClosePawn;
			bIsFarOrClose = bIsFar;
			bFirst = false;
			SynGC(MinDistSqr, ClosePawn);
			return;
		}

		if (ClosePawn != LastClosePawn)
		{
			//最近的玩家改变
			LastClosePawn = ClosePawn;
			bIsFarOrClose = bIsFar;
			SynGC(MinDistSqr, ClosePawn);
			return;
		}

		if (bIsFarOrClose != bIsFar)
		{
			bIsFarOrClose = bIsFar;
			SynGC(Math::Sqrt(MinDistSqr), ClosePawn);
		}
	}

	UFUNCTION(BlueprintOverride)
	void ActivateAbility()
	{
		LastClosePawn = nullptr;
		StartTick();
	}

	UFUNCTION(BlueprintOverride)
    void OnEndAbility(bool bWasCancelled)
	{
		GetAbilitySystemComponentFromActorInfo().RemoveGameplayCue(DistAppearanceGCTag);
	}
};