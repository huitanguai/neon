#include "ProjectileFragment.h"

#include "Equipment/Projectile/NeonProjectileBase.h"
#include "Equipment/Projectile/NeonProjectileComponent.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(ProjectileFragment) 

// 当投掷物发射时调用
inline void UProjectileFragment::OnProjectileLaunched(ANeonProjectileBase* Projectile, const FProjectileLaunchParams& LaunchParams) const
{
	OnProjectileLaunched(Projectile, LaunchParams.LaunchVelocity, LaunchParams.CustomExplodeDelay);
}

void UProjectileFragment::OnProjectileBounce(ANeonProjectileBase* Projectile, const FHitResult& HitResult) const
{
	
};
