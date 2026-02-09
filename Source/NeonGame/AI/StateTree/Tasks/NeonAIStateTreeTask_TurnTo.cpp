#include "NeonAIStateTreeTask_TurnTo.h"

#include "AIController.h"
#include "StateTreeExecutionContext.h"
#include "AI/NeonAILog.h"
#include "Base/Character/NeonCharacterBase.h"
#include "Base/Components/NeonCharacterMovementComponentBase.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "Tools/NeonLogSetting.h"
#include "VisualLogger/VisualLogger.h"

#define LOCTEXT_NAMESPACE "NeonAIStateTree"

namespace
{
	FORCEINLINE_DEBUGGABLE FVector::FReal CalculateAngleDifferenceDot(const FVector& VectorA, const FVector& VectorB)
	{
		return (VectorA.IsNearlyZero() || VectorB.IsNearlyZero())
			? 1.f
			: VectorA.CosineAngle2D(VectorB);
	}
}

FNeonAIStateTreeTask_TurnTo::FNeonAIStateTreeTask_TurnTo()
{
	bShouldCallTick = true;
	bShouldCopyBoundPropertiesOnTick = true;
}

EStateTreeRunStatus FNeonAIStateTreeTask_TurnTo::EnterState(FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (!InstanceData.AIController)
	{
		UE_VLOG(Context.GetOwner(), LogNeonAI, Error, TEXT("FNeonAIStateTreeTask_TurnTo failed since AIController is missing."));
		return EStateTreeRunStatus::Failed;
	}

	APawn* Pawn = InstanceData.AIController->GetPawn();
	if (!Pawn)
	{
		UE_VLOG(Context.GetOwner(), LogNeonAI, Error, TEXT("FNeonAIStateTreeTask_TurnTo failed since Pawn is missing."));
		return EStateTreeRunStatus::Failed;
	}
	UCharacterMovementComponent* CharacterMovementComponent = Cast<UCharacterMovementComponent>(Pawn->GetMovementComponent());
	if (!CharacterMovementComponent)
	{
		UE_VLOG(Context.GetOwner(), LogNeonAI, Error, TEXT("FNeonAIStateTreeTask_TurnTo failed since CharacterMovementComponent is missing."));
		return EStateTreeRunStatus::Failed;
	}
	ANeonCharacterBase* NeonCharacter = Cast<ANeonCharacterBase>(Pawn);
	bool bUseVirtualRootMotion = CharacterMovementComponent->bUseVirtualRootMotion;
	
	const FVector PawnLocation = Pawn->GetActorLocation();
	const bool bTargetActorValid = InstanceData.TargetActor.IsValid();
	const FVector FocalPoint = bTargetActorValid ? InstanceData.TargetActor->GetActorLocation() : InstanceData.TargetPoint;
	
	if (!FAISystem::IsValidLocation(FocalPoint))
	{
		UE_VLOG(Context.GetOwner(), LogNeonAI, Error, TEXT("FNeonAIStateTreeTask_TurnTo failed since TargetPoint is invalid."));
		return EStateTreeRunStatus::Failed;
	}

	const float PrecisionDot = FMath::Cos(FMath::DegreesToRadians(InstanceData.Precision));
	const FVector::FReal AngleDifference = CalculateAngleDifferenceDot(Pawn->GetActorForwardVector(), (FocalPoint - PawnLocation));
	
	if (AngleDifference >= PrecisionDot)
	{
		return EStateTreeRunStatus::Succeeded;
	}

	if (NeonCharacter)
	{
		NeonCharacter->SetRotationMode4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionRotationModeTargeted());
	}
	
	if (bTargetActorValid)
	{
		InstanceData.AIController->SetFocus(InstanceData.TargetActor.Get(), EAIFocusPriority::Gameplay);
	}
	else
	{
		InstanceData.AIController->SetFocalPoint(InstanceData.TargetPoint, EAIFocusPriority::Gameplay);
	}

	if (InstanceData.bTurnInPlace)
	{
		InstanceData.CachedTurnRate = CharacterMovementComponent->RotationRate.Yaw;
		CharacterMovementComponent->RotationRate.Yaw = InstanceData.TurnRate;
	}
	else
	{
		// 非原地转身使用移动驱动
		if (UNeonCharacterMovementComponentBase* NeonCharacterMovementComponent = Cast<UNeonCharacterMovementComponentBase>(NeonCharacter->GetCharacterMovement()))
		{
			NeonCharacterMovementComponent->RequestRootMotionMove((FocalPoint - PawnLocation).GetSafeNormal2D());
		}
	}
	
	return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FNeonAIStateTreeTask_TurnTo::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (!InstanceData.AIController || !InstanceData.AIController->GetPawn())
	{
		UE_VLOG(Context.GetOwner(), LogNeonAI, Error, TEXT("FNeonAIStateTreeTask_TurnTo failed since AIController is missing."));
		return EStateTreeRunStatus::Failed;
	}

	const FVector PawnDirection = InstanceData.AIController->GetPawn()->GetActorForwardVector();
	const FVector PawnLocation = InstanceData.AIController->GetPawn()->GetActorLocation();
	const FVector FocalPoint = InstanceData.AIController->GetFocalPointForPriority(EAIFocusPriority::Gameplay);

	if (FAISystem::IsValidLocation(FocalPoint))
	{
		if (CalculateAngleDifferenceDot(PawnDirection, FocalPoint - PawnLocation) >= FMath::Cos(FMath::DegreesToRadians(InstanceData.Precision)))
		{
			return EStateTreeRunStatus::Succeeded;
		}

		if (!InstanceData.bTurnInPlace)
		{
			if (ANeonCharacterBase* NeonCharacter = Cast<ANeonCharacterBase>(InstanceData.AIController->GetPawn()))
			{
				if (UNeonCharacterMovementComponentBase* NeonCharacterMovementComponent = Cast<UNeonCharacterMovementComponentBase>(NeonCharacter->GetCharacterMovement()))
				{
					NeonCharacterMovementComponent->RequestRootMotionMove((FocalPoint - PawnLocation).GetSafeNormal2D());
				}
			}
		}
		return EStateTreeRunStatus::Running;
	}
	
	return EStateTreeRunStatus::Failed;
}

void FNeonAIStateTreeTask_TurnTo::ExitState(FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (InstanceData.AIController && InstanceData.AIController->GetPawn())
	{
		if (UCharacterMovementComponent* CharacterMovementComponent = Cast<UCharacterMovementComponent>(InstanceData.AIController->GetPawn()->GetMovementComponent()))
		{
			if (InstanceData.bClearFocusOnExit)
			{
				InstanceData.AIController->ClearFocus(EAIFocusPriority::Gameplay);
			}
			if (ANeonCharacterBase* NeonCharacter = Cast<ANeonCharacterBase>(InstanceData.AIController->GetPawn()))
			{
				if (InstanceData.bClearFocusOnExit)
				{
					NeonCharacter->SetRotationMode4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionRotationModePivotal());
				}
				if (!InstanceData.bTurnInPlace)
				{
					if (UNeonCharacterMovementComponentBase* NeonCharacterMovementComponent = Cast<UNeonCharacterMovementComponentBase>(CharacterMovementComponent))
					{
						NeonCharacterMovementComponent->RequestRootMotionMove(FVector::ZeroVector);
					}
				}
			}

			if (InstanceData.bTurnInPlace)
			{
				check(InstanceData.CachedTurnRate >= 0.f);
				CharacterMovementComponent->RotationRate.Yaw = InstanceData.CachedTurnRate;
				InstanceData.CachedTurnRate = 0.f;
			}
		}
	}
}

void FNeonAIStateTreeTask_TurnTo::StateCompleted(FStateTreeExecutionContext& Context,
	const EStateTreeRunStatus CompletionStatus, const FStateTreeActiveStates& CompletedActiveStates) const
{
	
}

#if WITH_EDITOR
FText FNeonAIStateTreeTask_TurnTo::GetDescription(const FGuid& ID, FStateTreeDataView InstanceDataView,
	const IStateTreeBindingLookup& BindingLookup, EStateTreeNodeFormatting Formatting) const
{
	const FInstanceDataType* InstanceData = InstanceDataView.GetPtr<FInstanceDataType>();
	check(InstanceData);
	FText TargetValue = BindingLookup.GetBindingSourceDisplayName(FPropertyBindingPath(ID, GET_MEMBER_NAME_CHECKED(FInstanceDataType, TargetActor)), Formatting);
	if (TargetValue.IsEmpty())
	{
		TargetValue = BindingLookup.GetBindingSourceDisplayName(FPropertyBindingPath(ID, GET_MEMBER_NAME_CHECKED(FInstanceDataType, TargetPoint)), Formatting);
	}
	
	if (Formatting == EStateTreeNodeFormatting::RichText)
	{
		return FText::Format(LOCTEXT("TurnToRich", "<b>Turn To</> {0}"), TargetValue);	
	}
	return FText::Format(LOCTEXT("TurnTo", "Turn To {0}"), TargetValue);
}
#endif