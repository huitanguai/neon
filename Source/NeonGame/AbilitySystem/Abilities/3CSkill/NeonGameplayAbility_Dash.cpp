#include "NeonGameplayAbility_Dash.h"

#include "AbilitySystem/Abilities/Tasks/NeonAbilityTask_PlayMontageWaitForEvent.h"
#include "AbilitySystem/TargetData/NeonGameplayAbilityTargetData_Dash.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "Character/LyraCharacter.h"
#include "GameplayTagContainer.h"
#include "RootMotion/VMM_Library.h"
#include "Kismet/KismetMathLibrary.h"
#include "Character/LyraCharacterMovementComponent.h"
#include "Curves/CurveFloat.h"
#include "Character/LyraHealthComponent.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(NeonGameplayAbility_Dash)


UNeonGameplayAbility_Dash::UNeonGameplayAbility_Dash(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
}

bool UNeonGameplayAbility_Dash::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	if (nullptr == DashFwdMontage || nullptr == DashBwdMontage || nullptr == DashLeftMontage || nullptr == DashRightMontage || nullptr == VTCurve)
	{
		return false;
	}

	if (!ActorInfo || !ActorInfo->AvatarActor.IsValid())
	{
		return false;
	}

	const ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(ActorInfo->AvatarActor.Get());
	if (!LyraCharacter)
	{
		return false;
	}

	ULyraHealthComponent* HealthComponent = ULyraHealthComponent::FindHealthComponent(LyraCharacter);
	if (!HealthComponent)
	{
		return false;
	}

	if (HealthComponent->GetEnergy() < CostEnergy)
	{
		return false;
	}

	// HealthSet

	if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
	{
		return false;
	}
	
	return true;
}

bool UNeonGameplayAbility_Dash::ShouldAbilityRespondToEvent(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayEventData* TriggerEventData) const
{
	if (nullptr == TriggerEventData)
	{
		return false;
	}

	if (!TriggerEventData->TargetData.IsValid(0))
	{
		return false;
	}

	const FNeonGameplayAbilityTargetData_Dash* DashData = static_cast<const FNeonGameplayAbilityTargetData_Dash*>(TriggerEventData->TargetData.Get(0));
	if (nullptr == DashData->AnimMontage)
	{
		return false;
	}

	if (UKismetMathLibrary::Vector_IsNearlyZero(DashData->Direction))
	{
		return false;
	}

	return Super::ShouldAbilityRespondToEvent(ActorInfo, TriggerEventData);
}

void UNeonGameplayAbility_Dash::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	do
	{
		if (!ActorInfo->AvatarActor.IsValid())
		{
			break;
		}

		if (nullptr == TriggerEventData)
		{
			break;
		}

		if (!TriggerEventData->TargetData.IsValid(0))
		{
			break;
		}

		ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(ActorInfo->AvatarActor.Get());
		if (nullptr == LyraCharacter)
		{
			break;
		}

		ULyraCharacterMovementComponent* LyraCharacterMovementComponent = Cast<ULyraCharacterMovementComponent>(LyraCharacter->GetCharacterMovement());
		if (nullptr == LyraCharacterMovementComponent)
		{
			break;
		}

		const FNeonGameplayAbilityTargetData_Dash* DashData = static_cast<const FNeonGameplayAbilityTargetData_Dash*>(TriggerEventData->TargetData.Get(0));
		if (nullptr == DashData->AnimMontage)
		{
			break;
		}

		if (UKismetMathLibrary::Vector_IsNearlyZero(DashData->Direction))
		{
			break;
		}

		if (!K2_CommitAbility())
		{
			break;
		}

		ULyraHealthComponent* HealthComponent = ULyraHealthComponent::FindHealthComponent(LyraCharacter);
		if (!HealthComponent)
		{
			break;
		}

		if (LyraCharacter->GetLocalRole() == ROLE_Authority)
		{
			HealthComponent->AddEnergy(-CostEnergy);
		}
		
		FMontageBlendSettings MontageBlendSettings;
		LyraCharacter->StopMontagesBySlotName(CancelAnimationTag, MontageBlendSettings);

		FGameplayTagContainer EventTags;

		UNeonAbilityTask_PlayMontageWaitForEvent* AbilityTask_PlayMontageAndWait = UNeonAbilityTask_PlayMontageWaitForEvent::PlayMontageAndWaitForEvent(this, FName(TEXT("CharacterDash")), DashData->AnimMontage, EventTags, MontagePlayRate);
		TaskObject1 = AbilityTask_PlayMontageAndWait;
		AbilityTask_PlayMontageAndWait->OnCompleted.AddDynamic(this, &UNeonGameplayAbility_Dash::OnMontageBlendOut);
		AbilityTask_PlayMontageAndWait->OnBlendOut.AddDynamic(this, &UNeonGameplayAbility_Dash::OnMontageBlendOut);
		AbilityTask_PlayMontageAndWait->OnCancelled.AddDynamic(this, &UNeonGameplayAbility_Dash::OnMontageBlendOut);
		AbilityTask_PlayMontageAndWait->OnInterrupted.AddDynamic(this, &UNeonGameplayAbility_Dash::OnMontageBlendOut);
		AbilityTask_PlayMontageAndWait->Activate();

		Direction = DashData->Direction;
		Direction.Normalize();
		
		CurrentRunTime = 0.f;
		IsTickOnBegin = true;
		IsTickEveryFrame = true;
		float Speed = VTCurve->GetFloatValue(0);
		LyraCharacterMovementComponent->DashMaxSpeed = Speed;
		if (LyraCharacter->IsLocallyControlled())
		{
			float theAxisValue = Speed;
			FVector InputVector = Direction * theAxisValue;
			LyraCharacterMovementComponent->AddInputVector(InputVector, true);
		}
		
		Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

		return;
	} while (0);
	

	K2_EndAbility();
}

void UNeonGameplayAbility_Dash::OnMontageBlendOut(FGameplayTag EventTag, FGameplayEventData EventData)
{
	K2_EndAbility();
}

bool UNeonGameplayAbility_Dash::OnTick(float DeltaTime)
{
	CurrentRunTime += DeltaTime;

	if (CurrentRunTime >= AbilityDuration)
	{
		K2_EndAbility();
		return true;
	}

	
	ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo();
	if (nullptr == LyraCharacter)
	{
		return false;
	}

	ULyraCharacterMovementComponent* LyraCharacterMovementComponent = Cast<ULyraCharacterMovementComponent>(LyraCharacter->GetCharacterMovement());
	if (nullptr == LyraCharacterMovementComponent)
	{
		return false;
	}

	float Speed = VTCurve->GetFloatValue(CurrentRunTime / AbilityDuration);
	// LyraCharacterMovementComponent->Velocity = Direction * Speed;
	LyraCharacterMovementComponent->DashMaxSpeed = Speed;
	if (LyraCharacter->IsLocallyControlled())
	{
		float theAxisValue = Speed;
		FVector InputVector = Direction * theAxisValue;
		LyraCharacterMovementComponent->AddInputVector(InputVector, true);
	}

	return true;
}

void UNeonGameplayAbility_Dash::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	MontageStop();

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);

	ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo();
	if (nullptr != LyraCharacter)
	{
		ULyraCharacterMovementComponent* LyraCharacterMovementComponent = Cast<ULyraCharacterMovementComponent>(LyraCharacter->GetCharacterMovement());
		if (nullptr != LyraCharacterMovementComponent)
		{
			float Speed = VTCurve->GetFloatValue(1.0);
			LyraCharacterMovementComponent->DashMaxSpeed = Speed;
			if (LyraCharacter->IsLocallyControlled())
			{
				float theAxisValue = Speed;
				FVector InputVector = Direction * theAxisValue;
				LyraCharacterMovementComponent->AddInputVector(InputVector, true);
			}

			LyraCharacterMovementComponent->ResponseMovementDirectionChanged();
		}
	}

	CurrentRunTime = 0.f;
	Direction = FVector::ZeroVector;
}

bool UNeonGameplayAbility_Dash::SelectDirectionalMontage(FVector InFacingDirection, FVector InMovementDirection, UAnimMontage*& OutAnimMontage, bool& bOutBiasForwardMovement)
{
	FRotator DeltaRotator = UKismetMathLibrary::NormalizedDeltaRotator(UKismetMathLibrary::Conv_VectorToRotator(InMovementDirection), UKismetMathLibrary::Conv_VectorToRotator(InFacingDirection));
	float Yaw = FMath::Abs(DeltaRotator.Yaw);

	if (Yaw < 45.f)
	{
		bOutBiasForwardMovement = true;
		OutAnimMontage = DashFwdMontage;
		return true;
	}
	else if (Yaw > 135.f)
	{
		bOutBiasForwardMovement = false;
		OutAnimMontage = DashBwdMontage;
		return true;
	}
	else
	{
		bOutBiasForwardMovement = false;
		if (DeltaRotator.Yaw < 0.f)
		{
			OutAnimMontage = DashLeftMontage;
		}
		else
		{
			OutAnimMontage = DashRightMontage;
		}
	}
	return true;
}


