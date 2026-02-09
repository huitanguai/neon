// Fill out your copyright notice in the Description page of Project Settings.

#include "NeonMissileCameraRig.h"
#include "CustomUltimateTrainCameraLogicBase.h"

void UCustomUltimateTrainCameraLogicBase::OnCalculatedCameraTransform_Implementation(float CurrentTime, FTransform& PreCameraTransform)
{
	
}

void UCustomUltimateTrainCameraLogicBase::Init(ANeonMissileCameraRig* InCameraRigActor)
{
	CameraRigActor = MakeWeakObjectPtr(InCameraRigActor);
}

FTrainLaunchPolicyInstanceHandle UCustomUltimateTrainCameraLogicBase::GetOwnerPolicyInstanceHandle() const
{
	if (CameraRigActor.IsValid())
	{
		return CameraRigActor->PolicyInstanceHandle;
	}
	return {};
}
