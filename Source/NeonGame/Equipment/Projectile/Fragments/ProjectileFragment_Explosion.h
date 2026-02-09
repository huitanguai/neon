#pragma once

#include "CoreMinimal.h"
#include "ProjectileFragment.h"
#include "NiagaraSystem.h"
#include "ProjectileFragment_Explosion.generated.h"

class UProjectileFragment_Damage;
class UAkAudioEvent;
class UCameraShakeBase;

/**
 * 投掷物爆炸效果Fragment
 * 处理爆炸特效、音效和镜头抖动
 */
UCLASS()
class NEONGAME_API UProjectileFragment_Explosion : public UProjectileFragment
{
	GENERATED_BODY()

public:
	// 爆炸特效
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Explosion")
	TSoftObjectPtr<UNiagaraSystem> ExplosionEffect;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Explosion")
	float ExplosionEffectLiftime = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Explosion")
	float ExplosionEffectDelayReleaseTime = 2.0f;

	// 爆炸根据子弹缩放
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Explosion")
	uint8 bUseProjectileActorScale : 1 = false;

	// 爆炸贴花
	UPROPERTY(EditAnywhere, BlueprintReadWrite,Category = "Material")
	TSoftObjectPtr<UMaterialInterface> DecalMaterial;
	
	// 爆炸贴花大小
	UPROPERTY(EditAnywhere, BlueprintReadWrite,Category = "Material")
	FVector DecalSize = FVector(1.0f, 1.0f, 1.0f);
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite,Category = "Material")
	float DecalFadeScreenSize = 0.01f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite,Category = "Material")
	float DecalFadeStartDelay = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite,Category = "Material")
	float DecalFadeDuration = 0.01f;

	//爆炸贴花垂直检测地面距离
	UPROPERTY(EditAnywhere, BlueprintReadWrite,Category = "Material")
	float DecalHitTraceDistance = 500.f;
	
	// 镜头抖动效果
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "CameraShake")
	TSubclassOf<UCameraShakeBase> CameraShake;

	// 镜头抖动外圈半径, 必须大于爆炸内圈半径
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "CameraShake", meta=(ClampMin="0.0"))
	float CameraShakeRadius = 500.0f;

	// 爆炸声音
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound")
	TSoftObjectPtr<UAkAudioEvent> ExplosionSound;

	// 投掷物爆炸时调用
	virtual void OnProjectileExploded(ANeonProjectileBase* Projectile, const FVector& Location, const FRotator& Rotation, EGrenadeDetonationType DetonationType, const FHitResult& HitResult) const override;

	void PlayExplodedEffect(AActor* Owner,const FVector& Location, const FRotator& Rotation, const UProjectileFragment_Damage* DamageFragment,FVector NiagaraLocalScale = FVector::OneVector) const;
}; 