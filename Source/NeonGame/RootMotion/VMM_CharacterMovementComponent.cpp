// Copyright 2021-2022 yeqing. All Rights Reserved.


#include "RootMotion/VMM_CharacterMovementComponent.h"
#include "RootMotion/VMM_Character.h"
#include "Kismet/KismetMathLibrary.h"
#include "DrawDebugHelpers.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Kismet/KismetStringLibrary.h"
#include "RootMotion/VMM_Library.h"
#include "GameFramework/GameNetworkManager.h"
#include "GameFramework/Controller.h"

UVMM_CharacterMovementComponent::UVMM_CharacterMovementComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
#if 0
	//NavAgentProps.bCanCrouch = true;
	//NavAgentProps.bCanFly = true;

	//SetCrouchedHalfHeight(60.f);
	NetworkBlendRootMotionClientCorrectionDistance = 200.f;

	//bCanWalkOffLedgesWhenCrouching = true;

	//RotationRate.Yaw = 5.f;
	//bUseControllerDesiredRotation = true;
	//bAllowPhysicsRotationDuringAnimRootMotion = true;
#endif
}
