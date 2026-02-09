UCLASS()
class UNeonAIAudioComponent_AS : UActorComponent
{
	UPROPERTY()
	ANeonAICharacter AiOwner = nullptr;

	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		AiOwner = Cast<ANeonAICharacter>(GetOwner());

		AiOwner.GetAIStateManageComponent().OnBehaviorStateChanged.AddUFunction(this, n"OnAiStateChangeToPlaySound");
	}

	UFUNCTION()
	void OnAiStateChangeToPlaySound(ENeonAIBehaviorState NewState, ENeonAIBehaviorState OldState)
	{
		if (!IsValid(AiOwner.GetAIPawnData()))
		{
			return;
		}
		switch (NewState)
		{
			case ENeonAIBehaviorState::Idle:
				break;
			case ENeonAIBehaviorState::Patrol:
				break;
			case ENeonAIBehaviorState::Search:
				break;
			case ENeonAIBehaviorState::Alert:
				PlayRandomSound(AiOwner.GetAIPawnData().EnterAlertSounds);
				break;
			case ENeonAIBehaviorState::Combat:
				PlayRandomSound(AiOwner.GetAIPawnData().EnterBattleSounds);
				break;
			case ENeonAIBehaviorState::RequestSupport:
				break;
			case ENeonAIBehaviorState::Max:
				break;
		}
	}

	void PlayRandomSound(TArray<TSoftObjectPtr<UAkAudioEvent>> SoundPool)
	{
		if (SoundPool.Num() == 0)
		{
			return;
		}
		int32 Index = Math::RandRange(0, SoundPool.Num() - 1);
        UAkAudioEvent Sound = Cast<UAkAudioEvent>(SoundPool[Index].ToSoftObjectPath().TryLoad());
        if (IsValid(Sound))
        {
            AkGameplay::PostEvent(Sound, AiOwner, 0);
        }
	}
}