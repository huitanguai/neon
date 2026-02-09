#include "NeonAIAbilityBase.h"

#include "BlueprintNodeHelpers.h"
#include "GameplayAbilitiesDeveloperSettings.h"
#include "LyraGameplayTags.h"
#include "AbilitySystem/Abilities/Tasks/NeonAbilityTask_PlayMontageWaitForEvent.h"
#include "AI/NeonAIBlueprintLibrary.h"
#include "AI/Behavior/NeonAIBehaviorSettings.h"
#include "AI/Character/NeonAIController.h"
#include "AI/Component/NeonAIAbilitySystemComponent.h"
#include "AI/Component/NeonAICharacterMovementComponent.h"
#include "AI/Component/NeonAIInteractionTargetComponent.h"
#include "AI/Condition/ConditionEvent/NeonAIConditionEventBase.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "ClassGenerator/ASClass.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "VisualLogger/VisualLogger.h"

UNeonAIAbilityBase::UNeonAIAbilityBase()
{
	bCheckTargetActor = false;
	bCheckTargetInteractionComponent = false;

	const UClass* StopedClass = UNeonAIAbilityBase::StaticClass();
	{
		static FName FuncName = FName(TEXT("K2_TargetCheckPass"));
		bHasBlueprintTargetCheck = BlueprintNodeHelpers::HasBlueprintFunction(FuncName, *this, *StopedClass);
	}
}

void UNeonAIAbilityBase::OnGiveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec)
{
	Super::OnGiveAbility(ActorInfo, Spec);
	
	FOnNeonAIConditionEventSucceed OnAIConditionEventSucceed;
	OnAIConditionEventSucceed.BindDynamic(this, &UNeonAIAbilityBase::OnConditionEventSucceed);
	
	for (TObjectPtr<UNeonAIConditionEventBase> ConditionEvent : AbilityTriggerConditionEvents)
	{
		if (IsValid(ConditionEvent.Get()))
		{
			AbilityTriggerConditionEventsObject.Add(UNeonAIConditionEventBase::CreateAIConditionEvent(
				GetOwningActorFromActorInfo(), 
				ConditionEvent,
				OnAIConditionEventSucceed));
		}
	}
}

void UNeonAIAbilityBase::OnRemoveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec)
{
	Super::OnRemoveAbility(ActorInfo, Spec);
	
	for (TObjectPtr<UNeonAIConditionEventBase> ConditionEvent : AbilityTriggerConditionEventsObject)
	{
		UNeonAIConditionEventBase::RemoveAIConditionEvent(ConditionEvent);
	}

	AbilityTriggerConditionEventsObject.Empty();
}

bool UNeonAIAbilityBase::CanActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                            const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags,
                                            const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	const AActor* AvatarActor = ActorInfo ? ActorInfo->AvatarActor.Get() : nullptr;
	if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
	{
		NEON_UE_LOG(this, LogNeonAI, Log, TEXT("%hs, %s, %s, failed from super"), __FUNCTION__, *GetNameSafe(AvatarActor), *GetNameSafe(this));
		return false;
	}
	TryUpdateRuntimeOverrideInfo(Handle, ActorInfo, true);
	
	if (const ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(AvatarActor))
	{
		if (!AICharacter->IsAlive())
		{
			if (OptionalRelevantTags) OptionalRelevantTags->AddTag(LyraGameplayTags::Ability_ActivateFail_IsDead);
			NEON_UE_LOG(this, LogNeonAI, Log, TEXT("%hs, %s, %s, failed from IsAlive"), __FUNCTION__, *GetNameSafe(AICharacter), *GetNameSafe(this));
			return false;
		}
	}

	// 技能优先级校验
	if (UNeonAIAbilitySystemComponent* AIAbilitySystem = Cast<UNeonAIAbilitySystemComponent>(ActorInfo->AbilitySystemComponent))
	{
		if (bCheckAbilityPriority && !AIAbilitySystem->CanActivateAbilityPriorityCheck(GetAssetTags()))
		{
			if (OptionalRelevantTags) OptionalRelevantTags->AddTag(NeonAIAbilityTags::Ability_ActivateFail_Priority);
			return false;
		}
	}

	if (!TargetCheckPass(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
	{
		if (OptionalRelevantTags) OptionalRelevantTags->AddTag(NeonAIAbilityTags::Ability_ActivateFail_TargetCheck);
		NEON_UE_LOG(this, LogNeonAI, Log, TEXT("%hs, %s, %s, failed from TargetCheckPass"), __FUNCTION__, *GetNameSafe(AvatarActor), *GetNameSafe(this));
		return false;
	}
	
	return true;
}

void UNeonAIAbilityBase::PreActivate(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	FOnGameplayAbilityEnded::FDelegate* OnGameplayAbilityEndedDelegate, const FGameplayEventData* TriggerEventData)
{
	Super::PreActivate(Handle, ActorInfo, ActivationInfo, OnGameplayAbilityEndedDelegate, TriggerEventData);
	TryUpdateRuntimeOverrideInfo(Handle, ActorInfo);
}

void UNeonAIAbilityBase::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                         const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
                                         const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	
	const AActor* AvatarActor = ActorInfo ? ActorInfo->AvatarActor.Get() : nullptr;
	NEON_UE_LOG(this, LogNeonAI, Log, TEXT("%hs, %s, %s, ActivateAbility"), __FUNCTION__, *GetNameSafe(AvatarActor), *GetNameSafe(this));
	bTestAbilityActivated = true;
	
	if (bPauseBrain)
	{
		PauseBrain();
	}

	if (bDisableMoveBlockDetection)
	{
		bHasDisabledMoveBlockDetection = TryDisableControllerMoveBlockDetection();
	}
	
	if (ShouldCheckTargetInteractionComponent())
	{
		if (UNeonAIInteractionTargetComponent* InteractionComp = GetTargetInteractionComponent())
		{
			InteractionComp->NotifyAbilityUsed(this);
		}
	}
	
	if (ANeonAICharacter* AICharacter = GetNeonAICharacter())
	{
		AICharacter->OnCharacterDeath.AddUniqueDynamic(this, &ThisClass::OnOwnerDead);	
	}
}

void UNeonAIAbilityBase::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	if (IsEndAbilityValid(Handle, ActorInfo))
	{
		const AActor* AvatarActor = ActorInfo ? ActorInfo->AvatarActor.Get() : nullptr;
		NEON_UE_LOG(this, LogNeonAI, Log, TEXT("%hs, %s, %s, EndAbility"), __FUNCTION__, *GetNameSafe(AvatarActor), *GetNameSafe(this));
		Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
		
		if (bHasPausedBrain)
		{
			ResumeBrain();
		}

		if (bDisableMoveBlockDetection && bHasDisabledMoveBlockDetection)
		{
			TryEnableControllerMoveBlockDetection();
			bHasDisabledMoveBlockDetection = false;
		}

		if (ShouldCheckTargetInteractionComponent())
		{
			if (UNeonAIInteractionTargetComponent* InteractionComp = GetTargetInteractionComponent())
			{
				bool bShouldIgnoreTokenCooldown = bActivateFailed && bReturnTokenImmediatelyWhenActivateFailed;
				InteractionComp->NotifyAbilityFinished(this, bShouldIgnoreTokenCooldown);
			}
		}

		if (ANeonAICharacter* AICharacter = GetNeonAICharacter())
		{
			AICharacter->OnCharacterDeath.RemoveDynamic(this, &ThisClass::OnOwnerDead);
		}

		bActivateFailed = false;
		bTestAbilityActivated = false;

		RuntimeOverrideInfo.Reset();
	}
}

bool UNeonAIAbilityBase::TargetCheckPass(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer*
                                         SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	if (bCheckTargetActor)
	{
		const AActor* TargetActor = GetTargetActor();
		if (!TargetActor)
		{
			return false;
		}
	}
	if (ShouldCheckTargetInteractionComponent())
	{
		if (const UNeonAIInteractionTargetComponent* InteractionComp = GetTargetInteractionComponent())
		{
			if (!InteractionComp->CanUseAbility(this))
			{
				return false;
			}
		}
		else
		{
			return false;
		}
	}

	if (bHasBlueprintTargetCheck)
	{
		FGameplayTagContainer K2FailTags;
		if (!K2_TargetCheckPass(*ActorInfo, Handle, K2FailTags))
		{
			if (OptionalRelevantTags)
			{
				const FGameplayTag& FailTag = GetDefault<UGameplayAbilitiesDeveloperSettings>()->ActivateFailCanActivateAbilityTag;
				if (FailTag.IsValid())
				{
					OptionalRelevantTags->AddTag(FailTag);
				}

				OptionalRelevantTags->AppendTags(K2FailTags);
			}
			return false;
		}
	}
	return true;
}

bool UNeonAIAbilityBase::PauseBrain(const FString& Reason) const
{
	if (UBrainComponent* BrainComponent = UE::NeonAI::GetBrainComponent(GetNeonAICharacter()))
	{
		if (BrainComponent->IsRunning())
		{
			bHasPausedBrain = true;
			BrainComponent->PauseLogic(Reason);
			NEON_UE_LOG(this, LogNeonAI, Log, TEXT("%hs, %s, %s, PauseBrain, Reason: %s"), __FUNCTION__, *GetNameSafe(this), *GetNameSafe(this), *Reason);
			return true;
		}
	}
	return false;
}

bool UNeonAIAbilityBase::ResumeBrain(const FString& Reason) const
{
	if (UBrainComponent* BrainComponent = UE::NeonAI::GetBrainComponent(GetNeonAICharacter()))
	{
		if (bHasPausedBrain)
		{
			if (ANeonAICharacter* AICharacter = GetNeonAICharacter())
			{
				if (!AICharacter->IsAlive())
				{
					NEON_UE_LOG(this, LogNeonAI, Log, TEXT("%hs, %s, %s, failed from IsAlive"), __FUNCTION__, *GetNameSafe(AICharacter), *GetNameSafe(this));
					return false;
				}
			}
			BrainComponent->ResumeLogic(Reason);
			bHasPausedBrain = false;
			NEON_UE_LOG(this, LogNeonAI, Log, TEXT("%hs, %s, %s, ResumeBrain, Reason: %s"), __FUNCTION__, *GetNameSafe(this), *GetNameSafe(this), *Reason);
			return true;
		}
	}
	return false;
}

void UNeonAIAbilityBase::OnOwnerDead(ACharacter* Character)
{
	if (IsActive())
	{
		K2_EndAbility();
#if ENABLE_VISUAL_LOG
		UE_VLOG(this, LogNeonAI, Log, TEXT("Character Dead, end ability %s"), *GetName());
#endif
	}
}

ANeonAICharacter* UNeonAIAbilityBase::GetNeonAICharacter() const
{
	const FGameplayAbilityActorInfo& ActorInfo = GetActorInfo();
	return Cast<ANeonAICharacter>(ActorInfo.AvatarActor.Get());
}

UNeonAICharacterMovementComponent* UNeonAIAbilityBase::GetNeonAICharacterMovementComponent() const
{
	if (const ANeonAICharacter* AICharacter = GetNeonAICharacter())
	{
		return Cast<UNeonAICharacterMovementComponent>(AICharacter->GetMovementComponent());
	}
	return nullptr;
}

ANeonAIController* UNeonAIAbilityBase::GetNeonAIController() const
{
	if (const ANeonAICharacter* AICharacter = GetNeonAICharacter())
	{
		return Cast<ANeonAIController>(AICharacter->GetController());
	}
	return nullptr;
}

const AActor* UNeonAIAbilityBase::GetTargetActor() const
{
	if (CurrentEventData.Target)
	{
		return CurrentEventData.Target;
	}
	if (const ANeonAICharacter* AICharacter = GetNeonAICharacter())
	{
		if (ANeonAIController* AIController = Cast<ANeonAIController>(AICharacter->GetController()))
		{
			if (UBlackboardComponent* BBComponent = AIController->GetBlackboardComponent())
			{
				if (UObject* TargetObject = BBComponent->GetValueAsObject(UNeonAIBehaviorSettings::Get()->TargetKeyName))
				{
					return Cast<AActor>(TargetObject);
				}
			}
		}
	}
	return nullptr;
}

UNeonAIInteractionTargetComponent* UNeonAIAbilityBase::GetTargetInteractionComponent() const
{
	if (const AActor* TargetActor = GetTargetActor())
	{
		return Cast<UNeonAIInteractionTargetComponent>(TargetActor->GetComponentByClass(UNeonAIInteractionTargetComponent::StaticClass()));
	}
	return nullptr;
}

void UNeonAIAbilityBase::TryUpdateRuntimeOverrideInfo(const FGameplayAbilitySpecHandle& Handle, const FGameplayAbilityActorInfo* ActorInfo, bool bForceUpdate) const
{
	if (bForceUpdate)
	{
		RuntimeOverrideInfo.Reset();
	}
	if (ActorInfo && !RuntimeOverrideInfo.IsSet())
	{
		if (UNeonAIAbilitySystemComponent* NeonASC = Cast<UNeonAIAbilitySystemComponent>(ActorInfo->AbilitySystemComponent))
		{
			if (NeonASC->HasAbilityRuntimeOverrideInfo(Handle))
			{
				RuntimeOverrideInfo = NeonASC->GetAbilityRuntimeOverrideInfo(Handle);
				NEON_UE_LOG(this, LogNeonAI, Log, TEXT("%s, %s, PreActivate, got RuntimeOverrideInfo %s"),
					*GetNameSafe(ActorInfo->AvatarActor.Get()), *GetNameSafe(this), *RuntimeOverrideInfo->ToString());
			}
		}
	}
}

const FNeonUnifiedDamageConfig& UNeonAIAbilityBase::GetDamageConfig() const
{
	return RuntimeOverrideInfo.IsSet() && RuntimeOverrideInfo.GetValue().IsValidOverrideDamageConfig() ?
		RuntimeOverrideInfo.GetValue().DamageConfig : CommonDamageConfig;
}

bool UNeonAIAbilityBase::ShouldCheckTargetInteractionComponent() const
{
	if (!bCheckTargetActor)
	{
		return false;
	}
	
	bool bShouldCheckTargetInteractionComponent = RuntimeOverrideInfo.IsSet() ?
				RuntimeOverrideInfo.GetValue().bCheckTargetInteractionComponent : bCheckTargetInteractionComponent;
	return bShouldCheckTargetInteractionComponent;
}

bool UNeonAIAbilityBase::TryDisableControllerMoveBlockDetection()
{
	if (ANeonAIController* AIController = GetNeonAIController())
	{
		if (AIController->IsMoveBlockDetectionActive())
		{
			AIController->SetMoveBlockDetection(false);
			return true;
		}
	}
	return false;
}

bool UNeonAIAbilityBase::TryEnableControllerMoveBlockDetection()
{
	if (ANeonAIController* AIController = GetNeonAIController())
	{
		if (!AIController->IsMoveBlockDetectionActive())
		{
			AIController->SetMoveBlockDetection(true);
			return true;
		}
	}
	return false;
}

void UNeonAIAbilityBase::OnConditionEventSucceed_Implementation(FNeonAIConditionEventSucceedInfo Info)
{
	// 条件触发，激活自己GA
	if (ULyraAbilitySystemComponent* LyraASC = GetLyraAbilitySystemComponentFromActorInfo())
	{
		LyraASC->TryActivateAbilitySpec(GetCurrentAbilitySpecHandle());
	}
}


// ------------------------------------------
