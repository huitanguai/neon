#include "AbilitySystemComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/Controller.h"
#include "AIController.h"
#include "Kismet/KismetMathLibrary.h"
// Debug
#include "NeonAIAbilityPassive_TurnInPlace.h"

#include "DrawDebugHelpers.h"
#include "AbilitySystem/Abilities/Tasks/NeonAbilityTask_PlayMontageWaitForEvent.h"
#include "AI/NeonAIBlueprintLibrary.h"
#include "AI/NeonAILog.h"
#include "AI/Component/NeonAIInteractionTargetComponent.h"
#include "BehaviorTree/Tasks/BTTask_MoveTo.h"
#include "Engine/Engine.h" // For GEngine->AddOnScreenDebugMessage
#include "VisualLogger/VisualLogger.h"

UNeonAIAbilityPassive_TurnInPlace::UNeonAIAbilityPassive_TurnInPlace()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;
	// Set default values for properties if not done in the header or if they need logic
	IsTickOnBegin = true;
	ActivationPolicy = ELyraAbilityActivationPolicy::OnSpawn;
	TickRate = 0.2f;
	//IsTickEveryFrame = true;
	bCheckTargetActor = true;
	bPausedMoveToTask = false;

	BlockAbilityWhenActiveMontageSlots.Add(TEXT("FullBodySlot"));
	BlockAbilityWhenActiveMontageSlots.Add(TEXT("DefaultSlot"));
}

void UNeonAIAbilityPassive_TurnInPlace::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	InitializeTurnAnims();
}

// 接入MotionWraping
UAnimMontage* UNeonAIAbilityPassive_TurnInPlace::SelectAndPlayTurnMontage(float RequiredAngleDifference) const
{
	if (!GetNeonAICharacter()) return nullptr;
	
	const FNeonAIAbilityTurnInPlaceInfo* SelectedAnimInfo = nullptr;
	
	for (int i = 0; i < TurnAnimations.Num(); ++i)
	{
		const auto& AnimInfo = TurnAnimations[i];
		// Prioritize exact match or smallest valid range if multiple overlap.
		// For simplicity, take the first valid one.
		if (RequiredAngleDifference >= AnimInfo.MinAngle && RequiredAngleDifference <= AnimInfo.MaxAngle)
		{
			SelectedAnimInfo = &AnimInfo;
			LastChosenMontageIndex = i;
			break;
		}
	}

	if (!SelectedAnimInfo || SelectedAnimInfo->Montage.IsNull())
	{
		LastChosenMontageIndex = -1;
		//UE_LOG(LogTemp, Warning, TEXT("UNeonAIAbilityPassive_TurnAround::SelectAndPlayTurnMontage: No suitable animation found for angle %.2f or montage is null."), RequiredAngleDifference);
		return nullptr;
	}
	
#if ENABLE_VISUAL_LOG
	UE_VLOG_UELOG(this, LogNeonAI, Log, TEXT("SelectIndex: %d, RootMotionScale: %.2f"), LastChosenMontageIndex, RootMotionScale);

#endif
	
	return SelectedAnimInfo->Montage.LoadSynchronous();
}

float UNeonAIAbilityPassive_TurnInPlace::CalculateYawAngleDifferenceToActor(const AActor* TargetActor) const
{
	if (!TargetActor)
	{
		return 0.f;
	}
	ANeonAICharacter* OwnerCharacter = GetNeonAICharacter();
	if (!OwnerCharacter)
	{
		return 0.f;
	}

	const FVector OwnerLocation = OwnerCharacter->GetActorLocation();
	const FVector TargetLocation = TargetActor->GetActorLocation();
	
	// 计算XY平面上的方向向量(忽略Z轴)
	FVector DirectionToTarget = (TargetLocation - OwnerLocation);
	DirectionToTarget.Z = 0.f; // 投影到XY平面
	DirectionToTarget.Normalize();

	FVector OwnerForwardVector = OwnerCharacter->GetActorForwardVector();
	OwnerForwardVector.Z = 0.f; // 投影到XY平面
	OwnerForwardVector.Normalize();
	
	if (DirectionToTarget.IsNearlyZero() || OwnerForwardVector.IsNearlyZero())
	{
		return 0.f; // 如果Actor有效且不重合,不应该发生这种情况
	}

	// 使用叉乘和点乘来计算-180到180度范围内的角度
	float DotProduct = FVector::DotProduct(OwnerForwardVector, DirectionToTarget);
	FVector CrossProduct = FVector::CrossProduct(OwnerForwardVector, DirectionToTarget);
	
	// 使用atan2计算角度,CrossProduct.Z的符号决定旋转方向
	// CrossProduct.Z的大小不会影响最终角度计算
	// 因为atan2只关心参数的符号来确定象限,CrossProduct.Z只用来确定旋转方向(顺时针/逆时针)
	// DotProduct用来确定具体的角度值
	float AngleRadians = FMath::Atan2(CrossProduct.Z, DotProduct);
	float AngleDegrees = FMath::RadiansToDegrees(AngleRadians);
#if ENABLE_VISUAL_LOG
	UE_VLOG_LOCATION(this, LogNeonAI, Log, TargetLocation, 5, FColor::Green, TEXT("TargetLocation"));
	UE_VLOG_LOCATION(this, LogNeonAI, Log, OwnerLocation, 5, FColor::Red, TEXT("OwnerLocation"));
	UE_VLOG_ARROW(this, LogNeonAI, Log, OwnerLocation, OwnerLocation + OwnerForwardVector * 100.f, FColor::Yellow, TEXT("OwnerForward"));
	UE_VLOG_UELOG(this, LogNeonAI, Log, TEXT("AngleDegrees: %.2f"), AngleDegrees);
#endif

	if (PredictTargetMoveTime > 0.f && (AngleDegrees < NotPredictMoveAngleRange.X && AngleDegrees > NotPredictMoveAngleRange.Y))
	{
		const FVector PredictedTargetLocation = UNeonAIBlueprintLibrary::PredictActorLocation(const_cast<AActor*>(TargetActor), PredictTargetMoveTime);
		const FVector DirectionToPredictedTargetLocation = PredictedTargetLocation - OwnerLocation;
		AngleDegrees = UNeonAIBlueprintLibrary::GetAngleDifferenceBetweenTwoVector(OwnerForwardVector, DirectionToPredictedTargetLocation);
#if ENABLE_VISUAL_LOG
		UE_VLOG_LOCATION(this, LogNeonAI, Log, PredictedTargetLocation, 5, FColor::Blue, TEXT("PredictedTargetLocation"));
		UE_VLOG_UELOG(this, LogNeonAI, Log, TEXT("ToPredictedLocationAngleDegrees: %.2f"), AngleDegrees);
#endif
	}
	
	return AngleDegrees; // 此方法返回的角度已经在-180到180度范围内
}

bool UNeonAIAbilityPassive_TurnInPlace::CanActivateAbility_Passive()
{
	if (Super::CanActivateAbility_Passive())
	{
		if (ANeonAICharacter* AICharacter = GetNeonAICharacter())
		{
			if (!CheckActiveMontageSlotsPass(AICharacter))
			{
				return false;
			}
			const FVector Velocity = AICharacter->GetVelocity();
			const float Speed = Velocity.Size();
			if (Speed > SpeedAsStill)
			{
				return false;
			}
			const float RequiredAngleDifference = CalculateYawAngleDifferenceToActor(GetTargetActor());
			UAnimMontage* AnimMontage = SelectAndPlayTurnMontage(RequiredAngleDifference);
			return AnimMontage != nullptr;
		}
	}
	return false;
}

bool UNeonAIAbilityPassive_TurnInPlace::ActivateAbility_Passive()
{
	if (Super::ActivateAbility_Passive())
	{
		if (auto MoveToTask = GetActiveMoveToTaskNode())
		{
			bPausedMoveToTask = PauseBrain();
		}

		if (ANeonAICharacter* AICharacter = GetNeonAICharacter())
		{
			AICharacter->SetEnableProgramRotation(false);
		}
		
		TrackedTargetActor = GetTargetActor();
		check(LastChosenMontageIndex >= 0 && LastChosenMontageIndex < TurnAnimations.Num());
		if (UAnimMontage* AnimMontage = TurnAnimations[LastChosenMontageIndex].Montage.LoadSynchronous())
		{
			PlayAbilityMontage(AnimMontage, 1.f, NAME_None, true, RootMotionScale);
		}
	}
	return false;
}

bool UNeonAIAbilityPassive_TurnInPlace::EndAbility_Passive()
{
	if (bPausedMoveToTask)
	{
		ResumeBrain();
		bPausedMoveToTask = false;
	}

	if (ANeonAICharacter* AICharacter = GetNeonAICharacter())
	{
		// TODO: 改为缓存并修改控制器与CMC上的旋转更新标志位
		AICharacter->SetEnableProgramRotation(true);
	}
	
	if (IsValid(MontageTask))
	{
		MontageTask->TaskOwnerEnded();
		MontageTask = nullptr;
	}
	TrackedTargetActor = nullptr;
	return Super::EndAbility_Passive();
}

bool UNeonAIAbilityPassive_TurnInPlace::OnTick_Passive(float DeltaTime)
{
	if (!TrackedTargetActor.IsValid() || !MontageTask)
	{
		return false; // Not in a state to check alignment
	}

	// 如果目标Actor切换
	if (TrackedTargetActor != GetTargetActor())
	{
		return false;
	}

	const float CurrentAngleDifference = CalculateYawAngleDifferenceToActor(TrackedTargetActor.Get());
#if ENABLE_VISUAL_LOG
	const FVector StartLocation = GetActorInfo().OwnerActor->GetActorLocation();
	const FVector EndLocation = GetActorInfo().OwnerActor->GetActorForwardVector() * 100.f + StartLocation;
	UE_VLOG_ARROW(this, LogNeonAI, Log, GetActorInfo().OwnerActor->GetActorLocation(), EndLocation, FColor::Yellow, TEXT("OwnerForward"));
	UE_VLOG_UELOG(this, LogNeonAI, Log, TEXT("Angle: %.2f"), CurrentAngleDifference);
#endif
	
	return FMath::Abs(CurrentAngleDifference) > EarlyEndAngleThreshold;
}

void UNeonAIAbilityPassive_TurnInPlace::InitializeTurnAnims()
{
	for (auto& TurnAnimInfo : TurnAnimations)
	{
		TurnAnimInfo.Initialize();
	}

	// sort
	TurnAnimations.Sort([](const FNeonAIAbilityTurnInPlaceInfo& A, const FNeonAIAbilityTurnInPlaceInfo& B)
	{
		return A.MinAngle < B.MinAngle;
	});
}

bool UNeonAIAbilityPassive_TurnInPlace::CheckActiveMontageSlotsPass(const ACharacter* Character) const
{
	if (Character == nullptr)
	{
		return false;
	}
	static double TimeStamp = 0.f;
	if (USkeletalMeshComponent* SkeletalMeshComponent = Character->GetMesh())
	{
		if (UAnimInstance* AnimInstance = SkeletalMeshComponent->GetAnimInstance())
		{
			for (FName SlotName : BlockAbilityWhenActiveMontageSlots)
			{
				if (AnimInstance->GetSlotMontageLocalWeight(SlotName) > 0.f)
				{
					TimeStamp = GetWorld()->GetTimeSeconds();
					NEON_UE_LOG(this, LogNeonAI, Log, TEXT("Slot Block Begin Time: %.2f, SlotName: %s"), TimeStamp, *SlotName.ToString());
					return false;
				}
			}
		}
	}
	if (TimeStamp > 0.f)
	{
		NEON_UE_LOG(this, LogNeonAI, Log, TEXT("Slot Block End Time: %.2f"), TimeStamp);
		TimeStamp = 0.f;
	}
	return true;
}

bool UNeonAIAbilityPassive_TurnInPlace::PlayAbilityMontage(UAnimMontage* AbilityMontage, float PlayRate,
                                                           const FName& StartSection, bool bStopWhenAbilityEnds,
                                                           float RootMotionTranslationScale)
{
	if (IsValid(AbilityMontage))
	{
		FName TaskName = FName(*FString::Printf(TEXT("%s_%s_%s"), *GetNameSafe(GetNeonAICharacter()), *GetName(), *AbilityMontage->GetName()));
		// FGameplayTagContainer EventTags = UE::NeonAI::CombineObservedEventTags(ObservedEventTypes);
		// EventTags.AppendTags(ObservedEventTags);

		MontageTask = UNeonAbilityTask_PlayMontageWaitForEvent::PlayMontageAndWaitForEvent(this, TaskName, AbilityMontage,
			FGameplayTagContainer(), PlayRate, StartSection, bStopWhenAbilityEnds, RootMotionTranslationScale);

		if (IsValid(MontageTask))
		{
			MontageTask->OnCompleted.AddUniqueDynamic(this, &ThisClass::OnAnimMontageTaskCompleted);
			MontageTask->OnBlendOut.AddUniqueDynamic(this, &ThisClass::OnAnimMontageTaskBlendOut);
			MontageTask->OnCancelled.AddUniqueDynamic(this, &ThisClass::OnAnimMontageTaskCancelled);
			MontageTask->OnInterrupted.AddUniqueDynamic(this, &ThisClass::OnAnimMontageTaskInterrupted);
			// MontageTask->EventReceived.AddUniqueDynamic(this, &ThisClass::OnAnimMontageTaskReceivedEvent);
			MontageTask->Activate();
			return true;
		}
	}
	return false;
}

const UBTTask_MoveTo* UNeonAIAbilityPassive_TurnInPlace::GetActiveMoveToTaskNode() const
{
	if (AAIController* AIController = Cast<AAIController>(GetControllerFromActorInfo()))
	{
		if (UBehaviorTreeComponent* BehaviorTreeComponent = Cast<UBehaviorTreeComponent>(AIController->GetBrainComponent()))
		{
			if (const UBTTask_MoveTo* MoveToTask = Cast<UBTTask_MoveTo>(BehaviorTreeComponent->GetActiveNode()))
			{
				return MoveToTask;
			}
		}
	}
	return nullptr;
}

void UNeonAIAbilityPassive_TurnInPlace::OnAnimMontageTaskCompleted(FGameplayTag EventTag, FGameplayEventData EventData)
{
	if (IsActivePassive())
	{
		EndAbility_Passive();
	}
}

void UNeonAIAbilityPassive_TurnInPlace::OnAnimMontageTaskBlendOut(FGameplayTag EventTag, FGameplayEventData EventData)
{
	if (IsActivePassive())
	{
		EndAbility_Passive();
	}
}

void UNeonAIAbilityPassive_TurnInPlace::OnAnimMontageTaskInterrupted(FGameplayTag EventTag,
	FGameplayEventData EventData)
{
	if (IsActivePassive())
	{
		EndAbility_Passive();
	}
}

void UNeonAIAbilityPassive_TurnInPlace::OnAnimMontageTaskCancelled(FGameplayTag EventTag, FGameplayEventData EventData)
{
	if (IsActivePassive())
	{
		EndAbility_Passive();
	}
}
