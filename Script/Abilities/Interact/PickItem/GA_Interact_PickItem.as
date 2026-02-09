class UGameplayAbility_Interact_PickItem : UNeonGameplayAbility_Interact
{
	/* 配置 */
	UPROPERTY(EditAnywhere, Category = "Config", meta=(DisplayName="拾取动画蒙太奇"))
	TObjectPtr<UAnimMontage> PickMontage;

	private UAbilityTask_WaitGameplayEvent WaitPickItemEndTask;

	UFUNCTION(BlueprintOverride)
	void ActivateAbility()
	{
		if(!IsValid(PickMontage.Get()))
		{
			Error(f"ActivateAbility PickMontage is null");
			EndAbility();
			return;
		}

		UAbilityTask_PlayMontageAndWait Task = AngelscriptAbilityTask::PlayMontageAndWait(this, n"Task_PlayMontageAndWait_PickItem", PickMontage);
		Task.OnCompleted.AddUFunction(this,n"OnPickItemMontageCompleted");
        Task.ReadyForActivation();

		WaitPickItemEndTask = AngelscriptAbilityTask::WaitGameplayEvent(this, GameplayTags::Ability_Message_Interact_PickItem_End);
		WaitPickItemEndTask.EventReceived.AddUFunction(this, n"OnPickItemEnd");
		WaitPickItemEndTask.ReadyForActivation();
	}

	UFUNCTION()
    void OnPickItemMontageCompleted()
    {
		EndAbility();
	}

	UFUNCTION()
	void OnPickItemEnd(FGameplayEventData Payload)
	{
		//暂时先播完结束
		EndAbility();
	}
}