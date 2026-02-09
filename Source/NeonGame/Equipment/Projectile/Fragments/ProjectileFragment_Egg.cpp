
#include "Equipment/Projectile/NeonProjectileBase.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraComponent.h"
#include "AkGameplayStatics.h"
#include "Kismet/GameplayStatics.h"
#include "Components/SphereComponent.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "AkAudioEvent.h"
#include "Equipment/Projectile/NeonProjectileComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "ProjectileFragment_Egg.h"
#include "AI/Spawn/Hive/NeonAISpawnHiveDefines.h"
#include "AI/Spawn/Hive/NeonAISpawnHiveComponent.h"
#include "Tools/NeonLogSetting.h"



void UProjectileFragment_Egg::GetCollisionProfileNames(TArray<FString>& Options)
{
	const UCollisionProfile* CollisionProfile = UCollisionProfile::Get();
	if (CollisionProfile)
	{
		int32 NumProfiles = CollisionProfile->GetNumOfProfiles();
		for (int32 ProfileId = 0; ProfileId < NumProfiles; ++ProfileId)
		{
			const FCollisionResponseTemplate* ProfileTemplate = CollisionProfile->GetProfileByIndex(ProfileId);
			if (ProfileTemplate)
			{
				Options.Add(ProfileTemplate->Name.ToString());
			}
		}
	}
}

void UProjectileFragment_Egg::OnProjectileLaunched(ANeonProjectileBase* Projectile, const FProjectileLaunchParams& LaunchParams) const
{
	if (!IsValid(Projectile) || !Projectile->GetWorld())
	{
		return;
	}

	// NEON_UE_LOG(this, LogNeonProjectile, Log, TEXT("UProjectileFragment_Egg::OnGrenadeLaunched %p NetMode %d"),Grenade,Grenade->GetNetMode());
	if (UNeonAISpawnHiveComponent* LocalHiveComponent = const_cast<UNeonAISpawnHiveComponent*>(Cast<UNeonAISpawnHiveComponent>(LaunchParams.UserData)))
	{
		NeonGrenadeBindDataMap.FindOrAdd(Projectile, LocalHiveComponent);
		LocalHiveComponent->OnGrenadeLaunched(Projectile, LaunchParams);

		Projectile->CollisionSphere->IgnoreActorWhenMoving(LocalHiveComponent->GetOwner(), true);
		Projectile->SetProjectileCollisionProfileName(CollisionProfileName);
	}

}

void UProjectileFragment_Egg::OnProjectileExploded(ANeonProjectileBase* Projectile, const FVector& Location, const FRotator& Rotation, EGrenadeDetonationType DetonationType, const FHitResult& HitResult) const
{
	if (!IsValid(Projectile) || !Projectile->GetWorld())
	{
		return;
	}

	// NEON_UE_LOG(this, LogNeonProjectile, Log, TEXT("UProjectileFragment_Egg::OnGrenadeExploded %p NetMode %d"),Grenade,Grenade->GetNetMode());
	TWeakObjectPtr<UNeonAISpawnHiveComponent> OutRemovedValue;
	if (NeonGrenadeBindDataMap.RemoveAndCopyValue(Projectile, OutRemovedValue))
	{
		if (OutRemovedValue.IsValid())
		{
			UNeonAISpawnHiveComponent* LocalHiveComponent = const_cast<UNeonAISpawnHiveComponent*>(OutRemovedValue.Get());
			LocalHiveComponent->OnGrenadeExploded(Projectile);

			Projectile->SetProjectileIgnoreActorWhenMoving(LocalHiveComponent->GetOwner(), false);
			Projectile->SetProjectileCollisionProfileName(TEXT("Projectile"));
		}
	}
}

void UProjectileFragment_Egg::OnProjectileBounce(ANeonProjectileBase* Projectile, const FHitResult& HitResult) const
{
	if (!IsValid(Projectile) || !Projectile->GetWorld())
	{
		return;
	}
	// NEON_UE_LOG(this, LogNeonProjectile, Log, TEXT("UProjectileFragment_Egg::OnGrenadeHit %p NetMode %d"),Grenade,Grenade->GetNetMode());
	DoExplode(TWeakObjectPtr<ANeonProjectileBase>(Projectile));
}

void UProjectileFragment_Egg::DoExplode(TWeakObjectPtr<ANeonProjectileBase> Grenade) const
{
	if (!Grenade.IsValid())
	{
		return;
	}
	Grenade->InternalDetonate(EGrenadeDetonationType::Impact, FHitResult());
}
