#pragma once

#include "CoreMinimal.h"
#include "ProjectileFragment.h"
#include "NiagaraSystem.h"
#include "ProjectileFragment_Egg.generated.h"

class UAkAudioEvent;
class UNeonAISpawnHiveComponent;

/**
 * 虫蛋
 */
UCLASS(Blueprintable)
class NEONGAME_API UProjectileFragment_Egg : public UProjectileFragment
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Collision, meta = (GetOptions = "GetCollisionProfileNames"))
	FName CollisionProfileName = FName("ProjectileEgg");

	// 提供选项的静态函数
	UFUNCTION()
	static void GetCollisionProfileNames(TArray<FString>& Options);
	
private:
	UPROPERTY()
	mutable TMap<TWeakObjectPtr<ANeonProjectileBase>, TWeakObjectPtr<UNeonAISpawnHiveComponent>> NeonGrenadeBindDataMap;

public:

	virtual void OnProjectileLaunched(ANeonProjectileBase* Projectile, const FProjectileLaunchParams& LaunchParams) const override;

	virtual void OnProjectileExploded(ANeonProjectileBase* Projectile, const FVector& Location, const FRotator& Rotation, EGrenadeDetonationType DetonationType, const FHitResult& HitResult) const override;

	virtual void OnProjectileBounce(ANeonProjectileBase* Projectile, const FHitResult& HitResult) const override;
	
private:
	virtual void DoExplode(TWeakObjectPtr<ANeonProjectileBase> Grenade) const;
}; 