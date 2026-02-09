// Fill out your copyright notice in the Description page of Project Settings.


#include "Base/Hit/NeonDismemberPartAnimInstance.h"
#include "Runtime/Core/Public/Async/ParallelFor.h"
#include "TimerManager.h"
#include "Components/SkeletalMeshComponent.h"
#include "Base/Hit/NeonDismemberPart.h"

UNeonDismemberPartAnimInstance::UNeonDismemberPartAnimInstance(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	IsEnablePhys = false;
}

void UNeonDismemberPartAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	// On update check if the reference Snapshot is valid, if it's valid apply it to the skeletal mesh
	ANeonDismemberPart* DismemberPart = Cast<ANeonDismemberPart>(GetOwningActor());
	if (!IsEnablePhys && DismemberPart != nullptr && Detached_Snapshot.bIsValid)
	{
		DismemberPart->OnAnimInstanceInited();
		IsEnablePhys = true;
	}
}
