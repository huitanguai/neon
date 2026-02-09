// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ControllerComponent.h"
#include "GameplayAbilities/Public/Abilities/GameplayAbilityTypes.h"
#include "NeonEquipmentBaseBarComponent.generated.h"


class ULyraEquipmentManagerComponent;
class ULyraInventoryItemInstance;
class ULyraEquipmentInstance;

// Bar类型枚举
UENUM(BlueprintType)
enum class ENeonEquipmentBarType : uint8
{
	QuickBar,
	SkillBar,
	ItemBar
};

USTRUCT(BlueprintType)
struct FNeonGameplayAbilityTargetData_EquipItem : public FGameplayAbilityTargetData
{
	GENERATED_BODY()
	
	UPROPERTY(BlueprintReadWrite)
	int32 CurrentIndex = -1;

	UPROPERTY(BlueprintReadWrite)
	TObjectPtr<UNeonEquipmentBaseBarComponent> EquipmentBaseBarComponent = nullptr;
	
	static FGameplayAbilityTargetDataHandle MakeTargetDataHandle(int32 InCurrentIndex,UNeonEquipmentBaseBarComponent* BaseBarComponent);
	
	bool NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess);

	virtual UScriptStruct* GetScriptStruct() const override
	{
		return FNeonGameplayAbilityTargetData_EquipItem::StaticStruct();
	}
};

template<>
struct TStructOpsTypeTraits<FNeonGameplayAbilityTargetData_EquipItem> : public TStructOpsTypeTraitsBase2<FNeonGameplayAbilityTargetData_EquipItem>
{
	enum
	{
		WithNetSerializer = true	// For now this is REQUIRED for FGameplayAbilityTargetDataHandle net serialization to work
	};
};

UCLASS(Blueprintable, meta=(BlueprintSpawnableComponent))
class NEONGAME_API UNeonEquipmentBaseBarComponent : public UControllerComponent
{
	GENERATED_BODY()

public:
	// Sets default values for this component's properties
	UNeonEquipmentBaseBarComponent(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void RefreshEquipItemState(int32 ActiveIndex, ULyraEquipmentInstance* ItemInstance);
	virtual void RefreshUnequipItemState();
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly)
	virtual void AddItemToSlot(int32 SlotIndex, ULyraInventoryItemInstance* Item);
#pragma region Instance全同步----for瞬切
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly)
	virtual void WhenAddItemToSlot(int32 SlotIndex, ULyraInventoryItemInstance* Item);
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly)
	virtual void WhenRemoveItemFromSlot(int32 SlotIndex, ULyraInventoryItemInstance* Item);
#pragma	endregion 
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly)
	virtual ULyraInventoryItemInstance* RemoveItemFromSlot(int32 SlotIndex);
	
	UFUNCTION(BlueprintCallable, BlueprintPure=false)
	int32 GetNextFreeItemSlot() const;

	UFUNCTION(BlueprintCallable, BlueprintPure=false)
	TArray<ULyraInventoryItemInstance*> GetSlots() const
	{
		return Slots;
	}

	UFUNCTION(BlueprintCallable, BlueprintPure=false)
	int32 GetActiveSlotIndex() const { return ActiveSlotIndex; }

	UFUNCTION(BlueprintCallable, BlueprintPure = false)
	ULyraInventoryItemInstance* GetActiveSlotItem() const;

	ULyraEquipmentManagerComponent* FindEquipmentManager() const;

	UFUNCTION(BlueprintCallable, Category="Lyra")
	virtual void CycleActiveSlotForward();

	UFUNCTION(BlueprintCallable, Category="Lyra")
	virtual void CycleActiveSlotBackward();
	
	virtual void TryActivateEquipAbilityInner(int32 Index);

	UFUNCTION(BlueprintCallable)
	void TryActivateEquipAbility(int32 InIndex);
	
#pragma region Instance全同步----for瞬切
	////新流程 新GA
	UFUNCTION(BlueprintNativeEvent)
	void TryActivateSwitchMainHandEquipAbility(int32 Index);
	virtual void TryActivateSwitchMainHandEquipAbilityInner(int32 Index);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void SetActiveSlotIndexForEquip(int32 Index,bool bForceChangeOldToBack = false);
	virtual void SetActiveSlotIndexForEquipInner(int32 Index,bool bForceChangeOldToBack = false);
#pragma	endregion 
	
protected:
	UPROPERTY()
	int32 NumSlots = 6;

	virtual void OnRepSlotsInner();
	UFUNCTION()
	void OnRep_Slots();
	
	UPROPERTY(ReplicatedUsing=OnRep_Slots)
	TArray<TObjectPtr<ULyraInventoryItemInstance>> Slots;

	//不依赖同步，各端自己驱动更新
	UPROPERTY()
	int32 ActiveSlotIndex = -1;

	UPROPERTY()
	TObjectPtr<ULyraEquipmentInstance> EquippedItem;
};
