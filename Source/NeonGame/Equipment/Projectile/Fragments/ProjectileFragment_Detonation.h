#pragma once

#include "CoreMinimal.h"
#include "ProjectileFragment.h"
#include "Equipment/Projectile/Data/ProjectileData.h"
#include "ProjectileFragment_Detonation.generated.h"

/**
 * 投掷物爆炸时机Fragment
 * 处理投掷物的爆炸时机和方式
 */
UCLASS()
class NEONGAME_API UProjectileFragment_Detonation : public UProjectileFragment
{
	GENERATED_BODY()

public:
	// 爆炸方式
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Detonation")
	EGrenadeDetonationType DetonationType = EGrenadeDetonationType::Timer;
	
	// 爆炸时间
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Detonation")
	float ExplosionDelay = 3.0f;

	//飞行距离
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Detonation")
	float ExplosionDistance = 1000.0f;
	
	// 碰撞爆炸次数
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Detonation",
		meta = (EditCondition = "DetonationType != EGrenadeDetonationType::Timer", EditConditionHides))
	int32 ImpactDetonationCount = 1;

	// 碰撞爆炸最小触发速度
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Detonation",
		meta = (EditCondition = "DetonationType != EGrenadeDetonationType::Timer", EditConditionHides))
	float ImpactMinVelocity = 100.f;

	// 允许爆炸的表面与垂直方向的最大夹角（度） 180 不会检测。
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Detonation",
		meta = (ClampMin = "0.0", ClampMax = "180.0"))
	float SurfaceDetonationAngleDegrees = 180.f;
	
	// 投掷物发射时调用
	virtual void OnProjectileLaunched(ANeonProjectileBase* Projectile, float LaunchVelocity, float CustomExplodeDelay) const override;
	
	// 投掷物碰撞时调用
	virtual void OnProjectileBounce(ANeonProjectileBase* Projectile, const FHitResult& HitResult) const override;

	virtual void OnProjectileStop(ANeonProjectileBase* Projectile, const FHitResult& HitResult) override;
};
