#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraManager/NeonCameraMode.h"
#include "NeonCam_Death.generated.h"

/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonCam_Death : public UNeonCameraMode
{
	GENERATED_BODY()
	
	virtual void UpdateCamera(class AActor* ViewTarget, UCineCameraComponent* CineCamComp, float DeltaTime, struct FTViewTarget& OutVT) override;
	virtual void OnBecomeActive(AActor* ViewTarget, UNeonCameraMode* PreviouslyActiveMode) override;

private:
	bool bDoOnce = true;
	FMinimalViewInfo DeathPOV;
};
