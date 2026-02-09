// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Item/ItemInteract/PickupItem/NeonItemInteract.h"
#include "GameplayTagContainer.h"
#include "NeonItemInteract_Weapon.generated.h"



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
class ULyraEquipmentInstance;
struct FFrame;
struct FHitResult;
struct FGameplayAbilitySpecHandle;

UCLASS(Blueprintable,BlueprintType)
class NEONGAME_API ANeonItemInteract_Weapon : public ANeonItemInteract
{
	GENERATED_BODY()
	
public:	

	virtual void Tick(float DeltaTime) override;

	virtual void OnConstruction(const FTransform& Transform) override;

	virtual bool OnInteractOverlapBegin(AActor* OtherActor) override;

	//检测是否可视
	virtual bool CheckVisible(APawn* ReceivingPawn) override;

	//检测交互
	virtual bool CheckInteract_Implementation(ALyraCharacter* ReceivingCharacter) override;

	virtual bool IsFull(APawn* ReceivingPawn) override;

	void ThrowAwayOldWeapon(ULyraEquipmentInstance* EquipmentInstance);

	//是否是丢弃的道具
	bool IsThrowAway{ false };

protected:
	virtual void OnConstructionCustomComp() override;

private:
	
	//停止武器丢弃
	void StopThrowAwayOldWeapon();

	//关闭有某些复制
	void CloseCustomReplicate();

	//是否丢弃过程中
	bool IsThrowAwaying{ false };

	//最少丢弃时间
	float LeastThrowAwayTime{ 0.2 };

	//延迟关闭复制时间
	float CloseReplicatedTime{ -1.f };

	// mesh与根节点的相对距离平方，（后续可能让mesh作为根节点）
	float MeshRelativeSqdist{ 0.f };
};
