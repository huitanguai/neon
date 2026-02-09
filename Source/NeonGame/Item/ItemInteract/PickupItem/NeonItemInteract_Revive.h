// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Item/ItemInteract/PickupItem/NeonItemInteract.h"
#include "GameplayTagContainer.h"
#include "NeonItemInteract_Revive.generated.h"



class APawn;
class USphereComponent;
class UObject;
class UPrimitiveComponent;
class UStaticMeshComponent;
class UWidgetComponent;
class UInputAction;
class ULyraGameplayAbility;
class ALyraCharacter;
class ULyraAbilitySystemComponent;
class UInventoryFragment_SetStats;
class UNiagaraComponent;
struct FFrame;
struct FHitResult;
struct FGameplayAbilitySpecHandle;

UCLASS(Blueprintable,BlueprintType)
class NEONGAME_API ANeonItemInteract_Revive : public ANeonItemInteract
{
	GENERATED_BODY()

public:	
	virtual void Tick(float DeltaTime) override;


	//检测是否可视
	virtual bool CheckVisible(APawn* ReceivingPawn) override;

	//获得物品回调
	virtual void OnAddItem(ALyraCharacter* ReceCharacter, int32 AddItemID, int32 Amount) override;

	//检测交互
	virtual bool CheckInteract_Implementation(ALyraCharacter* ReceivingCharacter) override;

	//获取交互数据
	virtual UItemInteractDataBase* GetItemInteractData(int64 PlayerUID, int32 ConfigID) override;;

protected:
	//同ID单人可交互CD
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Neon|ItemRevive")
	float SameItemIDSingleInteractCD{ 0.f };

private:

	void DoSameItemIDSingleCoolDown(float SingleRemainingCDTime);

	void CompleteSameItemIDSingleCoolDown();

	//单人剩余CD时间
	float SameItemIDRemainingCDTime{ -1.f };

};
