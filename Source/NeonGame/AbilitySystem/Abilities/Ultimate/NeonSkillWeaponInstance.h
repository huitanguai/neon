#pragma once

#include "Weapons/NeonShootWeaponInstance.h"
#include "GameplayTagContainer.h"
#include "Character/NeonCharacterDefines.h"
#include "NeonSkillWeaponInstance.generated.h"


class ULyraAbilitySystemComponent;
class AActor;
class APawn;
class UAnimInstance;
struct FFrame;
struct FGameplayTagContainer;
struct FLyraEquipmentActorToSpawn;


/**
 * NeonSkillWeaponInstance 技能武器实例(空气武器)
 *
 * A piece of skill Weapon spawned and applied to a pawn
 */
UCLASS(BlueprintType, Blueprintable)
class UNeonSkillWeaponInstance : public UNeonShootWeaponInstance
{
	GENERATED_BODY()

public:
	UNeonSkillWeaponInstance(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	//~UNeonShootWeaponInstance interface
	virtual void OnEquipped() override;
	virtual void OnUnequipped() override;
	virtual void Tick(float DeltaSeconds) override;
	//~End of UNeonShootWeaponInstance interface

public:
	/** 装备事件 Tag */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Config|EquipEvent")
	FGameplayTag EquipEventTag;

	/** 技能瞄准镜头 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Config|Aiming", meta=(Categories="Camera"))
	FGameplayTag SkillAimingTag;

	/** 飞扑瞄准镜头 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Config|Aiming", meta=(Categories="Camera"))
	FGameplayTag DiveAimingTag;

	/** 瞄准状态速度缩放 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Config|Aiming")
	float SpeedScale = 1.0f;

	/** 是否切换靶向/轴向状态 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Config|EquipEvent")
	bool bSwitchRotationMode = true;

private:
	// 缓存状态
	ENeonCharacterState LastCharacterState = ENeonCharacterState::__MAX;

	void SendActivateMessage(APawn* NeonPawn, bool bEquipped);

	void OnEnterDiveState();

	void OnExitDiveState();
};
