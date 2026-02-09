// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonTrainCarriageBase.h"

#include "DataRegistryId.h"
#include "DataRegistrySubsystem.h"
#include "Player/NeonHeroSkillDefine.h"


ANeonTrainCarriageBase::ANeonTrainCarriageBase(): CarriagePlayerUID(-1)
{
	PrimaryActorTick.bCanEverTick = true;
}


void ANeonTrainCarriageBase::BeginPlay()
{
	Super::BeginPlay();

	TArray<UPrimitiveComponent*> AllChildComponents;
	GetComponents<UPrimitiveComponent>(AllChildComponents);
	for (UPrimitiveComponent* Component : AllChildComponents)
	{
		if (Component)
		{
			Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Component->SetGenerateOverlapEvents(false);
		}
	}
}

void ANeonTrainCarriageBase::OnUpdateTrainCarriageData_Implementation(const int64 PlayerUID, int32 NewUltimateSkillID)
{
}

UUltimateTrainCameraConfig* ANeonTrainCarriageBase::GetCarriageAnimDataConfig() const
{
	FDataRegistryId RegistryId("UltimateSkillData", FName(FString::FromInt(UltimateSkillID)));
	if (const FNeonUltimateSkillData* NeonUltimateSkillData = UDataRegistrySubsystem::Get()->GetCachedItem<FNeonUltimateSkillData>(RegistryId))
	{
		if (UUltimateTrainCameraConfig* TrainCameraConfig = NeonUltimateSkillData->OverrideCameraAnim.LoadSynchronous())
		{
			return TrainCameraConfig;
		}
	}
	return CameraAnimConfig;
}

void ANeonTrainCarriageBase::OnReadyForLaunch(const FTrainLaunchPolicyInstanceHandle& NewPolicyInstanceHandle)
{
	PolicyInstanceHandle = NewPolicyInstanceHandle;
	BP_OnReadyForLaunch();
}

void ANeonTrainCarriageBase::OnInstanceLaunch(AUltimateLaunchInstanceBase* Instance, int32 LaunchIndex)
{
	BP_OnInstanceLaunch(Instance, LaunchIndex);
}

void ANeonTrainCarriageBase::OnLaunchEnd()
{
	BP_OnLaunchEnd();
}

UNeonUltimateLaunchPolicyBase* ANeonTrainCarriageBase::GetCurrentPolicyInstance() const
{
	if (PolicyInstanceHandle.HandleIsValid())
	{
		return PolicyInstanceHandle.GetInstanceItem()->GetInstance();
	}
	return nullptr;
}

void ANeonTrainCarriageBase::BP_OnLaunchEnd_Implementation()
{
}

void ANeonTrainCarriageBase::BP_OnReadyForLaunch_Implementation()
{
}

void ANeonTrainCarriageBase::BP_OnInstanceLaunch_Implementation(AUltimateLaunchInstanceBase* Instance, int32 LaunchIndex)
{
}

USceneComponent* ANeonTrainCarriageBase::GetSKMComp_Implementation()
{
	return GetRootComponent();	
}
