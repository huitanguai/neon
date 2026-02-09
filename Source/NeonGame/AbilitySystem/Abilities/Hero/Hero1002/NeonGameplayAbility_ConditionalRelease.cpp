// Fill out your copyright notice in the Description page of Project Settings.


#include "AbilitySystem/Abilities/Hero/Hero1002/NeonGameplayAbility_ConditionalRelease.h"

#include "TimerManager.h"
#include "AbilitySystemComponent.h"
#include "Abilities/Tasks/AbilityTask_WaitInputRelease.h"
#include "AbilitySystem/Abilities/Tasks/NeonAbilityTask_PlayMontageWaitForEvent.h"
#include "Base/Character/NeonCharacterBase.h"
#include "Engine/World.h"
#include "Equipment/LyraEquipmentManagerComponent.h"
#include "AbilitySystem/Abilities/Hero/Hero1002/PreviewEffectComponent.h"
#include "Weapons/NeonGlobalWeaponSubsystem.h"


void UNeonGameplayAbility_ConditionalRelease::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                                              const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
                                                              const FGameplayEventData* TriggerEventData)
{
	// Initialize
	ReleaseState.Reset();
	
	if (auto Character = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo()))
	{
		bIsEmptyHandBefore = Character->GetCurrentPlayerIsEmptyHand();
	}

	// 绑定事件
	if (bIsEmptyHandBefore)
	{
		PlayAnimation();
	}
	else
	{
		// 如果换弹动画被打断了，或者顺切，也可以触发回调
		if (UNeonGlobalWeaponSubsystem* WeaponSubsystem = UNeonGlobalWeaponSubsystem::Get(GetWorld()); IsLocallyControlled())
		{
			WeaponSubsystem->OnEquipmentInstanceVisualToBack.AddDynamic(this, &ThisClass::OnCurrentWeaponToBack);
		}
	}
	
	// 可以顺切
	if (bUseEmptyHand)
	{
		if (auto EquipmentComp = ULyraEquipmentManagerComponent::FindEquipmentManagerComp(GetAvatarActorFromActorInfo()))
		{
			EquipmentComp->ChangePlayerToEmptyHand(bForceEmptyHand);
		}
	}

	// Preview Effect
	if (PreviewParams.VisualFlags != 0 && GetAvatarActorFromActorInfo()->GetNetMode() != NM_DedicatedServer)
	{
		PreviewEffectComponent = UPreviewBlueprintLibrary::StartConditionalPreview(GetAvatarActorFromActorInfo(), PreviewParams);
	}

	// Input Task
	ConditionalReleaseTask = UAbilityTask_WaitInputRelease::WaitInputRelease(this, false);
	ConditionalReleaseTask->OnRelease.AddUniqueDynamic(this, &ThisClass::InputReleaseCallBack);
	ConditionalReleaseTask->ReadyForActivation();

	RegisterTargetDataCallbacks();

	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
}

void UNeonGameplayAbility_ConditionalRelease::EndAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility, bool bWasCancelled)
{
	if (!bPreserveAbilityModeOnEnd && !GetAbilitySystemComponentFromActorInfo()->HasAnyMatchingGameplayTags(ConcurrentAbilityTags) && IsLocallyControlled())
	{
		ReequipWeapon(bWasCancelled);
	}

	if (PreviewEffectComponent)
	{
		PreviewEffectComponent->CleanupPreview();
	}

	CleanupTasksAndTimers();
	
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UNeonGameplayAbility_ConditionalRelease::PlayAnimation()
{
	if (auto MontageTask = CreateMontageTask(AbilityMontage, "StartAnimation", NAME_None, true))
	{
		MontageTask->EventReceived.AddUniqueDynamic(this, &ThisClass::OnEventReceivedCallback);
		MontageTask->OnCompleted.AddUniqueDynamic(this, &ThisClass::OnAbilityAnimationEnded);
		MontageTask->OnInterrupted.AddUniqueDynamic(this, &ThisClass::OnAbilityAnimationEnded);
		MontageTask->ReadyForActivation();
	}
	else
	{
		ReleaseState.bAnimationNotified = true;
	}
}

void UNeonGameplayAbility_ConditionalRelease::ReequipWeapon(bool bWasCancelled)
{
	// 只有之前不是空手才需要重新装备武器
	if (bUseEmptyHand && !bIsEmptyHandBefore && !bWasCancelled && IsLocallyControlled())
	{
		if (auto EquipmentComp = ULyraEquipmentManagerComponent::FindEquipmentManagerComp(GetAvatarActorFromActorInfo()))
		{
			EquipmentComp->RemoveActiveWeaponInst();
		}
	}
}

void UNeonGameplayAbility_ConditionalRelease::OnCurrentWeaponToBack(ANeonCharacterBase* Character,
	ULyraEquipmentInstance* EquipmentInstanceInstance)
{
	if (Character == GetAvatarActorFromActorInfo())
	{
		PlayAnimation();
		
		if (UNeonGlobalWeaponSubsystem* WeaponSubsystem = UNeonGlobalWeaponSubsystem::Get(GetWorld()))
		{
			WeaponSubsystem->OnEquipmentInstanceVisualToBack.RemoveDynamic(this, &ThisClass::OnCurrentWeaponToBack);
		}
	}
}

void UNeonGameplayAbility_ConditionalRelease::InputReleaseCallBack(float TimerHeld)
{
	ReleaseState.MarkInputReceived();
	TryExecuteConditionalRelease();
	ExecuteInputRelease();
}

void UNeonGameplayAbility_ConditionalRelease::OnEventReceivedCallback(const FGameplayTag EventTag,
	const FGameplayEventData EventData)
{
	ReleaseState.MarkAnimationNotified();
	TryExecuteConditionalRelease();
}

void UNeonGameplayAbility_ConditionalRelease::PlayEndMontage()
{
	if (!IsValid(EndAbilityMontage))
	{
		return;
	}
	
	if (auto MontageTask = CreateMontageTask(EndAbilityMontage, "EndAnimation", NAME_None, false))
	{
		MontageTask->ReadyForActivation();
	}
}

UNeonAbilityTask_PlayMontageWaitForEvent* UNeonGameplayAbility_ConditionalRelease::CreateMontageTask(UAnimMontage* MontageToPlay, FName TaskInstanceName, FName StartSectionName, bool bStopWhenAbilityEnds)
{
	if (!MontageToPlay)
	{
		return nullptr;
	}

	return UNeonAbilityTask_PlayMontageWaitForEvent::PlayMontageAndWaitForEvent(
		this,
		TaskInstanceName,
		MontageToPlay,
		FGameplayTagContainer(AnimationEventTag),
		1,
		StartSectionName,
		bStopWhenAbilityEnds
	);
}

void UNeonGameplayAbility_ConditionalRelease::RegisterTargetDataCallbacks()
{
	if (!WantsTargetDataReplication() && !K2_WantsTargetDataReplication())
	{
		return;
	}

	if (!CurrentActorInfo)
	{
		return;
	}

	UAbilitySystemComponent* MyAbilityComponent = CurrentActorInfo->AbilitySystemComponent.Get();
	if (!MyAbilityComponent)
	{
		return;
	}

	OnTargetDataReadyCallbackDelegateHandle = MyAbilityComponent->AbilityTargetDataSetDelegate(CurrentSpecHandle, CurrentActivationInfo.GetActivationPredictionKey()).AddUObject(this, &ThisClass::OnTargetDataReadyCallback);
}

void UNeonGameplayAbility_ConditionalRelease::UnregisterTargetDataCallbacks()
{
	if (!WantsTargetDataReplication() && !K2_WantsTargetDataReplication())
	{
		return;
	}

	if (!CurrentActorInfo)
	{
		return;
	}

	UAbilitySystemComponent* MyAbilityComponent = CurrentActorInfo->AbilitySystemComponent.Get();
	if (!MyAbilityComponent)
	{
		return;
	}

	if (OnTargetDataReadyCallbackDelegateHandle.IsValid())
	{
		MyAbilityComponent->AbilityTargetDataSetDelegate(CurrentSpecHandle, CurrentActivationInfo.GetActivationPredictionKey()).Remove(OnTargetDataReadyCallbackDelegateHandle);
		OnTargetDataReadyCallbackDelegateHandle.Reset();
	}

	MyAbilityComponent->ConsumeClientReplicatedTargetData(CurrentSpecHandle, CurrentActivationInfo.GetActivationPredictionKey());
	OnTargetDataProcessed();
}

void UNeonGameplayAbility_ConditionalRelease::OnTargetDataReadyCallback(const FGameplayAbilityTargetDataHandle& InData,
	FGameplayTag ApplicationTag)
{
	// Only the server processes replicated target data.
	if (!HasAuthority(&CurrentActivationInfo))
	{
		return;
	}

	UAbilitySystemComponent* MyAbilityComponent = CurrentActorInfo ? CurrentActorInfo->AbilitySystemComponent.Get() : nullptr;
	if (!MyAbilityComponent)
	{
		return;
	}

	if (InData.Num() > 0)
	{
		HandleServerTargetData(InData, ApplicationTag);
	}

	MyAbilityComponent->ConsumeClientReplicatedTargetData(CurrentSpecHandle, CurrentActivationInfo.GetActivationPredictionKey());
	OnTargetDataProcessed();
}

void UNeonGameplayAbility_ConditionalRelease::SendClientTargetDataToServer(const FGameplayAbilityTargetDataHandle& TargetData)
{
	if (!CurrentActorInfo)
	{
		return;
	}

	UAbilitySystemComponent* ASC = CurrentActorInfo->AbilitySystemComponent.Get();
	if (!ASC)
	{
		return;
	}
	
	const bool bShouldNotifyServer = CurrentActorInfo->IsLocallyControlled() && !CurrentActorInfo->IsNetAuthority();
	if (bShouldNotifyServer)
	{
		ASC->CallServerSetReplicatedTargetData(CurrentSpecHandle, CurrentActivationInfo.GetActivationPredictionKey(), TargetData, FGameplayTag(), ASC->ScopedPredictionKey);
	}

	ASC->ConsumeClientReplicatedTargetData(CurrentSpecHandle, CurrentActivationInfo.GetActivationPredictionKey());
}

void UNeonGameplayAbility_ConditionalRelease::TryExecuteConditionalRelease()
{
	if (ReleaseState.TryMarkConditionalExecuted())
	{
		ExecuteConditionalRelease();
	}
}

void UNeonGameplayAbility_ConditionalRelease::CleanupTasksAndTimers()
{
	UnregisterTargetDataCallbacks();

	if (ConditionalReleaseTask)
	{
		ConditionalReleaseTask->EndTask();
		ConditionalReleaseTask = nullptr;
	}
}

bool UNeonGameplayAbility_ConditionalRelease::GetPreviewAimLocation(FVector& OutAimLocation) const
{
	AActor* Avatar = GetAvatarActorFromActorInfo();
	if (IsValid(PreviewEffectComponent))
	{
		if (PreviewEffectComponent->GetLastValidAimLocation(OutAimLocation))
		{
			return true;
		}
	}

	FHitResult AimHit;
	FNeonAbilityPreviewParams Params = PreviewParams;
	Params.bValidatePreviewLocation = true;
	if (!UPreviewBlueprintLibrary::ResolvePreviewAimHitResult(Avatar, Params, AimHit))
	{
		return false;
	}

	OutAimLocation = AimHit.ImpactPoint;
	return true;
}

bool FConditionalReleaseState::TryMarkConditionalExecuted()
{
	if (!IsReady())
	{
		return false;
	}

	if (bConditionalExecuted)
	{
		return false;
	}

	bConditionalExecuted = true;
	return true;
}
