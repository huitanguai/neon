// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "NeonWeaponLogicObject.h"
#include "Cosmetics/LyraCosmeticAnimationTypes.h"
#include "Equipment/LyraEquipmentInstance.h"
#include "GameFramework/InputDevicePropertyHandle.h"

#include "LyraWeaponInstance.generated.h"

class UNeonWeaponDataAsset;
class UAnimInstance;
class UObject;
struct FFrame;
struct FGameplayTagContainer;
class UInputDeviceProperty;

/**
 * ULyraWeaponInstance
 *
 * A piece of equipment representing a weapon spawned and applied to a pawn
 */
UCLASS()
class NEONGAME_API ULyraWeaponInstance : public ULyraEquipmentInstance
{
	GENERATED_BODY()

public:
	ULyraWeaponInstance(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	//~ULyraEquipmentInstance interface
	virtual void OnEquipped() override;
	virtual void OnUnequipped() override;
	//~End of ULyraEquipmentInstance interface

	UFUNCTION(BlueprintCallable)
	void UpdateFiringTime();

	// Returns how long it's been since the weapon was interacted with (fired or equipped)
	UFUNCTION(BlueprintPure)
	float GetTimeSinceLastInteractedWith() const;
	
	UFUNCTION(BlueprintPure)
	UNeonWeaponDataAsset* GetWeaponData() const
	{
		return NeonWeaponData.Get();
	}

	/** 是否为技能武器实例, 用于判断是否需要显示弹药量UI */
	UFUNCTION(BlueprintPure)
	bool IsSkillWeaponInst() const;

	virtual void Tick(float DeltaSeconds) override;

protected:
	/** 武器主端挂载的纯客户端LogicObject */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Neon | LogicObject")
	TArray<TSubclassOf<UNeonWeaponLogicObject>> NeonWeaponLogicObjects;

	/** 武器数据DA */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Neon | DataAsset")
	TObjectPtr<UNeonWeaponDataAsset> NeonWeaponData;

	/**
	 * Device properties that should be applied while this weapon is equipped.
	 * These properties will be played in with the "Looping" flag enabled, so they will
	 * play continuously until this weapon is unequipped! 
	 */
	UPROPERTY(EditDefaultsOnly, Instanced, BlueprintReadOnly, Category = "Input Devices")
	TArray<TObjectPtr<UInputDeviceProperty>> ApplicableDeviceProperties;
	
	/** Returns the owning Pawn's Platform User ID */
	UFUNCTION(BlueprintCallable)
	const FPlatformUserId GetOwningUserId() const;

	/** Callback for when the owning pawn of this weapon dies. Removes all spawned device properties. */
	UFUNCTION()
	void OnDeathStarted(AActor* OwningActor);

	/**
	 * Apply the ApplicableDeviceProperties to the owning pawn of this weapon.
	 * Populate the DevicePropertyHandles so that they can be removed later. This will
	 * Play the device properties in Looping mode so that they will share the lifetime of the
	 * weapon being Equipped.
	 */
	void ApplyDeviceProperties();

	/** Remove any device proeprties that were activated in ApplyDeviceProperties. */
	void RemoveDeviceProperties();

	void ApplyWeaponLogicObjects();

	void RemoveWeaponLogicObjects();

	UPROPERTY(Transient)
	TSet<TObjectPtr<UNeonWeaponLogicObject>> WeaponLogicObjects;

	template <typename TSubclass>
	TSubclass* GetWeaponLogicObjectByClass() const
	{
		for (const TObjectPtr<UNeonWeaponLogicObject>& WeakObj : WeaponLogicObjects)
		{
			if (!IsValid(WeakObj)) continue;

			if (UNeonWeaponLogicObject* Obj = WeakObj.Get())
			{
				if (Obj->IsA<TSubclass>())
				{
					if (TSubclass* CastedObj = Cast<TSubclass>(Obj))
					{
						return CastedObj;
					}
				}
			}
		}

		return nullptr;
	}

	template <typename TSubclass>
	TArray<TSubclass*> GetWeaponLogicObjectsByClass() const
	{
		TArray<TSubclass*> Result;

		for (const TObjectPtr<UNeonWeaponLogicObject>& WeakObj : WeaponLogicObjects)
		{
			if (!IsValid(WeakObj)) continue;

			if (UNeonWeaponLogicObject* Obj = WeakObj.Get())
			{
				if (Obj->IsA<TSubclass>())
				{
					if (TSubclass* CastedObj = Cast<TSubclass>(Obj))
					{
						Result.Add(CastedObj);
					}
				}
			}
		}

		return Result;
	}

private:
	/** Set of device properties activated by this weapon. Populated by ApplyDeviceProperties */
	UPROPERTY(Transient)
	TSet<FInputDevicePropertyHandle> DevicePropertyHandles;

	double TimeLastEquipped = 0.0;
	double TimeLastFired = 0.0;
};
