// Fill out your copyright notice in the Description page of Project Settings.


#include "AbilityTargetActor_TopDown.h"
#include "Camera/CameraMode/NeonCam_TopDown.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"

AAbilityTargetActor_TopDown::AAbilityTargetActor_TopDown()
{
	//PrimaryActorTick.bCanEverTick = false;
}

FHitResult AAbilityTargetActor_TopDown::PerformTrace(AActor* InSourceActor)
{
	if (APlayerController* LocalController = UGameplayStatics::GetPlayerController(InSourceActor,0))
	{
		FHitResult MouseHitResult;
		LocalController->GetHitResultUnderCursorByChannel(UEngineTypes::ConvertToTraceType(ECollisionChannel::ECC_Camera),false,MouseHitResult);

		const FVector PreviewPoint = AdjustPointForMinDistance(MouseHitResult.Location);

		const bool PointIsValid = MouseHitResult.bBlockingHit && CheckPointIsValid(PreviewPoint);
		
		if (AGameplayAbilityWorldReticle* LocalReticleActor = ReticleActor.Get())
		{
			LocalReticleActor->SetIsTargetValid(PointIsValid);
			LocalReticleActor->SetActorLocation(PreviewPoint);
		}
		MouseHitResult.Location = PreviewPoint;
		MouseHitResult.ImpactPoint = PreviewPoint;
		MouseHitResult.TraceEnd = PreviewPoint;
		LastPreviewHitResult = MouseHitResult;
		return MouseHitResult;
	}
	return FHitResult(); 
}

void AAbilityTargetActor_TopDown::ConfirmTargeting()
{
	Super::ConfirmTargeting();
}

void AAbilityTargetActor_TopDown::ConfirmTargetingAndContinue()
{
	if (!LastPreviewHitResult.bBlockingHit)
	{
		return;
	}

	const FVector FinalPoint = AdjustPointForMinDistance(LastPreviewHitResult.Location);

	if (CheckPointIsValid(FinalPoint))
	{
		AllPoint.Add(FinalPoint);
		LastPreviewHitResult.Location = FinalPoint;
		LastPreviewHitResult.ImpactPoint = FinalPoint;
		LastPreviewHitResult.TraceEnd = FinalPoint;
		TargetDataReadyDelegate.Broadcast(MakeTargetData(LastPreviewHitResult));
	}
}

FVector AAbilityTargetActor_TopDown::AdjustPointForMinDistance(const FVector& InPoint) const
{
	if (!bEnableMinDistanceClamp || AllPoint.Num() == 0)
	{
		return InPoint;
	}

	FVector AdjustedPoint = InPoint;
	for (const FVector& ExistingPoint : AllPoint)
	{
		const float Dist = (AdjustedPoint - ExistingPoint).Size();
		if (Dist < MinDistance)
		{
			FVector Dir = (AdjustedPoint - ExistingPoint).GetSafeNormal();
			if (Dir.IsNearlyZero() && IsValid(SourceActor))
			{
				Dir = (ExistingPoint - SourceActor->GetActorLocation()).GetSafeNormal();
			}
			AdjustedPoint = ExistingPoint + Dir * MinDistance;
		}
	}

	return AdjustedPoint;
}

bool AAbilityTargetActor_TopDown::CheckPointIsValid(const FVector& InPoint) const
{
	if (AllPoint.Num() > 0)
	{
		if ((AllPoint.Last()-InPoint).Size() > MaxRange)
		{
			return  false;
		}
	}
	else
	{
		if (!IsValid(SourceActor))
		{
			return  false;
		}
		if ((SourceActor->GetActorLocation()-InPoint).Size() > MaxRange)
		{
			return  false;
		}
	}
	return true;
}
