// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NeonWeaponDataAsset.h"
#include "NeonProjectileWeaponDataAsset.generated.h"

class UChooserTable;
/**
 * 
 */
UCLASS()
class  UNeonProjectileWeaponDataAsset : public UNeonWeaponDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Animation",meta = (DisplayName = "投掷物动画选择表"))
	TObjectPtr<UChooserTable> ThrowMontageChooser;
};
