#include "NeonAIAbility_PerformanceByChoose.h"
#include "AbilitySystem/Abilities/Tasks/NeonAbilityTask_PlayMontageWaitForEvent.h"
#include "Chooser.h"
#include "ChooserFunctionLibrary.h"
#include "Animation/AnimMontage.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "AbilitySystemComponent.h"
#include "VisualLogger/VisualLogger.h"
#include "AI/Character/NeonAICharacter.h"
#include "Tools/NeonLogSetting.h"

void UNeonAIAbility_PerformanceByChoose::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                                         const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
                                                         const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	UAnimMontage* PerformanceAnim = GetPerformanceAnimMontageByChooser();
	if (!PerformanceAnim)
	{
		K2_EndAbility();
		return;
	}

	PlayPerformanceAnim(PerformanceAnim);
}

void UNeonAIAbility_PerformanceByChoose::EndAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility, bool bWasCancelled)
{
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

UAnimMontage* UNeonAIAbility_PerformanceByChoose::GetPerformanceAnimMontageByChooser()
{
	// Load ChooserTable if it's a soft reference
	UChooserTable* ChooserTable = PerformanceChooseTable.LoadSynchronous();

	// Check if ChooserTable is valid
	if (ChooserTable == nullptr)
	{
		AActor* AvatarActor = GetAvatarActorFromActorInfo();
		UE_VLOG_UELOG(AvatarActor, LogNeonAIPerformance, Warning, TEXT("[Performance CHT] PerformanceChooseTable is null"));
		return nullptr;
	}

	// Get avatar actor
	AActor* AvatarActor = GetAvatarActorFromActorInfo();
	if (!AvatarActor)
	{
		UE_VLOG_UELOG(this, LogNeonAIPerformance, Warning, TEXT("[Performance CHT] AvatarActor is null"));
		return nullptr;
	}

	// Create filter parameters
	FPerformanceAnimChooserFilterParameters FilterParams;
	FilterParams.Owner = AvatarActor;

	// Fill AI state tags from ability system component
	if (UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo())
	{
		ASC->GetOwnedGameplayTags(FilterParams.AIStateTags);
	}

	// Get injured state from NeonAICharacter
	if (ANeonAICharacter* NeonAICharacter = Cast<ANeonAICharacter>(AvatarActor))
	{
		FilterParams.bIsInjured = NeonAICharacter->IsInjured();
		FilterParams.InjuredFlags = NeonAICharacter->GetInjuredFlags();
	}

	// Get is in air state
	if (ACharacter* Character = Cast<ACharacter>(AvatarActor))
	{
		if (UCharacterMovementComponent* MovementComp = Character->GetCharacterMovement())
		{
			FilterParams.bIsInAir = MovementComp->IsFalling();
		}
	}

	// Create Chooser evaluation context
	FChooserEvaluationContext EvaluationContext;
	EvaluationContext.AddStructParam(FilterParams);

	// Add Owner object param if available (for Rewind support)
	if (FilterParams.Owner)
	{
		EvaluationContext.AddObjectParam(FilterParams.Owner);
	}

	// Evaluate ChooserTable - returns AnimMontage
	UObject* Result = nullptr;
	UChooserTable::EvaluateChooser(EvaluationContext, ChooserTable,
		FObjectChooserBase::FObjectChooserIteratorCallback::CreateLambda([&Result](UObject* InResult)
		{
			if (InResult && InResult->IsA(UAnimMontage::StaticClass()))
			{
				Result = InResult;
				return FObjectChooserBase::EIteratorStatus::Stop;
			}
			return FObjectChooserBase::EIteratorStatus::Continue;
		}));

	UAnimMontage* SelectedMontage = Cast<UAnimMontage>(Result);
	if (SelectedMontage)
	{
		UE_VLOG_UELOG(AvatarActor, LogNeonAIPerformance, Log, TEXT("[Performance CHT] Selected AnimMontage: %s"), *SelectedMontage->GetName());
	}
	else
	{
		UE_VLOG_UELOG(AvatarActor, LogNeonAIPerformance, Warning, TEXT("[Performance CHT] No valid AnimMontage selected"));
	}

	return SelectedMontage;
}

void UNeonAIAbility_PerformanceByChoose::PlayPerformanceAnim(UAnimMontage* Montage)
{
	MontageTask = UNeonAbilityTask_PlayMontageWaitForEvent::PlayMontageAndWaitForEvent(
		this,
		"PerformanceAnim",
		Montage,
		FGameplayTagContainer()
	);
	
	if (MontageTask)
	{
		MontageTask->OnCompleted.AddUniqueDynamic(this, &ThisClass::OnAnimMontageTaskCompleted);
		MontageTask->OnBlendOut.AddUniqueDynamic(this, &ThisClass::OnAnimMontageTaskCompleted);
		MontageTask->OnCancelled.AddUniqueDynamic(this, &ThisClass::OnAnimMontageTaskCompleted);
		MontageTask->OnInterrupted.AddUniqueDynamic(this, &ThisClass::OnAnimMontageTaskCompleted);
		MontageTask->ReadyForActivation();
	}
	else
	{
		MarkActivateFailed();
		K2_EndAbility();
	}
}

void UNeonAIAbility_PerformanceByChoose::OnAnimMontageTaskCompleted(FGameplayTag EventTag, FGameplayEventData EventData)
{
	K2_EndAbility();
}
