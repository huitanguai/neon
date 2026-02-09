// Copyright Epic Games, Inc. All Rights Reserved.

#include "LyraGameplayAbility_Death.h"

#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "AbilitySystem/Abilities/Tasks/NeonAbilityTask_PlayMontageWaitForEvent.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "Character/LyraHealthComponent.h"
#include "Character/LyraCharacter.h"
#include "LyraGameplayTags.h"
#include "LyraLogChannels.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "Player/LyraPlayerController.h"
#include "Trace/Trace.inl"
#include "Player/LyraPlayerState.h"
#include "Tools/NeonLogSetting.h"
#include "Weapons/NeonShootWeaponInstance.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(LyraGameplayAbility_Death)

ULyraGameplayAbility_Death::ULyraGameplayAbility_Death(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerInitiated;

	if (HasAnyFlags(RF_ClassDefaultObject))
	{
		// Add the ability trigger tag as default to the CDO.
		FAbilityTriggerData TriggerData;
		TriggerData.TriggerTag = LyraGameplayTags::GameplayEvent_Death;
		TriggerData.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
		AbilityTriggers.Add(TriggerData);
	}
}

void ULyraGameplayAbility_Death::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
                                                 const FGameplayEventData* TriggerEventData)
{
	check(ActorInfo);

	// Save hero skill data before death
	ALyraPlayerState* LyraPlayerState = GetLyraPlayerControllerFromActorInfo()->GetLyraPlayerState();
	LyraPlayerState->SaveHeroSkillData(GetAvatarActorFromActorInfo());

	ULyraAbilitySystemComponent* LyraASC = CastChecked<ULyraAbilitySystemComponent>(ActorInfo->AbilitySystemComponent.Get());

	FGameplayTagContainer AbilityTypesToIgnore;
	AbilityTypesToIgnore.AddTag(LyraGameplayTags::Ability_Behavior_SurvivesDeath);

	// Cancel all abilities and block others from starting.
	LyraASC->CancelAbilities(nullptr, &AbilityTypesToIgnore, this);

	SetCanBeCanceled(false);

	if (!ChangeActivationGroup(ELyraAbilityActivationGroup::Exclusive_Blocking))
	{
		NEON_UE_LOG(this, LogLyraAbilitySystem, Error, TEXT("ULyraGameplayAbility_Death::ActivateAbility: Ability [%s] failed to change activation group to blocking."), *GetName());
	}

	StartDeath();
	//UnLua::CallTableFunc(UnLua::GetState(), "CppCallLua", "KillMonster", TriggerEventData);
	UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
	FGameplayTag MyTag = FGameplayTag::RequestGameplayTag(FName("Event.Task.KillMonster"));
	FLyraGameplayAbilityDeathParam LyraGameplayAbilityDeathParam;
	LyraGameplayAbilityDeathParam.TriggerEventData.EventTag = TriggerEventData->EventTag;
	LyraGameplayAbilityDeathParam.TriggerEventData.Target = TriggerEventData->Target;
	LyraGameplayAbilityDeathParam.TriggerEventData.Instigator = TriggerEventData->Instigator;
	MessageSubsystem.BroadcastMessage(MyTag, LyraGameplayAbilityDeathParam);

	TArray<TObjectPtr<UAnimMontage>>* MontageArrayToPickFrom = &DeathMontages;
	if (TriggerEventData && TriggerEventData->TargetTags.HasTagExact(LyraGameplayTags::Status_Downed))
	{
		MontageArrayToPickFrom = &DownedDeathMontages;
	}

	TArray<UAnimMontage*> CandidateMontages;
	for (const TObjectPtr<UAnimMontage>& Montage : *MontageArrayToPickFrom)
	{
		if (Montage)
		{
			CandidateMontages.Add(Montage.Get());
		}
	}

	UAnimMontage* MontageToPlay = nullptr;
	if (CandidateMontages.Num() > 0)
	{
		MontageToPlay = CandidateMontages[FMath::RandHelper(CandidateMontages.Num())];
	}
	ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo();
	if (!LyraCharacter)
	{
		return;
	}
	if (MontageToPlay)
	{
		LyraCharacter->StopAllMontage();

		DeathMontageTask = UNeonAbilityTask_PlayMontageWaitForEvent::PlayMontageAndWaitForEvent(
			this, FName(TEXT("DeathMontage")), MontageToPlay, FGameplayTagContainer());
		if (DeathMontageTask)
		{
			DeathMontageTask->ReadyForActivation();
		}
	}

	//更新持有武器时死亡次数
	if (UNeonShootWeaponInstance* ShootWeaponInstance = Cast<UNeonShootWeaponInstance>(LyraCharacter->GetMainHandActiveEquipmentInstance()))
	{
		ShootWeaponInstance->AddDeathTimes();
	}
	
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
}

void ULyraGameplayAbility_Death::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
                                            bool bReplicateEndAbility, bool bWasCancelled)
{
	check(ActorInfo);

	// Always try to finish the death when the ability ends in case the ability doesn't.
	// This won't do anything if the death hasn't been started.
	FinishDeath();

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void ULyraGameplayAbility_Death::StartDeath()
{
	if (ULyraHealthComponent* HealthComponent = ULyraHealthComponent::FindHealthComponent(GetAvatarActorFromActorInfo()))
	{
		if (HealthComponent->GetDeathState() == ELyraDeathState::NotDead)
		{
			HealthComponent->StartDeath();
		}
	}
}

void ULyraGameplayAbility_Death::FinishDeath()
{
	if (ULyraHealthComponent* HealthComponent = ULyraHealthComponent::FindHealthComponent(GetAvatarActorFromActorInfo()))
	{
		if (HealthComponent->GetDeathState() == ELyraDeathState::DeathStarted)
		{
			HealthComponent->FinishDeath();
		}
	}
}
