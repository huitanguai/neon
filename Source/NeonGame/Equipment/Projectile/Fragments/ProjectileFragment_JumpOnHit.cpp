#include "ProjectileFragment_JumpOnHit.h"

#include "AkGameplayStatics.h"
#include "Components/SphereComponent.h"
#include "Equipment/Projectile/NeonProjectileBase.h"
#include "Equipment/Projectile/NeonProjectileMovementComponent.h"
#include "GameFramework/Character.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Tools/NeonLogSetting.h"
#include "Weapons/NeonShootWeaponInstance.h"

void UProjectileFragment_JumpOnHit::OnProjectileBounce(ANeonProjectileBase* Projectile, const FHitResult& HitResult) const
{
	Super::OnProjectileBounce(Projectile, HitResult);
	if (!TryHandleJump(Projectile, HitResult))
	{
		return;
	}
	
	Projectile->bIsJumpProjectile = true;
}

bool UProjectileFragment_JumpOnHit::TryHandleJump(ANeonProjectileBase* Projectile, const FHitResult& HitResult) const
{
    if (!IsValid(Projectile) || !bEnable) return false;
	bool bIsJumpBullet = false;
	int32 AttackLevelAdd = 0;
	if (Projectile->WeaponInstance.Get())
	{
		float BulletLevelDamageMultiplier = 1.f;
		UNeonBlueprintFunctionLibrary::GetCurrentMagazineItemIDExtraAdd(Projectile, Projectile->WeaponInstance->GetCurrentMagazineItemID(), BulletLevelDamageMultiplier, AttackLevelAdd);
	}
	int32 ProjectileAttackLevel = AttackLevelAdd + AttackLevel; 
	if (INeonDamageHandlerInterface* DamageableTarget = Cast<INeonDamageHandlerInterface>(HitResult.GetActor()))
	{
		bIsJumpBullet = !DamageableTarget->IsBodyPartCanBePenetrate(ProjectileAttackLevel, HitResult.BoneName);
	}
	NEON_UE_LOG(Projectile,LogNeonGrenade, Log,
			   TEXT(" HitActor{%s}  HitComp{%s}  BoneName{%s}  Location{%s}  Item{%d} ProjectileAttackLevel{%d} bIsJumpBullet{%d}"),
					*(HitResult.GetActor() ? HitResult.GetActor()->GetName() : TEXT("Null")),
					*(HitResult.Component.IsValid() ? HitResult.Component->GetName() : TEXT("Null")),
					*HitResult.BoneName.ToString(),
					*HitResult.ImpactPoint.ToString(),
					HitResult.Item,ProjectileAttackLevel,bIsJumpBullet);
    if (!bIsJumpBullet) return false;

	FVector Pos = HitResult.ImpactPoint;
	bool bBlock = Projectile->CurJumpCount >= MaxJumpCount;
	Projectile->NotifyJumpProjectile(bBlock);
    if (bBlock)
    {
    	// Projectile->InternalDetonate(EGrenadeDetonationType::Impact, HitResult);
    	PlayVFXAndSound(true, Projectile, Pos, Projectile->GetVelocity());
        return false;
    }
	
    const FVector InVel = Projectile->GetVelocity();
    const FVector ReflectDir = FMath::GetReflectionVector(InVel.GetSafeNormal(), HitResult.ImpactNormal.GetSafeNormal());
	FVector NewVel = ReflectDir * InVel;
	if (bSetJumpStartSpeed)
	{
		NewVel = ReflectDir * JumpStartSpeed;
	}
    auto* MoveComp = Projectile->FindComponentByClass<UNeonProjectileMovementComponent>();
	if (!MoveComp) return false;

    MoveComp->Velocity = NewVel;
    MoveComp->UpdateComponentVelocity();
    Projectile->CurJumpCount++;

    if (UPrimitiveComponent* CollisionComp = Projectile->CollisionSphere)
	{
		if (Projectile->LastJumpActor.IsValid())
		{
			AActor* PrevActor = Projectile->LastJumpActor.Get();
			CollisionComp->IgnoreActorWhenMoving(PrevActor, false);
			Projectile->MoveIgnoreActors.Remove(PrevActor);
		}

		if (AActor* HitActor = HitResult.GetActor())
		{
			Projectile->LastJumpActor = HitActor;
			CollisionComp->IgnoreActorWhenMoving(HitActor, true);
			Projectile->MoveIgnoreActors.Add(HitActor);
		}
		else
		{
			Projectile->LastJumpActor = nullptr;
		}
	}

	PlayVFXAndSound(false, Projectile, Pos, NewVel);
    return true;
}

void UProjectileFragment_JumpOnHit::PlayVFXAndSound(bool bBlock, ANeonProjectileBase* Projectile,const FVector& Pos,const FVector& NewVel) const
{
	if (bBlock)
	{
		if (BlockHitFx)
		{
			UNeonBlueprintFunctionLibrary::SpawnLocationAutoReleaseFX(Projectile, BlockHitFx,Pos, NewVel.Rotation(), BlockHitFxLifeTime, BlockHitFxDelayReleaseTime);
		}
		if (BlockSound)
		{
			UAkGameplayStatics::PostEventAtLocation(BlockSound, Pos,FRotator::ZeroRotator, Projectile);
		}
	}
	else
	{
		if (JumpHitFx)
		{
			UNeonBlueprintFunctionLibrary::SpawnLocationAutoReleaseFX(Projectile, JumpHitFx,Pos, NewVel.Rotation(), JumpHitFxLifeTime, JumpHitFxDelayReleaseTime);
		}
		if (JumpSound)
		{
			UAkGameplayStatics::PostEventAtLocation(JumpSound, Pos,FRotator::ZeroRotator, Projectile);
		}
	}
}
