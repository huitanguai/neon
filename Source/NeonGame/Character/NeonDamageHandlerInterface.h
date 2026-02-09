// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "NeonCharacterDefines.h"
#include "UObject/Interface.h"
#include "NeonDamageHandlerInterface.generated.h"

// 定义角色类型
UENUM(BlueprintType)
enum class ERoleType : uint8
{
	Default    UMETA(DisplayName = "默认占位类型"),
	Player     UMETA(DisplayName = "玩家"),
	Monster    UMETA(DisplayName = "怪物"),
	Bait       UMETA(DisplayName = "诱饵"),
	Bot        UMETA(DisplayName = "玩家机器人"),
	FriendlyAI UMETA(DisplayName = "友好AI"),
	Turret     UMETA(DisplayName = "炮台")
};

// This class does not need to be modified.
UINTERFACE(BlueprintType, Blueprintable, meta = (CannotImplementInterfaceInBlueprint = false))
class UNeonDamageHandlerInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * 
 */
class  INeonDamageHandlerInterface
{
	GENERATED_BODY()

	// Add interface functions to this class. This is the class that will be inherited to implement this interface.
public:
	// 处理伤害的接口
	virtual FNeonDamageResult ReceiveDamage(const FNeonDamageContext& DamageContext) = 0;

	// 部位是否可以被武器穿透
	virtual bool IsBodyPartCanBePenetrate(int32 HitLevel, const FName& BoneName) {
		return true;
	}

	// 部位是否可以添加燃烧buff
	virtual bool CanApplyBurningBuff(const FName& BoneName) {
		return false;
	}

	// 是否是纯客户端伤害对象
	virtual bool IsClientOnlyTarget() {
		return false;
	}

	// 获取对应的角色类型
	virtual ERoleType GetRoleType() {
		return ERoleType::Default;
	}
	
	//是否给武器传达受击提示
	virtual bool CanWeaponReceiveHitNotify() {
		return false;
	}

	// 是否存活
	virtual bool IsAlive() const
	{
		return true;
	}
};

// 可以接收伤害的Actor，便于后续脚本以及蓝图中使用
UCLASS(BlueprintType, meta = (ShortTooltip = "damageable actor base."))
class NEONGAME_API ANeonDamageableActorBase : public AActor, public INeonDamageHandlerInterface
{
	GENERATED_BODY()

public:
	// Sets default values for this actor's properties
	ANeonDamageableActorBase();
#pragma region INeonDamageHandlerInterface
	// 收到伤害
	virtual FNeonDamageResult ReceiveDamage(const FNeonDamageContext& DamageContext) override;
#pragma endregion

	// 蓝图或脚本中可重载的伤害处理函数
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Damage")
	FNeonDamageResult OnReceiveDamage(const FNeonDamageContext& DamageContext);

	// C++ 默认实现
	virtual FNeonDamageResult OnReceiveDamage_Implementation(const FNeonDamageContext& DamageContext);
};
