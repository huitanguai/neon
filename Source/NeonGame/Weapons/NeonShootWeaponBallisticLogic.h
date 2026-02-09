// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NeonShootWeaponLogicObject.h"
#include "NeonWeaponDefine.h"
#include "NeonWeaponStateComponent.h"
#include "Kismet/KismetMathLibrary.h"
#include "NeonShootWeaponBallisticLogic.generated.h"


/**
 * 
 */
UCLASS(Blueprintable, BlueprintType)
class UNeonShootWeaponBallisticLogic : public UNeonShootWeaponLogicObject
{
	GENERATED_BODY()

public:
	UNeonShootWeaponBallisticLogic();
	virtual void Init(ULyraWeaponInstance* WeaponInstance) override;
	virtual void UnInit(ULyraWeaponInstance* WeaponInstance) override;
	virtual void OnWeaponShoot(UNeonShootWeaponInstance* WeaponInstance) override;
	virtual void OnWeaponStartFire(UNeonShootWeaponInstance* WeaponInstance) override;
	virtual void OnWeaponStopFire(UNeonShootWeaponInstance* WeaponInstance) override;

	UFUNCTION(BlueprintNativeEvent)
	void OnWeaponShootInner(UNeonShootWeaponInstance* WeaponInstance);
	UFUNCTION(BlueprintNativeEvent)
	void OnWeaponStartFireInner(UNeonShootWeaponInstance* WeaponInstance);
	UFUNCTION(BlueprintNativeEvent)
	void OnWeaponStopFireInner(UNeonShootWeaponInstance* WeaponInstance);

	// 处理 压枪影响 枪口回弹
	void OperatePressGun(const float DeltaYaw, const float DeltaPitch);

	// 获取弹道随机散布
	FVector2D GetFireRecoilRandom();
	// 获取弹道骨架偏移
	FVector2D GetFireRecoilTarget();
	
	virtual void Tick(float DeltaTime) override;

	ESpringType GetSpringType();
private:
	uint8 bBeginDecay : 1;
	uint8 bRecoilSoft : 1;
	uint8 bSpringSoft : 1;
	uint8 bSpringX : 1;
	uint8 bSpringY : 1;

	// 子弹序号
	int32 ShootBulletIndex = 0;

	float CheckDecayTotal = 0.f;
	// 定时器
	FTimerHandle CombosDecayHandler;
	FTimerHandle CombosEmptyHandler;

	// 反冲 目标值X+Y
	FVector2D CurFireRecoilTarget = FVector2D::ZeroVector;
	FVector2D CurFireRecoilRandom = FVector2D::ZeroVector;

	// 姿势 影响（反冲）系数（基础+随机）
	FRecoilFactor4D PoseRecoilFactor;
	// 配件 影响（反冲）系数（基础+随机）
	FRecoilFactor4D AttachRecoilFactor;

	// 命中 影响（反冲）系数
	FRecoilFactor4D CurHitRecoilFactor = FRecoilFactor4D(FVector2D::UnitVector, FVector2D::UnitVector);
	FTimerHandle HitPlayerHandler;
	
	// 回弹 目标值X+Y
	FVector2D CurFireSpringTarget = FVector2D::ZeroVector;
	// 弹簧压力值
	FVector2D CurSpringHeat = FVector2D::ZeroVector;

	FTimerHandle SpringCoolHandler;
	// 记录 压枪值（Z轴当-X使用）
	FVector CurPressGunTarget = FVector::ZeroVector;

	//===== 记录 接口返回数据 ============================================================================

	ENeonCharacterState CurPos = ENeonCharacterState::ENeonCharacterState_Max;

	uint64 CurPosFrameCounter = 0;

	FRecoilFactor4D CurFactor;

	uint64 CurFactorFrameCounter = 0;
	
	void SetAttachRecoilFactor(FRecoilFactor4D factor);
	FRecoilFactor4D GetRecoilPoseFactorNow(const uint64 FrameCounter);

	bool GetIsAiming();

	// 触发后坐力衰减
	UFUNCTION()
	void TriggerRecoilDecay();
	// 立即停止后坐力
	UFUNCTION()
	void StopRecoilImmediately();
	// 处理命中反馈冷却
	UFUNCTION()
	void HandleHitFeedbackCooldown();
	// 执行弹簧冷却
	UFUNCTION()
	void ExecuteSpringCooldown();

	// 是否 接近 弹道精密度值
	bool IsNearBallisticPrecision(float value);
	void OperateCombosDecay(float DeltaTime);
	ENeonCharacterState GetRecoilPose(const uint64 FrameCounter);
	FRecoilFactor4D GetRecoilPoseFactor(ENeonCharacterState pose, const uint64 FrameCounter);
	void UpdateRecoilFactor(const uint64 FrameCounter);
	// 计算反冲 相关
	void CalculateFireRecoil();
	void CalculateFireRecoilRandom();
	// 处理反冲
	void OperateFireRecoilHard();
	void OperateFireRecoilSoft(float DeltaTime);
	void SetFireRecoilSoft(bool inOrOut);
	FVector2D GetFireRecoilGap(float DeltaTime);

	// 计算弹簧 相关
	void CalculateFireSpring();
	void AddFireSpringValue(float x, float y);
	// 处理回弹
	void OperateFireRecovery();
	void OperateFireRecoveryHard();
	void OperateWaitFireRecoverySoft(float DeltaTime);
	void OperateFireRecoverySoft(float DeltaTime);
	void SetFireRecoverySoft(bool inOrOut, bool bSpringEnd = false);
	void OperateFireRecoveryImmediately(float DeltaTime);
	// 计算回弹压力值
	void CalculateFireSpringHeat();
	FVector2D GetFireSpringGap(float DeltaTime);
	
	TWeakObjectPtr<UNeonWeaponStateComponent> NeonWeaponStateComponent;

	//弹簧插值相关
	FVectorSpringState CameraRecoilSpringState;
	FVector2D CameraRecoilSpringCurrent = FVector2D::ZeroVector; 
	FVectorSpringState CameraRecoverySpringState;

	//等待回弹
	bool bWaitRecovery = false;
};
