// Fill out your copyright notice in the Description page of Project Settings.


#include "GameplayAbilityTargetActor_Preplace.h"
#include "DrawDebugHelpers.h"
#include "AbilitySystem/TargetData/GameplayAbilityTargetData_Preplace.h"

void AGameplayAbilityTargetActor_Preplace::Tick(float DeltaTime)
{
	// very temp - do a mostly hardcoded trace from the source actor
	if (SourceActor && SourceActor->GetLocalRole() != ENetRole::ROLE_SimulatedProxy)
	{
		FHitResult HitResult = PerformTrace(SourceActor);
		FVector EndPoint = HitResult.Component.IsValid() ? HitResult.ImpactPoint : HitResult.TraceEnd;

#if ENABLE_DRAW_DEBUG
		if (bDebug)
		{
			DrawDebugLine(GetWorld(), SourceActor->GetActorLocation(), EndPoint, FColor::Green, false);
			DrawDebugSphere(GetWorld(), EndPoint, 16, 10, FColor::Green, false);
		}
#endif // ENABLE_DRAW_DEBUG

		FRotator NewRotation = FRotator(0.f, (EndPoint - SourceActor->GetActorLocation()).Rotation().Yaw, 0);
		SetActorLocationAndRotation(EndPoint, NewRotation);
	}
}

void AGameplayAbilityTargetActor_Preplace::ConfirmTargetingAndContinue()
{
	check(ShouldProduceTargetData());
	if (SourceActor)
	{
		bDebug = false;
		FHitResult HitResult = PerformTrace(SourceActor);
		FVector EndPoint = HitResult.Component.IsValid() ? HitResult.ImpactPoint : HitResult.TraceEnd;
		FRotator NewRotation = FRotator(0.f, (EndPoint - SourceActor->GetActorLocation()).Rotation().Yaw, 0);
		FGameplayAbilityTargetDataHandle Handle = FGameplayAbilityTargetData_Preplace::MakeTargetDataHandle(HitResult,NewRotation);
		TargetDataReadyDelegate.Broadcast(Handle);
	}
}
