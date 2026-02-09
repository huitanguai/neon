// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonSkillGABase_TargetMarking.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystem/Abilities/Tasks/NeonAbilityTask_WaitTargetData_MultiMarkEmit.h"
#include "Tools/NeonLogSetting.h"

UNeonSkillGABase_TargetMarking::UNeonSkillGABase_TargetMarking(const FObjectInitializer& Initializer)
{
	ActivationPolicy = ELyraAbilityActivationPolicy::OnInputTriggered;
}

void UNeonSkillGABase_TargetMarking::InputPressed(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo)
{
	// 主控客户端Confirm标点
	if (IsLocallyControlled() && AutoTriggerConfirmWhenInputPressed)
	{
		UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo_Ensured();
		ASC->TargetConfirm();
	}
	
	Super::InputPressed(Handle, ActorInfo, ActivationInfo);
}

void UNeonSkillGABase_TargetMarking::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (!WaitTargetDataTask)
	{
		WaitTargetDataTask = UNeonAbilityTask_WaitTargetData_MultiMarkEmit::WaitMultiTargetData(
			this,
			NAME_None,
			TargetActorClass,
			MaxTargetCount
		);
		
		WaitTargetDataTask->ValidData.AddDynamic(this, &ThisClass::OnMarkTargetDataValid);
		WaitTargetDataTask->Cancelled.AddDynamic(this, &ThisClass::OnMarkTargetDataCancelled);
		WaitTargetDataTask->CompletedWithData.AddDynamic(this, &ThisClass::OnMarkTargetDataCompleted);
		
		AGameplayAbilityTargetActor* SpawnActor = nullptr;
		WaitTargetDataTask->BeginSpawningActor(this, TargetActorClass, SpawnActor);
		if (SpawnActor)
		{
			SpawnActor->ReticleClass = ReticleActorClass;
		}
		
		WaitTargetDataTask->FinishSpawningActor(this, SpawnActor);
		TargetActorInstance = SpawnActor;
		WaitTargetDataTask->ReadyForActivation();
	}
	
	// 主控客户端Confirm标点
	if (IsLocallyControlled() && AutoMarkOnceWhenActive)
	{
		UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo_Ensured();
		ASC->TargetConfirm();
	}
	
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
}

void UNeonSkillGABase_TargetMarking::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	if (bWasCancelled)
	{
		// 标记被打断时, 不执行CommitAbility
		ULyraGameplayAbility::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
	}
	else
	{
		Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
	}
}

void UNeonSkillGABase_TargetMarking::OnMarkTargetDataCancelled(const FGameplayAbilityTargetDataHandle& Data)
{
	NEON_UE_LOG(this, LogNeonAbilitySystem, Warning, TEXT("Mark Target Data was cancelled in %hs"), __FUNCTION__);
	CancelAbility(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(), GetCurrentActivationInfo(), true);
}

