// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "LyraWeaponInstance.h"
#include "UNeonEmptyHandInstance.generated.h"

/**
 * 
 */
UCLASS()
class  UUNeonEmptyHandInstance : public ULyraWeaponInstance
{
	GENERATED_BODY()
protected:
	virtual  void OnEquipped() override;
	virtual  void OnUnequipped() override;
};
