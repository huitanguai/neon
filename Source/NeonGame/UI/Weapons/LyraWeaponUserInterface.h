// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CommonUserWidget.h"

#include "LyraWeaponUserInterface.generated.h"

class ULyraEquipmentInstance;
class ALyraCharacter;
class ULyraWeaponInstance;
class UObject;
struct FGeometry;

UCLASS()
class ULyraWeaponUserInterface : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	ULyraWeaponUserInterface(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UFUNCTION(BlueprintNativeEvent)
	void OnEquipmentInstanceChanged(ALyraCharacter* Character,ULyraEquipmentInstance* OldEquipmentInstance,ULyraEquipmentInstance* NewEquipmentInstance);

	UFUNCTION(BlueprintNativeEvent)
	void RefreshWeaponUI(ULyraEquipmentInstance* OldEquipmentInstance,ULyraEquipmentInstance* NewEquipmentInstance);

	UFUNCTION(BlueprintImplementableEvent)
	void OnWeaponChanged(ULyraWeaponInstance* OldWeapon, ULyraWeaponInstance* NewWeapon);

protected:
	UFUNCTION(BlueprintNativeEvent)
	void TickDetect(float DeltaTime);
	
private:
	void RebuildWidgetFromWeapon();
	
	UPROPERTY(Transient)
	TObjectPtr<ULyraWeaponInstance> CurrentInstance;

	UPROPERTY(Transient)
	bool bNeedTickDetect = true;
};
