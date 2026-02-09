#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Equipment/Projectile/Data/ProjectileData.h"
#include "ProjectileFragment.generated.h"

// Projectile状态
UENUM(BlueprintType, meta = (Bitflags, UseEnumValuesAsMaskValuesInEditor = "true"))
enum class EProjectileStateFlags : uint8
{
    None      = 0	   UMETA(DisplayName="None"),
    Created   = 1 << 0 UMETA(DisplayName="Created"),
    Launched  = 1 << 1 UMETA(DisplayName="Launched"),
    InFlight  = 1 << 2 UMETA(DisplayName="In Flight"),
    Bounced   = 1 << 3 UMETA(DisplayName="Bounced"),
    Exploded  = 1 << 4 UMETA(DisplayName="Exploded"),
};
ENUM_CLASS_FLAGS(EProjectileStateFlags) // 启用位运算操作符

class ANeonProjectileBase;
struct FProjectileLaunchParams;
/**
 * 投掷物功能片段基类
 * 每个派生类实现特定的投掷物功能
 */
UCLASS(DefaultToInstanced, EditInlineNew, Abstract)
class NEONGAME_API UProjectileFragment : public UObject
{
	GENERATED_BODY()

public:
	// 当投掷物实例创建时调用，目前没有用，因为现在创建的一瞬间就发射
	virtual void OnProjectileCreated(ANeonProjectileBase* Projectile) const {};
	
	// 当投掷物发射时调用
	UE_DEPRECATED(5.6, "use new function OnGrenadeLaunched(ANeonGrenadeBase* Grenade, const FProjectileLaunchParams& LaunchParams) , please")
	virtual void OnProjectileLaunched(ANeonProjectileBase* Projectile, float LaunchVelocity, float CustomExplodeDelay) const {};

	// 当投掷物发射时调用
	virtual void OnProjectileLaunched(ANeonProjectileBase* Projectile, const FProjectileLaunchParams& LaunchParams) const;
	
	// 当投掷物爆炸时调用
	virtual void OnProjectileExploded(ANeonProjectileBase* Projectile, const FVector& Location, const FRotator& Rotation, EGrenadeDetonationType DetonationType, const FHitResult& HitResult) const {};
	
	// 当投掷物碰撞时调用，make sure projectile is valid
	virtual void OnProjectileBounce(ANeonProjectileBase* Projectile, const FHitResult& HitResult) const;
	
	// 当投掷物每帧更新时调用
	virtual void OnProjectileTick(ANeonProjectileBase* Projectile, float DeltaTime) const {};

	// 当投掷物停止
	virtual void OnProjectileStop(ANeonProjectileBase* Projectile, const FHitResult& HitResult) {};
};