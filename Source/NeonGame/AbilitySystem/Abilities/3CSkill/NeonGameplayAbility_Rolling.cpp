// Copyright Epic Games, Inc. All Rights Reserved.

#include "NeonGameplayAbility_Rolling.h"

#include "AbilitySystem/Abilities/Tasks/NeonAbilityTask_PlayMontageWaitForEvent.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "Character/LyraCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameplayTagContainer.h"
#include "TimerManager.h"
#include "Base/Components/NeonCharacterMovementComponentBase.h"
#include "Tools/NeonLogSetting.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(NeonGameplayAbility_Rolling)


UNeonGameplayAbility_Rolling::UNeonGameplayAbility_Rolling(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
}

void UNeonGameplayAbility_Rolling::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(ActorInfo->AvatarActor.Get());
	if (nullptr == LyraCharacter)
	{
		K2_EndAbility();
		return;
	}

	if (!(LyraCharacter->GetLocalRole() == ROLE_Authority ||
		LyraCharacter->GetLocalRole() == ROLE_AutonomousProxy))
	{
		K2_EndAbility();
		return;
	}
	
	UCapsuleComponent* CapsuleComponent = LyraCharacter->GetCapsuleComponent();
	if (nullptr == CapsuleComponent)
	{
		K2_EndAbility();
		return;
	}
	USkeletalMeshComponent* SkeletalMeshComponent = LyraCharacter->GetMesh();
	if (nullptr == SkeletalMeshComponent)
	{
		K2_EndAbility();
		return;	
	}

	LyraCharacter->GetNeonCharacterState().SetState(ENeonCharacterState::Rolling, true);
	LyraCharacter->StopAllMontagesByGroupNameAndMontage(FName(TEXT("Locomotion")), RollMontage);
	LyraCharacter->StopAllMontagesByGroupNameAndMontage(FName(TEXT("UpperBody")), RollMontage);
	// LyraCharacter->StopAllMontage(0.f);

	// InitCharacterCapsuleHalfHeight =  CapsuleComponent->GetScaledCapsuleHalfHeight();
	// InitCharacterCapsuleRadius = CapsuleComponent->GetScaledCapsuleRadius();
	// InitCharacterMeshRelativeLocation = SkeletalMeshComponent->GetRelativeLocation();

	FGameplayTagContainer EventTags;
	CapsuleComponent->SetCapsuleSize(LyraCharacter->RollCharacterCapsuleRadius, LyraCharacter->RollCharacterCapsuleHalfHeight);
	FVector SkeletalMeshRelativeLocation = SkeletalMeshComponent->GetRelativeLocation();
	SkeletalMeshRelativeLocation.Z = LyraCharacter->RollCharacterMeshOffset1P;
	SkeletalMeshComponent->SetRelativeLocation(SkeletalMeshRelativeLocation);
	if (LyraCharacter->GetLocalRole() == ROLE_Authority)
	{
    	K2_CommitAbilityCost(false);
    }

	UNeonAbilityTask_PlayMontageWaitForEvent* AbilityTask_PlayMontageAndWait = UNeonAbilityTask_PlayMontageWaitForEvent::PlayMontageAndWaitForEvent(this, FName(TEXT("CharacterRolling")), RollMontage, EventTags, RollMontagePlayRate);
	TaskObject = AbilityTask_PlayMontageAndWait;
	AbilityTask_PlayMontageAndWait->OnCompleted.AddDynamic(this, &UNeonGameplayAbility_Rolling::OnMontageBlendOut);
	AbilityTask_PlayMontageAndWait->OnBlendOut.AddDynamic(this, &UNeonGameplayAbility_Rolling::OnMontageBlendOut);
	AbilityTask_PlayMontageAndWait->OnCancelled.AddDynamic(this, &UNeonGameplayAbility_Rolling::OnMontageBlendOut);
	AbilityTask_PlayMontageAndWait->OnInterrupted.AddDynamic(this, &UNeonGameplayAbility_Rolling::OnMontageBlendOut);

	// InstanceID = AbilityTask_PlayMontageAndWait->InstanceID; 
	
	AbilityTask_PlayMontageAndWait->Activate();

	// IsTickOnBegin = true;
	// IsTickEveryFrame = true;
	CurMontageTime = 0.f;
	
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
}

void UNeonGameplayAbility_Rolling::OnMontageBlendOut(FGameplayTag EventTag, FGameplayEventData EventData)
{
	// NEON_UE_LOG(this, LogNeonCharacterAbility, Warning, TEXT("UNeonGameplayAbility_Rolling::OnMontageBlendOut, Montage:%s, InstanceID:%d"), *GetNameSafe(GetCurrentMontage()), InstanceID);
	K2_EndAbility();
}

bool UNeonGameplayAbility_Rolling::OnTick(float DeltaTime)
{
	Super::OnTick(DeltaTime);
	
	CurMontageTime += DeltaTime;
	if (nullptr != RollMontage && CurMontageTime >= RollMontage->GetPlayLength())
	{
		K2_EndAbility();
	}
	return true;
}

void UNeonGameplayAbility_Rolling::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	// NEON_UE_LOG(this, LogNeonCharacterAbility, Warning, TEXT("UNeonGameplayAbility_Rolling::EndAbility, Montage:%s, InstanceID:%d"), *GetNameSafe(GetCurrentMontage()), InstanceID);
	MontageStop();

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
	

	ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(ActorInfo->AvatarActor.Get());
	if (nullptr == LyraCharacter)
	{
		return;
	}
	UCapsuleComponent* CapsuleComponent = LyraCharacter->GetCapsuleComponent();
	if (nullptr == CapsuleComponent)
	{
		return;
	}
	USkeletalMeshComponent* SkeletalMeshComponent = LyraCharacter->GetMesh();
	if (nullptr == SkeletalMeshComponent)
	{
		return;
	}

	CapsuleComponent->SetCapsuleSize(LyraCharacter->InitCharacterCapsuleRadius, LyraCharacter->InitCharacterCapsuleHalfHeight);
	SkeletalMeshComponent->SetRelativeLocation(LyraCharacter->InitCharacterMeshRelativeLocation);

	FVector OutLocation;
	if (LyraCharacter->NeonFindFloor(OutLocation))
	{
		LyraCharacter->SetActorLocation(OutLocation);
	}

	LyraCharacter->GetNeonCharacterState().SetState(ENeonCharacterState::Rolling, false);

	UNeonCharacterMovementComponentBase* NeonCharacterMovementComponentBase = Cast<UNeonCharacterMovementComponentBase>(LyraCharacter->GetCharacterMovement());
	if (nullptr != NeonCharacterMovementComponentBase)
	{
		NeonCharacterMovementComponentBase->ResponseMovementDirectionChanged();
	}
}



