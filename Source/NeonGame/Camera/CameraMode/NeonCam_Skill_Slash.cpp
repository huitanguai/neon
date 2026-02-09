// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonCam_Skill_Slash.h"
#include "TimerManager.h"
#include "Engine/World.h"

void UNeonCam_Skill_Slash::UpdateCamera(class AActor* ViewTarget, UCineCameraComponent* CineCamComp, float DeltaTime,
                                        struct FTViewTarget& OutVT)
{
	Super::UpdateCamera(ViewTarget, CineCamComp, DeltaTime, OutVT);
}

void UNeonCam_Skill_Slash::OnBecomeActive(AActor* ViewTarget, UNeonCameraMode* PreviouslyActiveMode)
{
	Super::OnBecomeActive(ViewTarget, PreviouslyActiveMode);
}

void UNeonCam_Skill_Slash::OnRemovedFromStack()
{
	Super::OnRemovedFromStack();

	CurrentTime = 0.f;
}

void UNeonCam_Skill_Slash::CameraShakeNotify(FTimerHandle& TimerHandle,ECameraEffectType EffectType,UCurveBase* Curve,float TimeStamp)
{
	Super::CameraShakeNotify(TimerHandle,EffectType,Curve,TimeStamp);
}
