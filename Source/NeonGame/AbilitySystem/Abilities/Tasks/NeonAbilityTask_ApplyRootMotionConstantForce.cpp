// Copyright Epic Games, Inc. All Rights Reserved.

#include "NeonAbilityTask_ApplyRootMotionConstantForce.h"
#include "GameFramework/RootMotionSource.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "AbilitySystemLog.h"
#include "Net/UnrealNetwork.h"
#include "Engine/World.h"
#include "Base/Components/NeonCharacterMovementComponentBase.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(NeonAbilityTask_ApplyRootMotionConstantForce)
// UE_DISABLE_OPTIMIZATION_SHIP
UNeonAbilityTask_ApplyRootMotionConstantForce::UNeonAbilityTask_ApplyRootMotionConstantForce(const FObjectInitializer& ObjectInitializer)
: Super(ObjectInitializer)
{
	StrengthOverTime = nullptr;
}

UNeonAbilityTask_ApplyRootMotionConstantForce* UNeonAbilityTask_ApplyRootMotionConstantForce::NeonApplyRootMotionConstantForce
(
	UGameplayAbility* OwningAbility, 
	FName TaskInstanceName, 
	FVector WorldDirection, 
	float Strength, 
	float Duration, 
	bool bIsAdditive, 
	UCurveFloat* StrengthOverTime,
	ERootMotionFinishVelocityMode VelocityOnFinishMode, 
	FVector SetVelocityOnFinish, 
	float ClampVelocityOnFinish,
	bool bEnableGravity
)
{
	UAbilitySystemGlobals::NonShipping_ApplyGlobalAbilityScaler_Duration(Duration);

	UNeonAbilityTask_ApplyRootMotionConstantForce* MyTask = NewAbilityTask<UNeonAbilityTask_ApplyRootMotionConstantForce>(OwningAbility, TaskInstanceName);

	MyTask->ForceName = TaskInstanceName;
	MyTask->WorldDirection = WorldDirection.GetSafeNormal();
	MyTask->Strength = Strength;
	MyTask->Duration = Duration;
	MyTask->bIsAdditive = bIsAdditive;
	MyTask->StrengthOverTime = StrengthOverTime;
	MyTask->FinishVelocityMode = VelocityOnFinishMode;
	MyTask->FinishSetVelocity = SetVelocityOnFinish;
	MyTask->FinishClampVelocity = ClampVelocityOnFinish;
	MyTask->bEnableGravity = bEnableGravity;
	MyTask->SharedInitAndApply();

	return MyTask;
}

void UNeonAbilityTask_ApplyRootMotionConstantForce::SharedInitAndApply()
{
	UAbilitySystemComponent* ASC = AbilitySystemComponent.Get();
	if (ASC && ASC->AbilityActorInfo->MovementComponent.IsValid())
	{
		NeonMovementComponentBase = Cast<UNeonCharacterMovementComponentBase>(ASC->AbilityActorInfo->MovementComponent.Get());
		MovementComponent = NeonMovementComponentBase;
		StartTime = GetWorld()->GetTimeSeconds();
		EndTime = StartTime + Duration;

		if (NeonMovementComponentBase)
		{
			ForceName = ForceName.IsNone() ? FName("AbilityTaskApplyRootMotionConstantForce"): ForceName;
			TSharedPtr<FRootMotionSource_ConstantForce> ConstantForce = MakeShared<FRootMotionSource_ConstantForce>();
			ConstantForce->InstanceName = ForceName;
			ConstantForce->AccumulateMode = bIsAdditive ? ERootMotionAccumulateMode::Additive : ERootMotionAccumulateMode::Override;
			ConstantForce->Priority = 5;
			ConstantForce->Force = WorldDirection * Strength;
			ConstantForce->Duration = Duration;
			ConstantForce->StrengthOverTime = StrengthOverTime;
			ConstantForce->FinishVelocityParams.Mode = FinishVelocityMode;
			ConstantForce->FinishVelocityParams.SetVelocity = FinishSetVelocity;
			ConstantForce->FinishVelocityParams.ClampVelocity = FinishClampVelocity;
			if (bEnableGravity)
			{
				ConstantForce->Settings.SetFlag(ERootMotionSourceSettingsFlags::IgnoreZAccumulate);
			}
			NeonMovementComponentBase->SetRMSPriority(true, true);
			RootMotionSourceID = NeonMovementComponentBase->ApplyRootMotionSource(ConstantForce);
		}
	}
	else
	{
		ABILITY_LOG(Warning, TEXT("UNeonAbilityTask_ApplyRootMotionConstantForce called in Ability %s with null MovementComponent; Task Instance Name %s."), 
			Ability ? *Ability->GetName() : TEXT("NULL"), 
			*InstanceName.ToString());
	}
}

void UNeonAbilityTask_ApplyRootMotionConstantForce::TickTask(float DeltaTime)
{
	if (bIsFinished)
	{
		return;
	}

	Super::TickTask(DeltaTime);

	AActor* MyActor = GetAvatarActor();
	if (MyActor)
	{
		const bool bTimedOut = HasTimedOut();
		const bool bIsInfiniteDuration = Duration < 0.f;

		if (!bIsInfiniteDuration && bTimedOut)
		{
			// Task has finished
			bIsFinished = true;
			if (!bIsSimulating)
			{
				MyActor->ForceNetUpdate();
				if (ShouldBroadcastAbilityTaskDelegates())
				{
					OnFinish.Broadcast();
				}
				EndTask();
			}
		}
	}
	else
	{
		bIsFinished = true;
		EndTask();
	}
}

void UNeonAbilityTask_ApplyRootMotionConstantForce::GetLifetimeReplicatedProps(TArray< FLifetimeProperty > & OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UNeonAbilityTask_ApplyRootMotionConstantForce, WorldDirection);
	DOREPLIFETIME(UNeonAbilityTask_ApplyRootMotionConstantForce, Strength);
	DOREPLIFETIME(UNeonAbilityTask_ApplyRootMotionConstantForce, Duration);
	DOREPLIFETIME(UNeonAbilityTask_ApplyRootMotionConstantForce, bIsAdditive);
	DOREPLIFETIME(UNeonAbilityTask_ApplyRootMotionConstantForce, StrengthOverTime);
	DOREPLIFETIME(UNeonAbilityTask_ApplyRootMotionConstantForce, bEnableGravity);
}

void UNeonAbilityTask_ApplyRootMotionConstantForce::PreDestroyFromReplication()
{
	bIsFinished = true;
	EndTask();
}

void UNeonAbilityTask_ApplyRootMotionConstantForce::OnDestroy(bool AbilityIsEnding)
{
	if (IsValid(NeonMovementComponentBase))
	{
		NeonMovementComponentBase->SetRMSPriority(false, true);
		NeonMovementComponentBase->RemoveRootMotionSourceByID(RootMotionSourceID);
	}

	Super::OnDestroy(AbilityIsEnding);
}

// UE_ENABLE_OPTIMIZATION_SHIP