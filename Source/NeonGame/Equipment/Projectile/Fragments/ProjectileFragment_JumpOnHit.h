#pragma once

#include "CoreMinimal.h"
#include "ProjectileFragment.h"
#include "Equipment/Projectile/Data/ProjectileData.h"
#include "ProjectileFragment_JumpOnHit.generated.h"

/**
 * 投掷物跳弹Fragment
 * 处理投掷物跳弹
 */
UCLASS()
class NEONGAME_API UProjectileFragment_JumpOnHit : public UProjectileFragment
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, Category="Jump")
	bool bEnable = true;

	UPROPERTY(EditDefaultsOnly, Category="Jump")
	int32 MaxJumpCount = 2;

	UPROPERTY(EditDefaultsOnly, Category="Jump")
	int32 AttackLevel = 0;

	UPROPERTY(EditDefaultsOnly, Category="Jump")
	bool bSetJumpStartSpeed = false;

	UPROPERTY(EditDefaultsOnly, Category="Jump",meta = (EditCondition = "bSetJumpStartSpeed", EditConditionHides))
	float JumpStartSpeed = 2500.f;

	UPROPERTY(EditDefaultsOnly, Category="Jump")
	bool bIgnoreLastHitActor = true;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Jump|Sound")
	TObjectPtr<UAkAudioEvent> JumpSound = nullptr;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Jump|Sound")
	TObjectPtr<UAkAudioEvent> BlockSound = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Jump|NFX")
	TObjectPtr<UFXSystemAsset> JumpHitFx;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Jump|NFX")
	float JumpHitFxLifeTime = 2.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Jump|NFX")
	float JumpHitFxDelayReleaseTime = 2.0f;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Jump|NFX")
	TObjectPtr<UFXSystemAsset> BlockHitFx;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Jump|NFX")
	float BlockHitFxLifeTime = 2.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Jump|NFX")
	float BlockHitFxDelayReleaseTime = 2.0f;
	
	// 投掷物碰撞时调用
	virtual void OnProjectileBounce(ANeonProjectileBase* Projectile, const FHitResult& HitResult) const override;

	bool TryHandleJump(ANeonProjectileBase* Projectile, const FHitResult& HitResult) const;

	void PlayVFXAndSound(bool bBlock, ANeonProjectileBase* Projectile,const FVector& Pos,const FVector& NewVel) const;
};
