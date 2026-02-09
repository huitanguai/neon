// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NeonEquipmentBaseBarComponent.h"
#include "NeonProjectileBarComponent.generated.h"


UCLASS(Blueprintable, meta=(BlueprintSpawnableComponent))
class  UNeonProjectileBarComponent : public UNeonEquipmentBaseBarComponent
{
	GENERATED_BODY()
protected:
	virtual void BeginPlay() override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
public:
	// Sets default values for this component's properties
	UNeonProjectileBarComponent();

	virtual void SetActiveSlotIndexForEquipInner(int32 Index,bool bForceChangeOldToBack = false) override;

	virtual void RefreshEquipItemState(int32 ActiveIndex, ULyraEquipmentInstance* ItemInstance) override;

	virtual void RefreshUnequipItemState() override;

	UFUNCTION(BlueprintCallable,BlueprintNativeEvent)
	void Client_PopProjectileBar();

private:

};
