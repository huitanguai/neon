// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"

#include "CharacterCompHookInterface.generated.h"

struct FHitResult;

UINTERFACE(BlueprintType, Blueprintable, meta = (CannotImplementInterfaceInBlueprint = false))
class UCharacterCompHookInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * 
 */
class NEONGAME_API ICharacterCompHookInterface
{
	GENERATED_BODY()

public:

	virtual void OnCharacterDeathStart() {}
	virtual void OnCharacterDeathFinished() {}
	virtual void OnCharacterRespawn() {}
};
