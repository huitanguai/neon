// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonGameplayAbility_LevelTrap.h"
#include "Character/LyraCharacter.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "Engine/World.h"
#include "Components/SkeletalMeshComponent.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "Character/LyraCharacterMovementComponent.h"
#include "AbilitySystem/TargetData/NeonGameplayAbilityTargetData_3CSkill.h"
#include "PostProcess/CameraPostProcess/NeonCameraPostProcessMgrComponent.h"

// UE_DISABLE_OPTIMIZATION_SHIP


bool UNeonGameplayAbility_LevelTrap::CanActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                                     const FGameplayAbilityActorInfo* ActorInfo,
                                                     const FGameplayTagContainer* SourceTags,
                                                     const FGameplayTagContainer* TargetTags,
                                                     FGameplayTagContainer* OptionalRelevantTags) const
{
	if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
	{
		return false;
	}

	return true;
}

bool UNeonGameplayAbility_LevelTrap::ShouldAbilityRespondToEvent(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayEventData* TriggerEventData) const
{
	if (nullptr == TriggerEventData)
	{
		return false;
	}

	if (!TriggerEventData->TargetData.IsValid(0))
	{
		return false;
	}

	return Super::ShouldAbilityRespondToEvent(ActorInfo, TriggerEventData);
}

void UNeonGameplayAbility_LevelTrap::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(ActorInfo->AvatarActor.Get());
	if (nullptr == LyraCharacter)
	{
		return;
	}

	ULyraCharacterMovementComponent* LyraCharacterMovementComponent = Cast<ULyraCharacterMovementComponent>(LyraCharacter->GetCharacterMovement());
	if (nullptr == LyraCharacterMovementComponent)
	{
		return;

	}
	ULyraAbilitySystemComponent* LyraAbilitySystemComponent = GetLyraAbilitySystemComponentFromActorInfo();
	if (nullptr == LyraAbilitySystemComponent)
	{
		return;
	}

	const FNeonGameplayAbilityTargetData_LevelTrap* LevelTrapData = static_cast<const FNeonGameplayAbilityTargetData_LevelTrap*>(TriggerEventData->TargetData.Get(0));

	// 进入场景, 修改劫色移动速度
	LyraCharacterMovementComponent->SetTargetAbsoluteSpeed(LevelTrapData->LevelTrapInfo.Speed);

	// if (LevelTrapData->LevelTrapInfo.isBreakSprint)
	{
		// 中断冲刺
		// LyraCharacter->TryEndSprint();

		if (LevelTrapData->LevelTrapInfo.Locomotion_Environment_Tags.IsValid())
		{
			LyraAbilitySystemComponent->AddLooseGameplayTags(LevelTrapData->LevelTrapInfo.Locomotion_Environment_Tags);
		}

		// 场景锁冲刺
		LyraAbilitySystemComponent->AddLooseGameplayTag(UNeonGameplayGlobalGameSetting::GetStatusTagSceneInteractionBlockSprint(), 1, EGameplayTagReplicationState::TagAndCountToAll);
	}

	// 客户端后处理
	if (nullptr != GetWorld() && GetWorld()->GetNetMode() != NM_DedicatedServer)
	{
		if (UNeonCameraPostProcessMgrComponent* CameraPostProcessMgr = UNeonCameraPostProcessMgrComponent::FindNeonCameraPostProcessMgrComponent(LyraCharacter))
		{
			const TArray<FGameplayTag>& GameplayTags = LevelTrapData->LevelTrapInfo.CameraPostProcess_Tags.GetGameplayTagArray();
			for (const FGameplayTag& GameplayTag : GameplayTags)
			{
				CameraPostProcessMgr->StartCameraPostProcessByTag(GameplayTag);
			}
		}
	}
}


void UNeonGameplayAbility_LevelTrap::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility,
	bool bWasCancelled)
{
	const FNeonGameplayAbilityTargetData_LevelTrap* LevelTrapData = static_cast<const FNeonGameplayAbilityTargetData_LevelTrap*>(CurrentEventData.TargetData.Get(0));
	ULyraAbilitySystemComponent* LyraAbilitySystemComponent = GetLyraAbilitySystemComponentFromActorInfo();
	if (nullptr != LyraAbilitySystemComponent)
	{
		const TArray<FGameplayTag>& GameplayTags = LevelTrapData->LevelTrapInfo.Locomotion_Environment_Tags.GetGameplayTagArray();

		for (const FGameplayTag& GameplayTag : GameplayTags)
		{
			LyraAbilitySystemComponent->SetLooseGameplayTagCount(GameplayTag, 0);
		}
	}

	// 客户端后处理
	if (nullptr != GetWorld() && GetWorld()->GetNetMode() != NM_DedicatedServer)
	{
		if (UNeonCameraPostProcessMgrComponent* CameraPostProcessMgr = UNeonCameraPostProcessMgrComponent::FindNeonCameraPostProcessMgrComponent(ActorInfo->AvatarActor.Get()))
		{
			const TArray<FGameplayTag>& GameplayTags = LevelTrapData->LevelTrapInfo.CameraPostProcess_Tags.GetGameplayTagArray();
			for (const FGameplayTag& GameplayTag : GameplayTags)
			{
				CameraPostProcessMgr->EndCameraPostProcessByTag(GameplayTag);
			}
		}
	}

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);


	ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(ActorInfo->AvatarActor.Get());
	if (nullptr == LyraCharacter)
	{
		return;
	}

	ULyraCharacterMovementComponent* LyraCharacterMovementComponent = Cast<ULyraCharacterMovementComponent>(LyraCharacter->GetCharacterMovement());
	if (nullptr == LyraCharacterMovementComponent)
	{
		return;
	}

	// 离开场景, 删除在场景里的标志
	LyraAbilitySystemComponent->SetLooseGameplayTagCount(UNeonGameplayGlobalGameSetting::GetStatusTagInLevelTrap(), 0);

	LyraAbilitySystemComponent->SetLooseGameplayTagCount(UNeonGameplayGlobalGameSetting::GetStatusTagSceneInteractionBlockSprint(), 0);

	LyraCharacterMovementComponent->SetSpeedScale(1.f);
}

// UE_ENABLE_OPTIMIZATION_SHIP