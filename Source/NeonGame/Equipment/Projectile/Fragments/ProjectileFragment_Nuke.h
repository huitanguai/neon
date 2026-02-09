#pragma once

#include "CoreMinimal.h"
#include "ProjectileFragment.h"
#include "ProjectileFragment_Nuke.generated.h"

class UWidgetComponent;
/**
 * 核弹和他的特效
 */
UCLASS()
class NEONGAME_API UProjectileFragment_Nuke : public UProjectileFragment
{
	GENERATED_BODY()

public:
	// 镜头后处理影响范围, 与镜头抖动范围相等
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "CameraPost")
	float CamaraEffectRadius = 8000.0f;

	// 是否开启距离检测
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "CameraPost")
	bool bEnableDistCheck = false;

	/** 核弹爆炸tag */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config")
	FGameplayTag NukeExplosionTag;

	/** 处理核爆后的Bloom */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config")
	FGameplayTag NukeBloomTag;

public:
	virtual void OnProjectileExploded(ANeonProjectileBase* Projectile, const FVector& Location, const FRotator& Rotation, EGrenadeDetonationType DetonationType, const FHitResult& HitResult) const override;
}; 