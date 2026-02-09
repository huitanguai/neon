// Copyright 2021-2022 yeqing. All Rights Reserved.


#include "RootMotion/VMM_Character.h"

#include "AkComponent.h"
#include "RootMotion/VMM_CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "RootMotion/VMM_Library.h"
#include "GameFramework/PlayerController.h"

#include "Net/UnrealNetwork.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/Core/PushModel/PushModel.h"


AVMM_Character::AVMM_Character(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UVMM_CharacterMovementComponent>(ACharacter::CharacterMovementComponentName))
{
	//bUseControllerRotationPitch = false;
	//bUseControllerRotationYaw = false;
	//bUseControllerRotationRoll = false;

	CharacterMovementComponent = Cast<UVMM_CharacterMovementComponent>(GetCharacterMovement());

	//添加音频组件AkComponent 挂载在胶囊体下面
	AkComponent = CreateDefaultSubobject<UAkComponent>(TEXT("AKComponent"));
	if (AkComponent)
	{
		AkComponent->SetupAttachment(GetCapsuleComponent());
	}

}