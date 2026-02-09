// Fill out your copyright notice in the Description page of Project Settings.


#include "UltimateSkillFunctionLibrary.h"
#include "UltimateTrain//NeonTrainBase.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"


UNeonUltimateLaunchPolicyBase* UUltimateSkillFunctionLibrary::GetLaunchPolicyInstanceByHandle(const FTrainLaunchPolicyInstanceHandle& InstanceHandle)
{
	if (InstanceHandle.HandleIsValid())
	{
		return InstanceHandle.GetInstanceItem()->GetInstance();
	}
	return nullptr;
}

bool UUltimateSkillFunctionLibrary::IsValidInstanceHandle(const FTrainLaunchPolicyInstanceHandle& InstanceHandle)
{
	return InstanceHandle.HandleIsValid();
}

bool UUltimateSkillFunctionLibrary::PreCanActiveAbilityByClass(AActor* TargetActor, TSubclassOf<UGameplayAbility> AbilityClass)
{
	if (ULyraAbilitySystemComponent* ASC= TargetActor->FindComponentByClass<ULyraAbilitySystemComponent>())
	{
		TArray<FGameplayAbilitySpec> Specs = ASC->GetActivatableAbilities();
		for (const FGameplayAbilitySpec& Spec : Specs)
		{
			if (Spec.Ability && Spec.Ability->GetClass() == AbilityClass)
			{
				return Spec.GetPrimaryInstance()->CanActivateAbility(Spec.Handle,&ASC->GetAbilityActorInfo(),nullptr,nullptr);
			}
		}
	}
	return false;
}
