// Copyright 2021-2022 yeqing. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "VMM_Types.h"
#include "AI/Character/NeonAICharacter.h"
#include "VMM_Character.generated.h"

class UAbilitySystemComponent;
class UVMM_AbilitySystemComponent;
class UVMM_CharacterMovementComponent;


UCLASS()
class NEONGAME_API AVMM_Character : public ANeonAICharacter
{
	GENERATED_BODY()

	
public:
	// Sets default values for this character's properties
	AVMM_Character(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	/** Custom Movement component */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Character, meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UVMM_CharacterMovementComponent> CharacterMovementComponent;

	//声明一个音频组件
	UPROPERTY(VisibleAnywhere,BlueprintReadOnly, Category = "Audio")
	TObjectPtr<UAkComponent> AkComponent;
};
