// Fill out your copyright notice in the Description page of Project Settings.

#include "NeonGameplayAbility_Advance.h"

#include "KismetTraceUtils.h"
#include "Abilities/Tasks/AbilityTask_ApplyRootMotionMoveToActorForce.h"
#include "Abilities/Tasks/AbilityTask_ApplyRootMotionMoveToForce.h"
#include "Abilities/Tasks/AbilityTask_MoveToLocation.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "AbilitySystem/Abilities/Tasks/NeonAbilityTask_PlayMontageAndWaitWithNotify.h"
#include "Destroyable/AIChargeActor.h"
#include "Kismet/KismetMathLibrary.h"



void UNeonGameplayAbility_Advance::ActivateTask_PlayMontageAndWait(UAbilityTask_PlayMontageAndWait* Task)
{
	Task->ReadyForActivation();
}

void UNeonGameplayAbility_Advance::ActivateTask_MoveToLocation(UAbilityTask_MoveToLocation* Task)
{
	Task->ReadyForActivation();
}

FRotator UNeonGameplayAbility_Advance::FindLookAtRotation_AS(const FVector& Start, const FVector& Target)
{
	return UKismetMathLibrary::FindLookAtRotation(Start, Target);
}

TArray<ACharacter*> UNeonGameplayAbility_Advance::SpawnDamageTraceCollision(const FVector& Start,const float& Radius, bool bIsDrawCollision )
{
	
	TArray<AActor*> DamagedCharacters;
	
	FCollisionObjectQueryParams ObjectParams(FCollisionObjectQueryParams::DefaultObjectQueryParam);
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);
	
	FCollisionShape CollisionShape;
	CollisionShape.SetSphere(Radius);
	
	FCollisionQueryParams Params(FName(TEXT("Sweep")),true);
	
	
	TArray<TEnumAsByte<EObjectTypeQuery> >  ObjectTypes;
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_Pawn));

	
	UKismetSystemLibrary::SphereOverlapActors(GetWorld(),Start,Radius,ObjectTypes,ACharacter::StaticClass(),TArray<AActor*>(),DamagedCharacters);

#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
	if (bIsDrawCollision)
	{
		TArray<FHitResult> HitResult;
		DrawDebugSphereTraceMulti(GetWorld(),Start,Start+FVector(0.f,0.f,1.f),Radius,EDrawDebugTrace::ForDuration,false,HitResult,FLinearColor::Yellow,FLinearColor::Red,5.f);
	}
#endif
	
	TArray<ACharacter*> FinalDamagedCharacters;
	
	for (auto& OutHit : DamagedCharacters)
	{
		FHitResult TempHit;
		FCollisionQueryParams Param ;
		Param.AddIgnoredActor(GetOwningActorFromActorInfo());
		Param.AddIgnoredActor(UGameplayStatics::GetActorOfClass(GetWorld(),AAIChargeActor::StaticClass()));
		
		bool bHit = GetWorld()->LineTraceSingleByChannel(TempHit,Start,OutHit->GetActorLocation(),ECollisionChannel::ECC_Visibility,Param);
		
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
		if (bIsDrawCollision)
		{
			DrawDebugLine(GetWorld(),Start,OutHit->GetActorLocation(),FColor::Yellow,false,10.f);
		}
#endif
		
		if (Cast<ANeonCharacterBase>(TempHit.GetActor()))
		{
			FinalDamagedCharacters.AddUnique(Cast<ACharacter>(TempHit.GetActor()));
		}
	}
	
	return FinalDamagedCharacters;
}

UNeonAbilityTask_PlayMontageAndWaitWithNotify* UNeonGameplayAbility_Advance::CreatePlayMontageAndWait_AS(
	UGameplayAbility* OwningAbility, FName TaskInstanceName, UAnimMontage* MontageToPlay, float Rate,
	FName StartSection, bool bStopWhenAbilityEnds, float AnimRootMotionTranslationScale, float StartTimeSeconds,
	bool bAllowInterruptAfterBlendOut)
{
	UNeonAbilityTask_PlayMontageAndWaitWithNotify* NotifyTask = UNeonAbilityTask_PlayMontageAndWaitWithNotify::CreatePlayMontageAndWaitProxy(
		OwningAbility,TaskInstanceName,MontageToPlay,Rate,StartSection,bStopWhenAbilityEnds,
		AnimRootMotionTranslationScale,StartTimeSeconds,bAllowInterruptAfterBlendOut);
	
	if (NotifyTask)
	{
		//Notify->Activate();
		return NotifyTask;
	}

	return nullptr;
}

UAbilityTask_ApplyRootMotionMoveToActorForce* UNeonGameplayAbility_Advance::ApplyRootMotionMoveToActorForce_AS(
	UGameplayAbility* OwningAbility, FName TaskInstanceName, AActor* TargetActor, FVector TargetLocationOffset,
	ERootMotionMoveToActorTargetOffsetType OffsetAlignment, float Duration, UCurveFloat* TargetLerpSpeedHorizontal,
	UCurveFloat* TargetLerpSpeedVertical, bool bSetNewMovementMode, EMovementMode MovementMode,
	bool bRestrictSpeedToExpected, UCurveVector* PathOffsetCurve, UCurveFloat* TimeMappingCurve,
	ERootMotionFinishVelocityMode VelocityOnFinishMode, FVector SetVelocityOnFinish, float ClampVelocityOnFinish,
	bool bDisableDestinationReachedInterrupt, float ReachedDestinationDistance)
{

	return UAbilityTask_ApplyRootMotionMoveToActorForce::ApplyRootMotionMoveToActorForce(
		OwningAbility,TaskInstanceName,TargetActor,TargetLocationOffset,OffsetAlignment,Duration,TargetLerpSpeedHorizontal,
		TargetLerpSpeedVertical,bSetNewMovementMode,MovementMode,bRestrictSpeedToExpected,PathOffsetCurve,TimeMappingCurve,
		VelocityOnFinishMode,SetVelocityOnFinish,ClampVelocityOnFinish,bDisableDestinationReachedInterrupt,ReachedDestinationDistance);
	
}

UAbilityTask_ApplyRootMotionMoveToForce* UNeonGameplayAbility_Advance::ApplyRootMotionMoveToForce_AS(
	UGameplayAbility* OwningAbility, FName TaskInstanceName, FVector TargetLocation, float Duration,
	bool bSetNewMovementMode, EMovementMode MovementMode, bool bRestrictSpeedToExpected, UCurveVector* PathOffsetCurve,
	ERootMotionFinishVelocityMode VelocityOnFinishMode, FVector SetVelocityOnFinish, float ClampVelocityOnFinish)
{

	return UAbilityTask_ApplyRootMotionMoveToForce::ApplyRootMotionMoveToForce(
		OwningAbility,TaskInstanceName,TargetLocation,Duration,bSetNewMovementMode,
		MovementMode,bRestrictSpeedToExpected,PathOffsetCurve,VelocityOnFinishMode,
		SetVelocityOnFinish,ClampVelocityOnFinish);
	
}





