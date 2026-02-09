#include "NeonCam_Death.h"

#include "GameFramework/Character.h"

void UNeonCam_Death::UpdateCamera(class AActor* ViewTarget, UCineCameraComponent* CineCamComp, float DeltaTime, struct FTViewTarget& OutVT)
{
	Super::UpdateCamera(ViewTarget, CineCamComp, DeltaTime, OutVT);
	if (bDoOnce)
	{
		if (Cast<ACharacter>(ViewTarget))
		{
			DeathPOV = OutVT.POV;
			bDoOnce = false;
		}
	}
	OutVT.POV = DeathPOV;
}

void UNeonCam_Death::OnBecomeActive(AActor* ViewTarget, UNeonCameraMode* PreviouslyActiveMode)
{
	Super::OnBecomeActive(ViewTarget, PreviouslyActiveMode);
	bDoOnce = true;
}
