// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbilityTargetTypes.h"
#include "Abilities/Tasks/AbilityTask_ApplyRootMotionConstantForce.h"
#include "Abilities/Tasks/AbilityTask_ApplyRootMotionJumpForce.h"
#include "Abilities/Tasks/AbilityTask_ApplyRootMotionMoveToActorForce.h"
#include "Abilities/Tasks/AbilityTask_ApplyRootMotionMoveToForce.h"
#include "Abilities/Tasks/AbilityTask_ApplyRootMotionRadialForce.h"
#include "Abilities/Tasks/AbilityTask_MoveToLocation.h"
#include "Abilities/Tasks/AbilityTask_NetworkSyncPoint.h"
#include "Abilities/Tasks/AbilityTask_PlayAnimAndWait.h"
#include "Abilities/Tasks/AbilityTask_Repeat.h"
#include "Abilities/Tasks/AbilityTask_SpawnActor.h"
#include "Abilities/Tasks/AbilityTask_StartAbilityState.h"
#include "Abilities/Tasks/AbilityTask_VisualizeTargeting.h"
#include "Abilities/Tasks/AbilityTask_WaitAbilityActivate.h"
#include "Abilities/Tasks/AbilityTask_WaitAbilityCommit.h"
#include "Abilities/Tasks/AbilityTask_WaitAttributeChange.h"
#include "Abilities/Tasks/AbilityTask_WaitAttributeChangeRatioThreshold.h"
#include "Abilities/Tasks/AbilityTask_WaitAttributeChangeThreshold.h"
#include "Abilities/Tasks/AbilityTask_WaitCancel.h"
#include "Abilities/Tasks/AbilityTask_WaitConfirm.h"
#include "Abilities/Tasks/AbilityTask_WaitConfirmCancel.h"
#include "Abilities/Tasks/AbilityTask_WaitDelay.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEffectApplied_Self.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEffectApplied_Target.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEffectBlockedImmunity.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEffectRemoved.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEffectStackChange.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayTag.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayTagCountChanged.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayTagQuery.h"
#include "Abilities/Tasks/AbilityTask_WaitInputPress.h"
#include "Abilities/Tasks/AbilityTask_WaitInputRelease.h"
#include "Abilities/Tasks/AbilityTask_WaitMovementModeChange.h"
#include "Abilities/Tasks/AbilityTask_WaitOverlap.h"
#include "Abilities/Tasks/AbilityTask_WaitTargetData.h"
#include "Abilities/Tasks/AbilityTask_WaitVelocityChange.h"
#include "NeonAbilityTask_WaitTargetData_MultiMarkEmit.h"
#include "AbilitySystem/Abilities/Tasks/NeonAbilityTask_PlayMontageWaitForEvent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameplayEffectTypes.h"
#include "GameplayTagContainer.h"
//#include "GameplayTagQuery.h"
#include "AbilitySystem/Abilities/Tasks/NeonAbilityTask_PlayMontageAndWaitWithNotify.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Templates/SubclassOf.h"
#include "NeonAngelscriptAbilityTaskLibrary.generated.h"

class AGameplayAbilityTargetActor;

/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonAngelscriptAbilityTaskLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
	
	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UNeonAbilityTask_WaitTargetData_MultiMarkEmit* WaitMultiTargetData(
		UGameplayAbility* OwningAbility, 
		FName TaskInstanceName, 
		TSubclassOf<AGameplayAbilityTargetActor> InTargetClass, 
		int32 MarkCount)
	{
		return UNeonAbilityTask_WaitTargetData_MultiMarkEmit::WaitMultiTargetData(
			OwningAbility,
			TaskInstanceName,
			InTargetClass,
			MarkCount
		);
	}
	
	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UNeonAbilityTask_WaitTargetData_MultiMarkEmit* WaitMultiTargetDataUsingActor(
		UGameplayAbility* OwningAbility, 
		FName TaskInstanceName, 
		AGameplayAbilityTargetActor* InTargetActor, 
		int32 MarkCount)
	{
		return UNeonAbilityTask_WaitTargetData_MultiMarkEmit::WaitMultiTargetDataUsingActor(
			OwningAbility,
			TaskInstanceName,
			InTargetActor,
			MarkCount
		);
	}
	
	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UNeonAbilityTask_PlayMontageWaitForEvent* PlayMontageAndWaitForEvent(
		UGameplayAbility* OwningAbility,
		FName TaskInstanceName,
		UAnimMontage* MontageToPlay,
		FGameplayTagContainer EventTags,
		float Rate = 1.f,
		FName StartSection = NAME_None,
		
		bool bStopWhenAbilityEnds = true,
		float AnimRootMotionTranslationScale = 1.f,
		float StartTimeSeconds = 0.0f)
	{
	    return UNeonAbilityTask_PlayMontageWaitForEvent::PlayMontageAndWaitForEvent(
	        OwningAbility,
	        TaskInstanceName,
	        MontageToPlay,
	        EventTags,
	        Rate,
	        StartSection,
	        bStopWhenAbilityEnds,
	        AnimRootMotionTranslationScale,
			StartTimeSeconds
	    );
	}

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_ApplyRootMotionConstantForce* ApplyRootMotionConstantForce(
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
		bool bEnableGravity)
	{
		return UAbilityTask_ApplyRootMotionConstantForce::ApplyRootMotionConstantForce(
			OwningAbility,
			TaskInstanceName,
			WorldDirection,
			Strength,
			Duration,
			bIsAdditive,
			StrengthOverTime,
			VelocityOnFinishMode,
			SetVelocityOnFinish,
			ClampVelocityOnFinish,
			bEnableGravity
		);
	}

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_ApplyRootMotionJumpForce* ApplyRootMotionJumpForce(
		UGameplayAbility* OwningAbility,
		FName TaskInstanceName,
		FRotator Rotation,
		float Distance,
		float Height,
		float Duration,
		float MinimumLandedTriggerTime,
		bool bFinishOnLanded,
		ERootMotionFinishVelocityMode VelocityOnFinishMode,
		FVector SetVelocityOnFinish,
		float ClampVelocityOnFinish,
		UCurveVector* PathOffsetCurve,
		UCurveFloat* TimeMappingCurve)
	{
		return UAbilityTask_ApplyRootMotionJumpForce::ApplyRootMotionJumpForce(
			OwningAbility,
			TaskInstanceName,
			Rotation,
			Distance,
			Height,
			Duration,
			MinimumLandedTriggerTime,
			bFinishOnLanded,
			VelocityOnFinishMode,
			SetVelocityOnFinish,
			ClampVelocityOnFinish,
			PathOffsetCurve,
			TimeMappingCurve
		);
	}

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_ApplyRootMotionMoveToActorForce* ApplyRootMotionMoveToActorForce(
		UGameplayAbility* OwningAbility,
		FName TaskInstanceName,
		AActor* TargetActor,
		FVector TargetLocationOffset,
		ERootMotionMoveToActorTargetOffsetType OffsetAlignment,
		float Duration,
		UCurveFloat* TargetLerpSpeedHorizontal,
		UCurveFloat* TargetLerpSpeedVertical,
		bool bSetNewMovementMode,
		EMovementMode MovementMode,
		bool bRestrictSpeedToExpected,
		UCurveVector* PathOffsetCurve,
		UCurveFloat* TimeMappingCurve,
		ERootMotionFinishVelocityMode VelocityOnFinishMode,
		FVector SetVelocityOnFinish,
		float ClampVelocityOnFinish,
		bool bDisableDestinationReachedInterrupt,
		float ReachedDestinationDistance = 50.0f)
	{
		return UAbilityTask_ApplyRootMotionMoveToActorForce::ApplyRootMotionMoveToActorForce(
			OwningAbility,
			TaskInstanceName,
			TargetActor,
			TargetLocationOffset,
			OffsetAlignment,
			Duration,
			TargetLerpSpeedHorizontal,
			TargetLerpSpeedVertical,
			bSetNewMovementMode,
			MovementMode,
			bRestrictSpeedToExpected,
			PathOffsetCurve,
			TimeMappingCurve,
			VelocityOnFinishMode,
			SetVelocityOnFinish,
			ClampVelocityOnFinish,
			bDisableDestinationReachedInterrupt,
			ReachedDestinationDistance
		);
	}

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_ApplyRootMotionMoveToActorForce* ApplyRootMotionMoveToComponentForce(
		UGameplayAbility* OwningAbility,
		FName TaskInstanceName,
		USceneComponent* TargetComponent,
		FVector TargetComponentRelativeLocation,
		FVector TargetLocationOffset,
		ERootMotionMoveToActorTargetOffsetType OffsetAlignment,
		float Duration,
		UCurveFloat* TargetLerpSpeedHorizontal,
		UCurveFloat* TargetLerpSpeedVertical,
		bool bSetNewMovementMode,
		EMovementMode MovementMode,
		bool bRestrictSpeedToExpected,
		UCurveVector* PathOffsetCurve,
		UCurveFloat* TimeMappingCurve,
		ERootMotionFinishVelocityMode VelocityOnFinishMode,
		FVector SetVelocityOnFinish,
		float ClampVelocityOnFinish,
		bool bDisableDestinationReachedInterrupt,
		float ReachedDestinationDistance = 50.0f)
	{
		return UAbilityTask_ApplyRootMotionMoveToActorForce::ApplyRootMotionMoveToComponentForce(
			OwningAbility,
			TaskInstanceName,
			TargetComponent,
			TargetComponentRelativeLocation,
			TargetLocationOffset,
			OffsetAlignment,
			Duration,
			TargetLerpSpeedHorizontal,
			TargetLerpSpeedVertical,
			bSetNewMovementMode,
			MovementMode,
			bRestrictSpeedToExpected,
			PathOffsetCurve,
			TimeMappingCurve,
			VelocityOnFinishMode,
			SetVelocityOnFinish,
			ClampVelocityOnFinish,
			bDisableDestinationReachedInterrupt,
			ReachedDestinationDistance
		);
	}

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_ApplyRootMotionMoveToActorForce* ApplyRootMotionMoveToTargetDataActorForce(
		UGameplayAbility* OwningAbility,
		FName TaskInstanceName,
		FGameplayAbilityTargetDataHandle TargetDataHandle,
		int32 TargetDataIndex,
		int32 TargetActorIndex,
		FVector TargetLocationOffset,
		ERootMotionMoveToActorTargetOffsetType OffsetAlignment,
		float Duration,
		UCurveFloat* TargetLerpSpeedHorizontal,
		UCurveFloat* TargetLerpSpeedVertical,
		bool bSetNewMovementMode,
		EMovementMode MovementMode,
		bool bRestrictSpeedToExpected,
		UCurveVector* PathOffsetCurve,
		UCurveFloat* TimeMappingCurve,
		ERootMotionFinishVelocityMode VelocityOnFinishMode,
		FVector SetVelocityOnFinish,
		float ClampVelocityOnFinish,
		bool bDisableDestinationReachedInterrupt,
		float ReachedDestinationDistance = 50.0f)
	{
		return UAbilityTask_ApplyRootMotionMoveToActorForce::ApplyRootMotionMoveToTargetDataActorForce(
			OwningAbility,
			TaskInstanceName,
			TargetDataHandle,
			TargetDataIndex,
			TargetActorIndex,
			TargetLocationOffset,
			OffsetAlignment,
			Duration,
			TargetLerpSpeedHorizontal,
			TargetLerpSpeedVertical,
			bSetNewMovementMode,
			MovementMode,
			bRestrictSpeedToExpected,
			PathOffsetCurve,
			TimeMappingCurve,
			VelocityOnFinishMode,
			SetVelocityOnFinish,
			ClampVelocityOnFinish,
			bDisableDestinationReachedInterrupt,
			ReachedDestinationDistance
		);
	}

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_ApplyRootMotionMoveToForce* ApplyRootMotionMoveToForce(
		UGameplayAbility* OwningAbility,
		FName TaskInstanceName,
		FVector TargetLocation,
		float Duration,
		bool bSetNewMovementMode,
		EMovementMode MovementMode,
		bool bRestrictSpeedToExpected,
		UCurveVector* PathOffsetCurve,
		ERootMotionFinishVelocityMode VelocityOnFinishMode,
		FVector SetVelocityOnFinish,
		float ClampVelocityOnFinish)
	{
		return UAbilityTask_ApplyRootMotionMoveToForce::ApplyRootMotionMoveToForce(
			OwningAbility,
			TaskInstanceName,
			TargetLocation,
			Duration,
			bSetNewMovementMode,
			MovementMode,
			bRestrictSpeedToExpected,
			PathOffsetCurve,
			VelocityOnFinishMode,
			SetVelocityOnFinish,
			ClampVelocityOnFinish
		);
	}

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_ApplyRootMotionRadialForce* ApplyRootMotionRadialForce(
		UGameplayAbility* OwningAbility,
		FName TaskInstanceName,
		FVector Location,
		AActor* LocationActor,
		float Strength,
		float Duration,
		float Radius,
		bool bIsPush,
		bool bIsAdditive,
		bool bNoZForce,
		UCurveFloat* StrengthDistanceFalloff,
		UCurveFloat* StrengthOverTime,
		bool bUseFixedWorldDirection,
		FRotator FixedWorldDirection,
		ERootMotionFinishVelocityMode VelocityOnFinishMode,
		FVector SetVelocityOnFinish,
		float ClampVelocityOnFinish)
	{
		return UAbilityTask_ApplyRootMotionRadialForce::ApplyRootMotionRadialForce(
			OwningAbility,
			TaskInstanceName,
			Location,
			LocationActor,
			Strength,
			Duration,
			Radius,
			bIsPush,
			bIsAdditive,
			bNoZForce,
			StrengthDistanceFalloff,
			StrengthOverTime,
			bUseFixedWorldDirection,
			FixedWorldDirection,
			VelocityOnFinishMode,
			SetVelocityOnFinish,
			ClampVelocityOnFinish
		);
	}

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_MoveToLocation* MoveToLocation(
		UGameplayAbility* OwningAbility,
		FName TaskInstanceName,
		FVector Location,
		float Duration,
		UCurveFloat* OptionalInterpolationCurve,
		UCurveVector* OptionalVectorInterpolationCurve)
	{
		return UAbilityTask_MoveToLocation::MoveToLocation(
			OwningAbility,
			TaskInstanceName,
			Location,
			Duration,
			OptionalInterpolationCurve,
			OptionalVectorInterpolationCurve
		);
	}

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_NetworkSyncPoint* WaitNetSync(
		UGameplayAbility* OwningAbility,
		EAbilityTaskNetSyncType SyncType)
	{
		return UAbilityTask_NetworkSyncPoint::WaitNetSync(
			OwningAbility,
			SyncType
		);
	}

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_PlayAnimAndWait* CreatePlayAnimAndWaitProxy(
		UGameplayAbility* OwningAbility,
		FName TaskInstanceName,
		UAnimSequence* AnimSequence,
		FName SlotName = NAME_None,
		float BlendInTime = 0.25f,
		float BlendOutTime = 0.25f,
		float InPlayRate = 1.0f,
		float StartTimeSeconds = 0.0f,
		bool bStopWhenAbilityEnds = true,
		float AnimRootMotionTranslationScale = 1.0f,
		float InPlayCount = 1.0f)
	{
		return UAbilityTask_PlayAnimAndWait::CreatePlayAnimAndWaitProxy(
			OwningAbility,
			TaskInstanceName,
			AnimSequence,
			SlotName,
			BlendInTime,
			BlendOutTime,
			InPlayRate,
			StartTimeSeconds,
			bStopWhenAbilityEnds,
			AnimRootMotionTranslationScale,
			InPlayCount
		);
	}

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_Repeat* RepeatAction(
		UGameplayAbility* OwningAbility,
		float TimeBetweenActions,
		int32 TotalActionCount)
	{
		return UAbilityTask_Repeat::RepeatAction(
			OwningAbility,
			TimeBetweenActions,
			TotalActionCount
		);
	}

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_SpawnActor* SpawnActor(
		UGameplayAbility* OwningAbility,
		FGameplayAbilityTargetDataHandle TargetData,
		TSubclassOf<AActor> Class)
	{
		return UAbilityTask_SpawnActor::SpawnActor(
			OwningAbility,
			TargetData,
			Class
		);
	}

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_StartAbilityState* StartAbilityState(
		UGameplayAbility* OwningAbility,
		FName StateName,
		bool bEndCurrentState = true)
	{
		return UAbilityTask_StartAbilityState::StartAbilityState(
			OwningAbility,
			StateName,
			bEndCurrentState
		);
	}

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_VisualizeTargeting* VisualizeTargeting(
		UGameplayAbility* OwningAbility,
		TSubclassOf<AGameplayAbilityTargetActor> Class,
		FName TaskInstanceName,
		float Duration = -1.0f)
	{
		return UAbilityTask_VisualizeTargeting::VisualizeTargeting(
			OwningAbility,
			Class,
			TaskInstanceName,
			Duration
		);
	}

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_VisualizeTargeting* VisualizeTargetingUsingActor(
		UGameplayAbility* OwningAbility,
		AGameplayAbilityTargetActor* TargetActor,
		FName TaskInstanceName,
		float Duration = -1.0f)
	{
		return UAbilityTask_VisualizeTargeting::VisualizeTargetingUsingActor(
			OwningAbility,
			TargetActor,
			TaskInstanceName,
			Duration
		);
	}

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_WaitAbilityActivate* WaitForAbilityActivate(
		UGameplayAbility* OwningAbility,
		FGameplayTag WithTag,
		FGameplayTag WithoutTag,
		bool IncludeTriggeredAbilities = false,
		bool TriggerOnce = true)
	{
		return UAbilityTask_WaitAbilityActivate::WaitForAbilityActivate(
			OwningAbility,
			WithTag,
			WithoutTag,
			IncludeTriggeredAbilities,
			TriggerOnce
		);
	}

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_WaitAbilityActivate* WaitForAbilityActivateWithTagRequirements(
		UGameplayAbility* OwningAbility,
		FGameplayTagRequirements TagRequirements,
		bool IncludeTriggeredAbilities = false,
		bool TriggerOnce = true)
	{
		return UAbilityTask_WaitAbilityActivate::WaitForAbilityActivateWithTagRequirements(
			OwningAbility,
			TagRequirements,
			IncludeTriggeredAbilities,
			TriggerOnce
		);
	}

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_WaitAbilityActivate* WaitForAbilityActivate_Query(
		UGameplayAbility* OwningAbility,
		FGameplayTagQuery Query,
		bool IncludeTriggeredAbilities = false,
		bool TriggerOnce = true)
	{
		return UAbilityTask_WaitAbilityActivate::WaitForAbilityActivate_Query(
			OwningAbility,
			Query,
			IncludeTriggeredAbilities,
			TriggerOnce
		);
	}

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_WaitAbilityCommit* WaitForAbilityCommit(
		UGameplayAbility* OwningAbility,
		FGameplayTag WithTag,
		FGameplayTag WithoutTage,
		bool TriggerOnce = true)
	{
		return UAbilityTask_WaitAbilityCommit::WaitForAbilityCommit(
			OwningAbility,
			WithTag,
			WithoutTage,
			TriggerOnce
		);
	}

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_WaitAbilityCommit* WaitForAbilityCommit_Query(
		UGameplayAbility* OwningAbility,
		FGameplayTagQuery Query,
		bool TriggerOnce = true)
	{
		return UAbilityTask_WaitAbilityCommit::WaitForAbilityCommit_Query(
			OwningAbility,
			Query,
			TriggerOnce
		);
	}

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_WaitAttributeChange* WaitForAttributeChange(
		UGameplayAbility* OwningAbility,
		FGameplayAttribute Attribute,
		FGameplayTag WithSrcTag,
		FGameplayTag WithoutSrcTag,
		bool TriggerOnce = true,
		AActor* OptionalExternalOwner = nullptr)
	{
		return UAbilityTask_WaitAttributeChange::WaitForAttributeChange(
			OwningAbility,
			Attribute,
			WithSrcTag,
			WithoutSrcTag,
			TriggerOnce,
			OptionalExternalOwner
		);
	}

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_WaitAttributeChange* WaitForAttributeChangeWithComparison(
		UGameplayAbility* OwningAbility,
		FGameplayAttribute InAttribute,
		FGameplayTag InWithTag,
		FGameplayTag InWithoutTag,
		TEnumAsByte<EWaitAttributeChangeComparison::Type> InComparisonType,
		float InComparisonValue,
		bool TriggerOnce = true,
		AActor* OptionalExternalOwner = nullptr)
	{
		return UAbilityTask_WaitAttributeChange::WaitForAttributeChangeWithComparison(
			OwningAbility,
			InAttribute,
			InWithTag,
			InWithoutTag,
			InComparisonType,
			InComparisonValue,
			TriggerOnce,
			OptionalExternalOwner
		);
	}

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_WaitAttributeChangeRatioThreshold* WaitForAttributeChangeRatioThreshold(
		UGameplayAbility* OwningAbility,
		FGameplayAttribute AttributeNumerator,
		FGameplayAttribute AttributeDenominator,
		TEnumAsByte<EWaitAttributeChangeComparison::Type> ComparisonType,
		float ComparisonValue,
		bool bTriggerOnce,
		AActor* OptionalExternalOwner = nullptr)
	{
		return UAbilityTask_WaitAttributeChangeRatioThreshold::WaitForAttributeChangeRatioThreshold(
			OwningAbility,
			AttributeNumerator,
			AttributeDenominator,
			ComparisonType,
			ComparisonValue,
			bTriggerOnce,
			OptionalExternalOwner
		);
	}

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_WaitAttributeChangeThreshold* WaitForAttributeChangeThreshold(
		UGameplayAbility* OwningAbility,
		FGameplayAttribute Attribute,
		TEnumAsByte<EWaitAttributeChangeComparison::Type> ComparisonType,
		float ComparisonValue,
		bool bTriggerOnce,
		AActor* OptionalExternalOwner = nullptr)
	{
		return UAbilityTask_WaitAttributeChangeThreshold::WaitForAttributeChangeThreshold(
			OwningAbility,
			Attribute,
			ComparisonType,
			ComparisonValue,
			bTriggerOnce,
			OptionalExternalOwner
		);
	}

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_WaitCancel* WaitCancel(UGameplayAbility* OwningAbility)
	{
		return UAbilityTask_WaitCancel::WaitCancel(OwningAbility);
	}

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_WaitConfirm* WaitConfirm(UGameplayAbility* OwningAbility)
	{
		return UAbilityTask_WaitConfirm::WaitConfirm(OwningAbility);
	}

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_WaitConfirmCancel* WaitConfirmCancel(UGameplayAbility* OwningAbility)
	{
		return UAbilityTask_WaitConfirmCancel::WaitConfirmCancel(OwningAbility);
	}

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_WaitDelay* WaitDelay(UGameplayAbility* OwningAbility, float Time)
	{
		return UAbilityTask_WaitDelay::WaitDelay(OwningAbility, Time);
	}

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_WaitGameplayEffectApplied_Self* WaitGameplayEffectAppliedToSelf(
		UGameplayAbility* OwningAbility,
		const FGameplayTargetDataFilterHandle SourceFilter,
		FGameplayTagRequirements SourceTagRequirements,
		FGameplayTagRequirements TargetTagRequirements,
		FGameplayTagRequirements AssetTagRequirements,
		FGameplayTagRequirements GrantedTagRequirements,
		bool TriggerOnce = false,
		AActor* OptionalExternalOwner = nullptr,
		bool ListenForPeriodicEffect = false)
	{
		return UAbilityTask_WaitGameplayEffectApplied_Self::WaitGameplayEffectAppliedToSelf(
			OwningAbility,
			SourceFilter,
			SourceTagRequirements,
			TargetTagRequirements,
			AssetTagRequirements,
			GrantedTagRequirements,
			TriggerOnce,
			OptionalExternalOwner,
			ListenForPeriodicEffect
		);
	}

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_WaitGameplayEffectApplied_Self* WaitGameplayEffectAppliedToSelf_Query(
		UGameplayAbility* OwningAbility,
		const FGameplayTargetDataFilterHandle SourceFilter,
		FGameplayTagQuery SourceTagQuery,
		FGameplayTagQuery TargetTagQuery,
		FGameplayTagQuery AssetTagQuery,
		FGameplayTagQuery GrantedTagQuery,
		bool TriggerOnce = false,
		AActor* OptionalExternalOwner = nullptr,
		bool ListenForPeriodicEffect = false)
	{
		return UAbilityTask_WaitGameplayEffectApplied_Self::WaitGameplayEffectAppliedToSelf_Query(
			OwningAbility,
			SourceFilter,
			SourceTagQuery,
			TargetTagQuery,
			AssetTagQuery,
			GrantedTagQuery,
			TriggerOnce,
			OptionalExternalOwner,
			ListenForPeriodicEffect
		);
	}

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_WaitGameplayEffectApplied_Target* WaitGameplayEffectAppliedToTarget(
		UGameplayAbility* OwningAbility,
		const FGameplayTargetDataFilterHandle TargetFilter,
		FGameplayTagRequirements SourceTagRequirements,
		FGameplayTagRequirements TargetTagRequirements,
		FGameplayTagRequirements AssetTagRequirements,
		FGameplayTagRequirements GrantedTagRequirements,
		bool TriggerOnce = false,
		AActor* OptionalExternalOwner = nullptr,
		bool ListenForPeriodicEffects = false)
	{
		return UAbilityTask_WaitGameplayEffectApplied_Target::WaitGameplayEffectAppliedToTarget(
			OwningAbility,
			TargetFilter,
			SourceTagRequirements,
			TargetTagRequirements,
			AssetTagRequirements,
			GrantedTagRequirements,
			TriggerOnce,
			OptionalExternalOwner,
			ListenForPeriodicEffects
		);
	}

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_WaitGameplayEffectApplied_Target* WaitGameplayEffectAppliedToTarget_Query(
		UGameplayAbility* OwningAbility,
		const FGameplayTargetDataFilterHandle SourceFilter,
		FGameplayTagQuery SourceTagQuery,
		FGameplayTagQuery TargetTagQuery,
		FGameplayTagQuery AssetTagQuery,
		FGameplayTagQuery GrantedTagQuery,
		bool TriggerOnce = false,
		AActor* OptionalExternalOwner = nullptr,
		bool ListenForPeriodicEffect = false)
	{
		return UAbilityTask_WaitGameplayEffectApplied_Target::WaitGameplayEffectAppliedToTarget_Query(
			OwningAbility,
			SourceFilter,
			SourceTagQuery,
			TargetTagQuery,
			AssetTagQuery,
			GrantedTagQuery,
			TriggerOnce,
			OptionalExternalOwner,
			ListenForPeriodicEffect
		);
	}

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_WaitGameplayEffectBlockedImmunity* WaitGameplayEffectBlockedByImmunity(
		UGameplayAbility* OwningAbility,
		FGameplayTagRequirements SourceTagRequirements,
		FGameplayTagRequirements TargetTagRequirements,
		AActor* OptionalExternalTarget = nullptr,
		bool OnlyTriggerOnce = false)
	{
		return UAbilityTask_WaitGameplayEffectBlockedImmunity::WaitGameplayEffectBlockedByImmunity(
			OwningAbility,
			SourceTagRequirements,
			TargetTagRequirements,
			OptionalExternalTarget,
			OnlyTriggerOnce
		);
	}

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_WaitGameplayEffectRemoved* WaitForGameplayEffectRemoved(
		UGameplayAbility* OwningAbility,
		FActiveGameplayEffectHandle Handle)
	{
		return UAbilityTask_WaitGameplayEffectRemoved::WaitForGameplayEffectRemoved(
			OwningAbility,
			Handle
		);
	}

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_WaitGameplayEffectStackChange* WaitForGameplayEffectStackChange(
		UGameplayAbility* OwningAbility,
		FActiveGameplayEffectHandle Handle)
	{
		return UAbilityTask_WaitGameplayEffectStackChange::WaitForGameplayEffectStackChange(
			OwningAbility,
			Handle
		);
	}

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_WaitGameplayEvent* WaitGameplayEvent(
		UGameplayAbility* OwningAbility,
		FGameplayTag EventTag,
		AActor* OptionalExternalTarget = nullptr,
		bool OnlyTriggerOnce = false,
		bool OnlyMatchExact = true)
	{
		return UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(
			OwningAbility,
			EventTag,
			OptionalExternalTarget,
			OnlyTriggerOnce,
			OnlyMatchExact
		);
	}

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_WaitGameplayTagAdded* WaitGameplayTagAdd(
		UGameplayAbility* OwningAbility,
		FGameplayTag Tag,
		AActor* InOptionalExternalTarget = nullptr,
		bool OnlyTriggerOnce = false)
	{
		return UAbilityTask_WaitGameplayTagAdded::WaitGameplayTagAdd(
			OwningAbility,
			Tag,
			InOptionalExternalTarget,
			OnlyTriggerOnce
		);
	}

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_WaitGameplayTagRemoved* WaitGameplayTagRemove(
		UGameplayAbility* OwningAbility,
		FGameplayTag Tag,
		AActor* InOptionalExternalTarget = nullptr,
		bool OnlyTriggerOnce = false)
	{
		return UAbilityTask_WaitGameplayTagRemoved::WaitGameplayTagRemove(
			OwningAbility,
			Tag,
			InOptionalExternalTarget,
			OnlyTriggerOnce
		);
	}
	//
	// UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	// static UAbilityTask_WaitGameplayTagCountChanged* WaitGameplayTagCountChange_AS(
	// 	UGameplayAbility* OwningAbility,
	// 	FGameplayTag Tag,
	// 	AActor* InOptionalExternalTarget = nullptr)
	// {
	// 	return UAbilityTask_WaitGameplayTagCountChanged::WaitGameplayTagCountChange(
	// 		OwningAbility,
	// 		Tag,
	// 		InOptionalExternalTarget
	// 	);
	// }

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_WaitGameplayTagQuery* WaitGameplayTagQuery(
		UGameplayAbility* OwningAbility,
		const FGameplayTagQuery TagQuery,
		const AActor* InOptionalExternalTarget = nullptr,
		const EWaitGameplayTagQueryTriggerCondition TriggerCondition = EWaitGameplayTagQueryTriggerCondition::WhenTrue,
		const bool bOnlyTriggerOnce = false)
	{
		return UAbilityTask_WaitGameplayTagQuery::WaitGameplayTagQuery(
			OwningAbility,
			TagQuery,
			InOptionalExternalTarget,
			TriggerCondition,
			bOnlyTriggerOnce
		);
	}

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_WaitInputPress* WaitInputPress(
		UGameplayAbility* OwningAbility,
		bool bTestAlreadyPressed = false)
	{
		return UAbilityTask_WaitInputPress::WaitInputPress(
			OwningAbility,
			bTestAlreadyPressed
		);
	}

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_WaitInputRelease* WaitInputRelease(
		UGameplayAbility* OwningAbility,
		bool bTestAlreadyReleased = false)
	{
		return UAbilityTask_WaitInputRelease::WaitInputRelease(
			OwningAbility,
			bTestAlreadyReleased
		);
	}

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_WaitMovementModeChange* CreateWaitMovementModeChange(
		UGameplayAbility* OwningAbility,
		EMovementMode NewMode)
	{
		return UAbilityTask_WaitMovementModeChange::CreateWaitMovementModeChange(
			OwningAbility,
			NewMode
		);
	}

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_WaitOverlap* WaitForOverlap(UGameplayAbility* OwningAbility)
	{
		return UAbilityTask_WaitOverlap::WaitForOverlap(OwningAbility);
	}

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_WaitTargetData* WaitTargetData(
		UGameplayAbility* OwningAbility,
		FName TaskInstanceName,
		TEnumAsByte<EGameplayTargetingConfirmation::Type> ConfirmationType,
		TSubclassOf<AGameplayAbilityTargetActor> Class)
	{
		return UAbilityTask_WaitTargetData::WaitTargetData(
			OwningAbility,
			TaskInstanceName,
			ConfirmationType,
			Class
		);
	}

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_WaitTargetData* WaitTargetDataUsingActor(
		UGameplayAbility* OwningAbility,
		FName TaskInstanceName,
		TEnumAsByte<EGameplayTargetingConfirmation::Type> ConfirmationType,
		AGameplayAbilityTargetActor* TargetActor)
	{
		return UAbilityTask_WaitTargetData::WaitTargetDataUsingActor(
			OwningAbility,
			TaskInstanceName,
			ConfirmationType,
			TargetActor
		);
	}

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_WaitVelocityChange* CreateWaitVelocityChange(
		UGameplayAbility* OwningAbility,
		FVector Direction,
		float MinimumMagnitude)
	{
		return UAbilityTask_WaitVelocityChange::CreateWaitVelocityChange(
			OwningAbility,
			Direction,
			MinimumMagnitude
		);
	}
	
	UFUNCTION(ScriptCallable, Category = "Ability|Tasks", meta = (ScriptName="PlayMontageAndWaitWithNotify"))
	static UNeonAbilityTask_PlayMontageAndWaitWithNotify* CreatePlayMontageAndWaitProxy(
		UGameplayAbility* OwningAbility,
		FName TaskInstanceName,
		UAnimMontage* MontageToPlay,
		float Rate = 1.f,
		FName StartSection = NAME_None,
		bool bStopWhenAbilityEnds = true,
		float AnimRootMotionTranslationScale = 1.f,
		float StartTimeSeconds = 0.f,
		bool bAllowInterruptAfterBlendOut = false)
	{
		return UNeonAbilityTask_PlayMontageAndWaitWithNotify::CreatePlayMontageAndWaitProxy(
			OwningAbility,
			TaskInstanceName,
			MontageToPlay,
			Rate,
			StartSection,
			bStopWhenAbilityEnds,
			AnimRootMotionTranslationScale,
			StartTimeSeconds,
			bAllowInterruptAfterBlendOut
		);
	}
};
