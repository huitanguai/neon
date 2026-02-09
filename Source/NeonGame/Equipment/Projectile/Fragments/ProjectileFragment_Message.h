// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Equipment/Projectile/NeonProjectileComponent.h"
#include "ProjectileFragment.h"
#include "ProjectileFragment_Message.generated.h"

enum class EProjectileStateFlags : uint8;

USTRUCT(BlueprintType)
struct NEONGAME_API FNeonProjectileMessage
{
	GENERATED_BODY()

	FNeonProjectileMessage() = default;

	FNeonProjectileMessage(ANeonProjectileBase* InProjectile, const EProjectileStateFlags InProjectileStateFlag, const FHitResult& InHit, APlayerController* InOwner)
	{
		Projectile = InProjectile;
		ProjectileStateFlag = InProjectileStateFlag;
		Hit = InHit;
		OwnerPC = InOwner;
	}

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Projectile")
	EProjectileStateFlags ProjectileStateFlag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Projectile")
	TObjectPtr<ANeonProjectileBase> Projectile;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Projectile")
	FHitResult Hit;

	// 为了降低CD拿的PC，角色死亡之后也要降低CD
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Projectile")
	TObjectPtr<APlayerController> OwnerPC;
};


/**
 * 通过GameplayMessageSubsystem，获取不同时间点和不同端Projectile的数据
 */
UCLASS()
class NEONGAME_API UProjectileFragment_Message : public UProjectileFragment
{
	GENERATED_BODY()

public:
	virtual void OnProjectileExploded(ANeonProjectileBase* Projectile, const FVector& Location, const FRotator& Rotation, EGrenadeDetonationType DetonationType, const FHitResult& HitResult) const override;
	
	virtual void OnProjectileBounce(ANeonProjectileBase* Projectile, const FHitResult& HitResult) const override;

protected:
	// 要监听并广播的状态 Flags
	UPROPERTY(EditDefaultsOnly, meta = (Bitmask, BitmaskEnum="/Script/NeonGame.EProjectileStateFlags"))
	int32 StateFlagsToBroadcast = 0;

	// Broadcast in Server
	UPROPERTY(EditDefaultsOnly)
	bool bBroadcastServer = false;

	// Broadcast in all Clients, Including Autonomous
	UPROPERTY(EditDefaultsOnly, meta = (EditCondition = "!bBroadcastOwner"))
	bool bBroadcastClients = false;

	// Broadcast in owning Client
	UPROPERTY(EditDefaultsOnly, meta = (EditCondition = "!bBroadcastClients"))
	bool bBroadcastOwner = false;

	// Message tag for MessageSubsystem, could be a container
	UPROPERTY(EditDefaultsOnly)
	FGameplayTag ProjectileMessageTag;
	
	
private:
	// Checked Validity
	void TryBroadcastMessage(ANeonProjectileBase* Projectile, const EProjectileStateFlags State, const FHitResult& HitResult) const;
	
};
