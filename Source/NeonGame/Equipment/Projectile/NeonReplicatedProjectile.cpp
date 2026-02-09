// Fill out your copyright notice in the Description page of Project Settings.


#include "Equipment/Projectile/NeonReplicatedProjectile.h"

#include "Fragments/Replicated/ProjectileFragment_Replicated.h"
#include "Net/UnrealNetwork.h"
#include "Net/NetPushModelHelpers.h"
#include "DataRegistrySubsystem.h"
#include "Components/CapsuleComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Character.h"

ANeonReplicatedProjectile::ANeonReplicatedProjectile()
{
	bReplicates = true;
	CurrentHealth = MaxHealth;
}

void ANeonReplicatedProjectile::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	FDoRepLifetimeParams SharedParams;
	SharedParams.bIsPushBased = true;
	SharedParams.Condition = COND_None;
	
	DOREPLIFETIME_WITH_PARAMS_FAST(ANeonReplicatedProjectile, MaxHealth, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ANeonReplicatedProjectile, CurrentHealth, SharedParams);
}

void ANeonReplicatedProjectile::SetInitialHealth(float InMaxHealth)
{
	MaxHealth = InMaxHealth;
	CurrentHealth = MaxHealth;
	MARK_PROPERTY_DIRTY_FROM_NAME(ANeonReplicatedProjectile, MaxHealth, this);
	MARK_PROPERTY_DIRTY_FROM_NAME(ANeonReplicatedProjectile, CurrentHealth, this);
}

void ANeonReplicatedProjectile::RecycleProjectile()
{
	if (HasAuthority())
	{
		DeactivateProjectile();
		SetLifeSpan(1.f);
	}
}

void ANeonReplicatedProjectile::OnRep_CurrentHealth()
{
	if (CurrentHealth <= 0.f)
	{
		// TODO YK no HitResult
		InternalDetonate(EGrenadeDetonationType::Timer, FHitResult());
	}
}

FNeonDamageResult ANeonReplicatedProjectile::ReceiveDamage(const FNeonDamageContext& DamageContext)
{
	for (UProjectileFragment* Fragment : InstancedFragments)
	{
		if (auto ReplicatedFragment = Cast<UProjectileFragment_Replicated>(Fragment))
		{
			ReplicatedFragment->OnProjectileReceiveDamage(this, DamageContext);
		}
	}
	return FNeonDamageResult();
}

void ANeonReplicatedProjectile::MulticastInitProjectile_Implementation(const FProjectileLaunchParams& LaunchParams)
{
	ActivateProjectile();
	SetActorTransform(LaunchParams.SpawnTransform);
	
	WeaponInstance = LaunchParams.WeaponInstance;
	uint64 Guid = LaunchParams.ProjectileGuid;
	SetProjectileGuid(Guid);
	SetProjectileShootID(LaunchParams.ShootID);
	if (ACharacter* Character = Cast<ACharacter>(GetOwner()))
	{
		if (Character->GetCapsuleComponent())
		{
			Character->GetCapsuleComponent()->IgnoreActorWhenMoving(this, true);
		}
		if (CollisionSphere)
		{
			CollisionSphere->IgnoreActorWhenMoving(Character, true);
		}
	}

	SetCustomData(LaunchParams.RegistryId, FProjectileDataLoadedDelegate::CreateLambda(
		[this, LaunchParams](bool bSuccess)
		{
			if (bSuccess)
			{
				const FProjectileData* GrenadeData = UDataRegistrySubsystem::Get()->GetCachedItem<FProjectileData>(LaunchParams.RegistryId);
				if (GrenadeData && GrenadeData->GrenadeDefinitionClass)
				{
					if (GrenadeData->GrenadeDefinitionClass)
					{
						SetProjectileDefinition(GrenadeData->GrenadeDefinitionClass);
					}
				}
				
				LaunchProjectile(LaunchParams);
			}

		}));

}
