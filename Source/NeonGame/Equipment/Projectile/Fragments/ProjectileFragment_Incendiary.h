#pragma once

#include "CoreMinimal.h"
#include "ProjectileFragment.h"
#include "GameplayTagContainer.h"
#include "ProjectileFragment_Incendiary.generated.h"

class ANeonProjectileBase;
class UCurveFloat;
class UAkAudioEvent;
/**
 * 燃烧弹 Fragment
 * 处理燃烧效果和最终爆炸
 */
UCLASS()
class NEONGAME_API UProjectileFragment_Incendiary : public UProjectileFragment
{
	GENERATED_BODY()

public:
	// 燃烧半径
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Incendiary")
	float BurnRadius = 300.0f;

	// 燃烧持续时间
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Incendiary")
	float BurnDuration = 5.0f;

	// 每秒燃烧伤害
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Incendiary", meta = (ClampMin = "0.0"))
	float BurnDamagePerSecond = 5.0f;

	// 燃烧伤害检测间隔
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Incendiary", meta = (ClampMin = "0.1"))
	float BurnTickInterval = 0.5f;

	// 燃烧弹友伤比例
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Incendiary")
	float FriendlyDamageRatio = .5f;
	
	// 燃烧特效
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Incendiary")
	TSoftObjectPtr<UNiagaraSystem> BurnEffect;

	// 燃烧音效
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Incendiary")
	TSoftObjectPtr<UAkAudioEvent> BurningSound;
	
	// 当投掷物碰撞时调用
	virtual void OnProjectileBounce(ANeonProjectileBase* Projectile, const FHitResult& HitResult) const override;

	virtual void OnProjectileLaunched(ANeonProjectileBase* Projectile, float LaunchVelocity, float CustomExplodeDelay) const override;

	virtual void OnProjectileExploded(ANeonProjectileBase* Projectile, const FVector& Location, const FRotator& Rotation, EGrenadeDetonationType DetonationType, const FHitResult& HitResult) const override;
private:
	// 开始燃烧逻辑
	void StartBurning(ANeonProjectileBase* Grenade) const;

	// 处理燃烧效果的 Timer 回调
	void HandleBurnTick(TWeakObjectPtr<ANeonProjectileBase> GrenadePtr) const;

	// 停止燃烧并触发爆炸
	void StopBurningAndExplode(TWeakObjectPtr<ANeonProjectileBase> GrenadePtr) const;

	// 对单个目标应用燃烧伤害
	void ApplyBurnDamageToTarget(ANeonProjectileBase* Grenade, AActor* Target) const;
	
	// 检查视线
	bool CheckLineOfSight(ANeonProjectileBase* Grenade, AActor* Target, const FVector& Origin, FHitResult& OutHitResult) const;
	
};