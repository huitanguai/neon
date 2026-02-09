// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonCameraModifier_CameraShake.h"

#include "NeonCameraShake.h"
#include "Camera/CameraShakeSourceComponent.h"
#include "Character/CharacterComponent/Camera/NeonCameraData.h"

UNeonCameraModifier_CameraShake::UNeonCameraModifier_CameraShake(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	CurrentHighestPriority = -1;
}

int32 UNeonCameraModifier_CameraShake::GetShakePriority(const UCameraShakeBase* Shake)
{
	if (const UNeonCameraShake* NeonShake = Cast<UNeonCameraShake>(Shake))
	{
		return NeonShake->ShakePriority;
	}
	return 0;
}

void UNeonCameraModifier_CameraShake::UpdateCurrentHighestPriority()
{
	CurrentHighestPriority = -1;
	for (const FActiveCameraShakeInfo& ShakeInfo : ActiveShakes)
	{
		if (ShakeInfo.ShakeInstance)
		{
			CurrentHighestPriority = FMath::Max(CurrentHighestPriority, GetShakePriority(ShakeInfo.ShakeInstance));
		}
	}
}

UCameraShakeBase* UNeonCameraModifier_CameraShake::AddCameraShake(TSubclassOf<UCameraShakeBase> NewShake,
                                                                  const FAddCameraShakeParams& Params)
{
	UCameraShakeBase* NewShakeInstance = Super::AddCameraShake(NewShake, Params);

	if (NewShakeInstance)
	{
		int32 NewShakePriority = GetShakePriority(NewShakeInstance);

		if (CurrentHighestPriority > NewShakePriority)
		{
			RemoveCameraShake(NewShakeInstance, true);
			return nullptr;
		}

		if (NewShakePriority > CurrentHighestPriority)
		{
			TArray<UCameraShakeBase*> ShakesToRemove;
			for (const FActiveCameraShakeInfo& ShakeInfo : ActiveShakes)
			{
				if (ShakeInfo.ShakeInstance &&
					GetShakePriority(ShakeInfo.ShakeInstance) < NewShakePriority)
				{
					ShakesToRemove.Add(ShakeInfo.ShakeInstance);
				}
			}

			for (UCameraShakeBase* ShakeToRemove : ShakesToRemove)
			{
				RemoveCameraShake(ShakeToRemove, true);
			}
		}

		CurrentHighestPriority = FMath::Max(CurrentHighestPriority, NewShakePriority);
	}

	return NewShakeInstance;
}

bool UNeonCameraModifier_CameraShake::ModifyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV)
{
	UCameraModifier::ModifyCamera(DeltaTime, InOutPOV);

	if (Alpha <= 0.f)
	{
		return false;
	}

	UpdateCurrentHighestPriority();

	if (ActiveShakes.Num() > 0)
	{
		for (FActiveCameraShakeInfo& ShakeInfo : ActiveShakes)
		{
			if (ShakeInfo.ShakeInstance &&
				GetShakePriority(ShakeInfo.ShakeInstance) == CurrentHighestPriority)
			{
				float CurShakeAlpha = Alpha;
				if (ShakeInfo.ShakeSource.IsValid())
				{
					const UCameraShakeSourceComponent* SourceComponent = ShakeInfo.ShakeSource.Get();
					const float AttenuationFactor = SourceComponent->GetAttenuationFactor(InOutPOV.Location);
					CurShakeAlpha *= AttenuationFactor;
				}

				ShakeInfo.ShakeInstance->UpdateAndApplyCameraShake(DeltaTime, CurShakeAlpha, InOutPOV);
			}
		}

		for (int32 i = ActiveShakes.Num() - 1; i >= 0; i--)
		{
			FActiveCameraShakeInfo ShakeInfo = ActiveShakes[i];
			if (ShakeInfo.ShakeInstance == nullptr ||
				ShakeInfo.ShakeInstance->IsFinished() ||
				ShakeInfo.ShakeSource.IsStale())
			{
				if (ShakeInfo.ShakeInstance)
				{
					ShakeInfo.ShakeInstance->TeardownShake();
				}
				ActiveShakes.RemoveAt(i, 1);
				SaveShakeInExpiredPoolIfPossible(ShakeInfo);
			}
		}
	}
	return false;
}
