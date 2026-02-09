// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonSkillBase_TopDownSkill.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "AbilitySystem/TargetActor/AbilityTargetActor_TopDown.h"
#include "Camera/CameraManager/NeonCameraMode.h"
#include "Camera/CameraMode/NeonCam_TopDown.h"
#include "Character/LyraCharacter.h"
#include "Engine/LocalPlayer.h"
#include "Kismet/GameplayStatics.h"
#include "Player/LyraPlayerController.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"

UNeonSkillBase_TopDownSkill::UNeonSkillBase_TopDownSkill()
{
	CooldownPolicy = EAbilityCooldownPolicy::CustomCooldown;
	CostPolicy = EAbilityCostPolicy::CustomCost;
}

void UNeonSkillBase_TopDownSkill::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
                                                  const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	
	if (AAbilityTargetActor_TopDown* TargetActor_TopDown = Cast<AAbilityTargetActor_TopDown>(TargetActorInstance))
	{
		TargetActor_TopDown->MaxRange = BeaconConfig.MaxRange;
		TargetActor_TopDown->bEnableMinDistanceClamp = bEnableMinDistanceClamp;
		TargetActor_TopDown->MinDistance = MinDistance;
	}
	BindInput();


	if (IsLocallyControlled())
	{
		if (APlayerController* PlayerController = UGameplayStatics::GetPlayerController(GetWorld(), 0))
		{
			int32 SizeX;
			int32 SizeY;
			PlayerController->GetViewportSize(SizeX,SizeY);
			PlayerController->SetMouseLocation(SizeX/2,SizeY/2);
		}
	}
}

void UNeonSkillBase_TopDownSkill::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
	
	RemoveInputBind();
	//InitCameraModeInstance();
}

void UNeonSkillBase_TopDownSkill::OnMarkTargetDataCompleted(const FGameplayAbilityTargetDataHandle& Data)
{
	Super::OnMarkTargetDataCompleted(Data);
	if (K2_HasAuthority())
	{
		K2_CommitAbility();
	}
}

void UNeonSkillBase_TopDownSkill::BindInput()
{
	if (!IsLocallyControlled())
	{
		return;
	}
	if (IsValid(GetLyraPlayerControllerFromActorInfo()) && GetLyraCharacterFromActorInfo())
	{
		if (ULocalPlayer* LocalPlayer = GetLyraPlayerControllerFromActorInfo()->GetLocalPlayer())
		{
			if (UEnhancedInputLocalPlayerSubsystem* InputSystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
			{
				InputSystem->AddMappingContext(InputMappingContext,2);
			}
		}
		if (UEnhancedInputComponent* InputComponent = GetLyraCharacterFromActorInfo()->FindComponentByClass<UEnhancedInputComponent>())
		{
			RightClickBindHandle = InputComponent->BindAction(MouseRightClickAction,ETriggerEvent::Triggered,this,&ThisClass::Input_MouseRightClick).GetHandle();
			WheelInputBindHandle = InputComponent->BindAction(MouseWheelAction,ETriggerEvent::Triggered,this,&ThisClass::Input_MouseWheel).GetHandle();
		}
	}
}

void UNeonSkillBase_TopDownSkill::RemoveInputBind()
{
	if (!IsLocallyControlled())
	{
		return;
	}
	if (IsValid(GetLyraPlayerControllerFromActorInfo()) && GetLyraCharacterFromActorInfo())
	{
		if (ULocalPlayer* LocalPlayer = GetLyraPlayerControllerFromActorInfo()->GetLocalPlayer())
		{
			if (UEnhancedInputLocalPlayerSubsystem* InputSystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
			{
				InputSystem->RemoveMappingContext(InputMappingContext);
			}
		}
		if (UEnhancedInputComponent* InputComponent = GetLyraCharacterFromActorInfo()->FindComponentByClass<UEnhancedInputComponent>())
		{
			InputComponent->RemoveBindingByHandle(RightClickBindHandle);
			InputComponent->RemoveBindingByHandle(WheelInputBindHandle);
		}
	}
}

void UNeonSkillBase_TopDownSkill::InitCameraModeInstance()
{
	if (UNeonCameraMode* CameraMode = UNeonBlueprintFunctionLibrary::GetOrCreateCameraModeInstance(GetWorld(),TopDownCameraModeClass, GetLyraCharacterFromActorInfo()))
	{
		TopDownCameraModeInstance = Cast<UNeonCam_TopDown>(CameraMode);
	}
}

void UNeonSkillBase_TopDownSkill::Input_MouseRightClick(const FInputActionValue& InputValue)
{
	bool IsEnd = InputValue.Get<bool>();
	if (!TopDownCameraModeInstance.IsValid())
	{
		InitCameraModeInstance();
	}
	if (TopDownCameraModeInstance.IsValid())
	{
		TopDownCameraModeInstance->RotationYawFollowController(IsEnd);
	}
}

void UNeonSkillBase_TopDownSkill::Input_MouseWheel(const FInputActionValue& InputValue)
{
	float WheelValue = InputValue.Get<float>();
	if (!TopDownCameraModeInstance.IsValid())
	{
		InitCameraModeInstance();
	}
	if (TopDownCameraModeInstance.IsValid())
	{
		TopDownCameraModeInstance->AddCameraArmLengthInput(FMath::Clamp(WheelValue,-1.0f,1.0f));
	}
}
