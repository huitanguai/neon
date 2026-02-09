// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NeonShootWeaponLogicObject.h"
#include "Animation/NeonAnimInstance.h"
#include "Kismet/KismetMathLibrary.h"
#include "NeonShootWeaponRealGunBallisticLogic.generated.h"

/**
 * 真枪后坐力逻辑,最终输出是驱动骨骼来表现后坐力
 */
UCLASS(Blueprintable, BlueprintType)
class UNeonShootWeaponRealGunBallisticLogic : public UNeonShootWeaponLogicObject
{
	GENERATED_BODY()

public:
	UNeonShootWeaponRealGunBallisticLogic();

	virtual void Init(ULyraWeaponInstance* WeaponInstance) override;
	virtual void UnInit(ULyraWeaponInstance* WeaponInstance) override;
	virtual void OnWeaponShoot(UNeonShootWeaponInstance* WeaponInstance) override;
	virtual void OnWeaponStartFire(UNeonShootWeaponInstance* WeaponInstance) override;
	virtual void OnWeaponStopFire(UNeonShootWeaponInstance* WeaponInstance) override;
	virtual void Tick(float DeltaTime) override;

protected:
	UFUNCTION(BlueprintNativeEvent)
	void OnWeaponShootInner(UNeonShootWeaponInstance* WeaponInstance);
	UFUNCTION(BlueprintNativeEvent)
	void OnWeaponStartFireInner(UNeonShootWeaponInstance* WeaponInstance);
	UFUNCTION(BlueprintNativeEvent)
	void OnWeaponStopFireInner(UNeonShootWeaponInstance* WeaponInstance);
	UFUNCTION(BlueprintNativeEvent)
	void ResetStateAndStartSpringRecovery(UNeonShootWeaponInstance* WeaponInstance);
	UFUNCTION(BlueprintNativeEvent)
	void SyncTimePositionWithCurrentRecoil();

	bool CheckShouldRun();

	// 计算单次射击的随机后坐力增量
	FVector2D CalculateSingleRecoilIncrement();

	// Soft模式后坐力帧更新
	void OperateFireRecoilSoft(float DeltaTime);
	// Soft模式回弹帧更新
	void OperateFireRecoverySoft(float DeltaTime);

	// 开关软后坐力
	void SetFireRecoilSoft(bool bEnable);
	// 开关软回弹
	void SetFireRecoverySoft(bool bEnable);

	// 获取每帧后坐力插值步长
	FVector2D GetRecoilGap(float DeltaTime);
	// 获取每帧回弹插值步长
	FVector2D GetRecoveryGap(float DeltaTime);

	void ExecuteSpringCooldown();

	void ExecuteResetTimePosition();

	void TickRecoilAnimCurve(float DeltaTime);
	void ApplyRecoil(const FVector2D& Recoil);

	FVector CurRecoilAnimCurveValue = FVector::ZeroVector;
protected:
	TWeakObjectPtr<UNeonAnimInstance> CharacterAnimInstance;

	// 后坐力状态标记
	uint8 bRecoilSoft : 1;
	uint8 bSpringSoft : 1;

	// 当前后坐力目标插值量 (X=Yaw水平偏移, Y=Roll垂直偏移)
	FVector2D CurFireRecoilTarget = FVector2D::ZeroVector;
	// 当前实际生效的累计后坐力
	FVector2D CurCurrentRecoil = FVector2D::ZeroVector;

	// 回弹冷却定时器
	FTimerHandle RecoveryCooldownHandler;

	//ResetTimePosition定时器
	FTimerHandle ResetTimePositionHandler;

	//时间动画驱动的后坐力曲线
	float CurveRecoilTimePosition = 0.f;
	float CurveRecoilPlayRate = 0.f;
	//并不完全对应真实开火状态 尤其单发 主要还是本身逻辑的开关 只是连发是一致的
	bool bIsFiring = false;
	bool bSingleShotMode = false; // 读取武器配置赋值
	float CurveLength = 0.f;

	FVectorSpringState RecoilSpringState;
};
