#include "ProjectileFragment_Detonation.h"
#include "Equipment/Projectile/NeonProjectileBase.h"
#include "Components/PrimitiveComponent.h"
#include "TimerManager.h"
#include "Base/Character/NeonCharacterBase.h"
#include "Components/SphereComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"

void UProjectileFragment_Detonation::OnProjectileLaunched(ANeonProjectileBase* Projectile, float LaunchVelocity,
                                                          float CustomExplodeDelay) const
{
	if (!IsValid(Projectile) || !Projectile->GetWorld())
	{
		return;
	}

	if (DetonationType != EGrenadeDetonationType::ImpactTimer && DetonationType != EGrenadeDetonationType::Distance)
	{
		const float Delay = (CustomExplodeDelay > 0.0f) ? CustomExplodeDelay : ExplosionDelay;
		Projectile->StartDetonationTimer(Delay, EGrenadeDetonationType::Timer);
	}

	Projectile->StartFallbackTimer();
}

void UProjectileFragment_Detonation::OnProjectileBounce(ANeonProjectileBase* Projectile, const FHitResult& HitResult) const
{
	Super::OnProjectileBounce(Projectile, HitResult);

	if (IsValid(Projectile) && Projectile->bIsJumpProjectile)
	{
		Projectile->bIsJumpProjectile = false;
		return;
	}

	// Surface check
	const float ClampedAngle = FMath::Clamp(SurfaceDetonationAngleDegrees, 0.0f, 180.0f);
	if (ClampedAngle < 180.0f)
		{
			const float SurfaceAngleRadians = FMath::DegreesToRadians(ClampedAngle);
			const float VerticalDotThreshold = FMath::Cos(SurfaceAngleRadians);
			const float DotProduct = FVector::DotProduct(HitResult.Normal.GetSafeNormal(), FVector::UpVector.GetSafeNormal());
			if (FMath::Abs(DotProduct) < VerticalDotThreshold)
			{
			return;
			}
		}


	UPrimitiveComponent* HitComponent = Projectile->CollisionSphere;
	if (!HitComponent || HitComponent->GetComponentVelocity().Size() < ImpactMinVelocity)
	{
		return;
	}
	
	int32 CurrentImpactCount = Projectile->IncrementImpactCount();

	switch (DetonationType)
	{
	case EGrenadeDetonationType::Impact:
		if (CurrentImpactCount >= ImpactDetonationCount)
		{
			Projectile->InternalDetonate(EGrenadeDetonationType::Impact, HitResult);
		}
		break;

	case EGrenadeDetonationType::ImpactTimer:
		if (CurrentImpactCount >= ImpactDetonationCount)
		{
			if (!Projectile->GetWorld()->GetTimerManager().IsTimerActive(Projectile->GetDetonationTimerHandle()))
			{
				Projectile->StartDetonationTimer(ExplosionDelay, EGrenadeDetonationType::ImpactTimer, HitResult);
			}
		}
		break;
	case EGrenadeDetonationType::Distance:
		if (ExplosionDistance < Projectile->GetFlyDistance())
		{
			Projectile->InternalDetonate(EGrenadeDetonationType::Impact,FHitResult());
		}
		break;
	case EGrenadeDetonationType::IgnoreCharacter:
		{
			if (Cast<ANeonCharacterBase>(HitResult.GetActor()))
			{
				return;
			}

			Projectile->InternalDetonate(EGrenadeDetonationType::Impact, HitResult);
		}
		break;
	default:
		break;
	}
}

void UProjectileFragment_Detonation::OnProjectileStop(ANeonProjectileBase* Projectile, const FHitResult& HitResult)
{
	Super::OnProjectileStop(Projectile, HitResult);
	switch (DetonationType)
	{
	// 停下时的保底逻辑
	case EGrenadeDetonationType::IgnoreCharacter:
		{
			Projectile->InternalDetonate(EGrenadeDetonationType::Impact, HitResult);
		}
		break;
	default:
		break;
	}
}
