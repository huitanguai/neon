// Copyright Epic Games, Inc. All Rights Reserved.

#include "NeonGameplayAbility_HitReact_Light.h"
#include "AbilitySystemComponent.h"
#include "TimerManager.h"
#include "AbilitySystem/Abilities/Tasks/NeonAbilityTask_ApplyRootMotionConstantForce.h"
#include "AbilitySystem/Abilities/Tasks/NeonAbilityTask_PlayMontageWaitForEvent.h"
#include "GameFramework/Character.h"
#include "Character/CharacterComponent/NeonHeroHitComponent.h"
#include "Engine/World.h"
#include "Chooser.h"
#include "Character/LyraCharacter.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"

UNeonGameplayAbility_HitReact_Light::UNeonGameplayAbility_HitReact_Light(): CacheHitType()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
	IsTickOnBegin = true;
	IsTickEveryFrame = true;
}

void UNeonGameplayAbility_HitReact_Light::ApplyRootMotionSource(const FNeonGameplayAbilityTargetData_HitReaction* HitReactionData, const UNeonHitDataAsset* HitConfig,
                                                                const UCurveFloat* DisplacementCurve,
                                                                const UCurveFloat* DurationCurve, bool& bMoving, const FGameplayTagContainer& OwnerTags)
{
	bool bHasTriggerTag = false;
	if (!HitConfig->DisplacementTriggerTags.IsEmpty())
	{
		bHasTriggerTag = HitReactionData->DamageTags.HasAny(HitConfig->DisplacementTriggerTags);
	}
	bMoving = CacheCharacter->GetVelocity().Size2D() > 10.f;
	const bool bIgnoredByOwnerTag = OwnerTags.HasAny(IgnoreDisplacementOwnerTags);
	if (bHasTriggerTag && !bIgnoredByOwnerTag)
	{
		// 使用ApplyRootMotionConstantForce进行推力处理
		FVector ForceDir = HitReactionData->HitWorldDirection.GetSafeNormal2D();
		float ForceStrength = DisplacementCurve->GetFloatValue(HitReactionData->Damage);
		float ForceDuration = DurationCurve->GetFloatValue(HitReactionData->Damage);
		bool bIsAdditive = true;
		UCurveFloat* StrengthOverTime = nullptr;
		ERootMotionFinishVelocityMode FinishVelocityMode = ERootMotionFinishVelocityMode::MaintainLastRootMotionVelocity;
		FVector SetVelocityOnFinish(0, 0, 0);
		float ClampVelocityOnFinish = 0.f;
		bool bEnableGravity = false;

		auto RootMotionTask = UNeonAbilityTask_ApplyRootMotionConstantForce::NeonApplyRootMotionConstantForce(
			this,
			NAME_None,
			ForceDir,
			ForceStrength,
			ForceDuration,
			bIsAdditive,
			StrengthOverTime,
			FinishVelocityMode,
			SetVelocityOnFinish,
			ClampVelocityOnFinish,
			bEnableGravity);

		if (RootMotionTask)
		{
			RootMotionTask->ReadyForActivation();
		}
	}
}

void UNeonGameplayAbility_HitReact_Light::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                                          const FGameplayAbilityActorInfo* ActorInfo,
                                                          const FGameplayAbilityActivationInfo ActivationInfo,
                                                          const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	if (!TriggerEventData)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	const FNeonGameplayAbilityTargetData_HitReaction* HitReactionData = nullptr;
	if (TriggerEventData->TargetData.IsValid(0))
	{
		HitReactionData = static_cast<const FNeonGameplayAbilityTargetData_HitReaction*>(TriggerEventData->TargetData.Get(0));
	}

	if (!HitReactionData)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	CacheCharacter = Cast<ALyraCharacter>(ActorInfo->AvatarActor.Get());
	UNeonHeroHitComponent* HitComponent = CacheCharacter.IsValid() ? CacheCharacter->FindComponentByClass<UNeonHeroHitComponent>() : nullptr;
	auto HitConfig = HitComponent->GetHitConfig();
	if (!HitComponent || !HitConfig)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}
	bIsPlaying = false;

	auto DisplacementCurve = HitComponent->GetHitConfig()->DamageToDisplacementCurve.LoadSynchronous();
	auto DurationCurve = HitComponent->GetHitConfig()->DamageToDisplacementDurationCurve.LoadSynchronous();
	if (!DisplacementCurve || !DurationCurve)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	bool bMoving;
	FGameplayTagContainer OwnedTags;
	if (ActorInfo && ActorInfo->AbilitySystemComponent.IsValid())
	{
		OwnedTags = ActorInfo->AbilitySystemComponent->GetOwnedGameplayTags();
	}
	ApplyRootMotionSource(HitReactionData, HitConfig, DisplacementCurve, DurationCurve, bMoving, OwnedTags);

	FNeonHitFilter HitFilter;
	HitFilter.HitType = bMoving ? EHeroHitType::Moving : EHeroHitType::InPlace;
	CacheHitType = HitFilter.HitType;
	HitFilter.HitDirection = HitReactionData->HitDirection;
	HitFilter.DamageTag = HitReactionData->DamageTags;

	if (ActorInfo && ActorInfo->AbilitySystemComponent.IsValid())
	{
		HitFilter.OwnerTag = ActorInfo->AbilitySystemComponent->GetOwnedGameplayTags();
	}

	FNeonHitOutputFilter OutFilter;

	HitComponent->CurrentCooldownEndTime = GetWorld()->GetTimeSeconds() + OutFilter.Cooldown;

	UAnimMontage* HitMontage = UNeonBlueprintFunctionLibrary::EvaluateFromHitFilterGeneric<FNeonHitFilter, FNeonHitOutputFilter, UAnimMontage>(
		HitConfig->AnimationChooser.LoadSynchronous(), HitFilter, OutFilter);

	if (!HitMontage)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	CacheTask = UNeonAbilityTask_PlayMontageWaitForEvent::PlayMontageAndWaitForEvent(
		this,
		NAME_None,
		HitMontage,
		FGameplayTagContainer(),
		1.0f
	);
	
	if (CacheTask.IsValid())
	{
		CacheTask->Activate();
		bIsPlaying = true;
	}
	
	float EndTimer = OutFilter.Percentage == 0.f ? 1.f : OutFilter.Percentage;
	GetWorld()->GetTimerManager().SetTimer(
		TimerHandle,
		this,
		&UNeonGameplayAbility_HitReact_Light::OnTimerExpired,
		HitMontage->GetPlayLength() * EndTimer,
		false
	);
}

void UNeonGameplayAbility_HitReact_Light::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
                                                     bool bReplicateEndAbility, bool bWasCancelled)
{
	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(TimerHandle);
	}
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

bool UNeonGameplayAbility_HitReact_Light::OnTick(float DeltaTime)
{
	if (CacheHitType != EHeroHitType::InPlace || !CacheCharacter.IsValid() || !CacheTask.IsValid())
	{
		return true;
	}

	if (bIsPlaying)
	{
		if (CacheCharacter->GetLastInputMove().Size() > 0.1f)
		{
			bIsPlaying = false;
			// ReSharper disable once CppExpressionWithoutSideEffects
			CacheTask->StopPlayingMontage();
			K2_EndAbility();
		}
	}

	return Super::OnTick(DeltaTime);
}

void UNeonGameplayAbility_HitReact_Light::OnTimerExpired()
{
	K2_EndAbility();
}
