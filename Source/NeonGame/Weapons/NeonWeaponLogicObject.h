// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "NeonWeaponLogicObject.generated.h"

class UNeonWeaponDataAsset;
class ULyraWeaponInstance;
class UNeonShootWeaponInstance;
class ALyraCharacter;
/**
 * 武器客户端logic类
 */
UCLASS(BlueprintType)
class UNeonWeaponLogicObject : public UObject
{
	GENERATED_BODY()

public:
	virtual void Init(ULyraWeaponInstance* WeaponInstance);
	virtual void UnInit(ULyraWeaponInstance* WeaponInstance);

	virtual void BindEvents();
	virtual void UnBindEvents();

	virtual void Tick(float DeltaTime);

protected:
	TWeakObjectPtr<UNeonShootWeaponInstance> OwnerWeaponInstance = nullptr;
	TWeakObjectPtr<ALyraCharacter> OwnerCharacter = nullptr;
};
