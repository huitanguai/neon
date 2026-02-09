#pragma once

#include "CoreMinimal.h"
#include "ProjectileFragment.h"
#include "NiagaraSystem.h"
#include "ProjectileFragment_Trail.generated.h"

class UAkAudioEvent;

/**
 * 投掷物轨迹效果Fragment
 * 处理投掷物飞行轨迹特效和声音
 */
UCLASS()
class NEONGAME_API UProjectileFragment_Trail : public UProjectileFragment
{
	GENERATED_BODY()

public:
	// 轨迹特效
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trail")
	TSoftObjectPtr<UNiagaraSystem> TrailEffect;
	
	// 轨迹残留时间
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trail", meta = (ClampMin = "0.01"))
	float TrailFadeTime = 0.1f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trail")
	FVector TrailScale = FVector(1.f);

	UPROPERTY(EditAnywhere, Category = "Trail")
	FVector TrailLocationOffset = FVector::ZeroVector;
	
	// 飞行呼啸声音
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound")
	TSoftObjectPtr<UAkAudioEvent> WhizzSound;

	// 投掷物发射时调用
	virtual void OnProjectileLaunched(ANeonProjectileBase* Projectile, float LaunchVelocity, float CustomExplodeDelay) const override;
	
	// 投掷物爆炸时调用
	virtual void OnProjectileExploded(ANeonProjectileBase* Projectile, const FVector& Location, const FRotator& Rotation, EGrenadeDetonationType DetonationType, const FHitResult& HitResult) const override;

	// 粘弹粘到角色希望没有拖尾
	void StopTrailAndSound(ANeonProjectileBase* Grenade) const;
}; 