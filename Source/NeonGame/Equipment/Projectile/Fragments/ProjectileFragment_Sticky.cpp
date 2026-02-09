#include "ProjectileFragment_Sticky.h"

#include "ProjectileFragment_Trail.h"
#include "Base/Character/NeonCharacterBase.h"
#include "Equipment/Projectile/NeonProjectileBase.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Equipment/Projectile/NeonProjectileMovementComponent.h"
#include "GameFramework/Actor.h"

void UProjectileFragment_Sticky::OnProjectileLaunched(ANeonProjectileBase* Projectile,
                                                      const FProjectileLaunchParams& LaunchParams) const
{
	// 先清理一遍防止对象池旧数据残留
	CleanupAndDetach(Projectile);
	
	Super::OnProjectileLaunched(Projectile, LaunchParams);
}

void UProjectileFragment_Sticky::OnProjectileBounce(ANeonProjectileBase* Projectile, const FHitResult& HitResult) const
{
	Super::OnProjectileBounce(Projectile, HitResult);

	StickToTarget(Projectile, HitResult);
}

void UProjectileFragment_Sticky::OnProjectileExploded(ANeonProjectileBase* Projectile, const FVector& Location, const FRotator& Rotation, EGrenadeDetonationType DetonationType, const FHitResult& HitResult) const
{
	CleanupAndDetach(Projectile);
}

void UProjectileFragment_Sticky::StickToTarget(ANeonProjectileBase* Grenade, const FHitResult& HitResult) const
{
	if (!IsValid(Grenade) || !HitResult.GetComponent())
	{
		return;
	}
	bool bIsKeepWorld = LocationRule == EAttachmentRule::KeepWorld && RotationRule == EAttachmentRule::KeepWorld &&	ScaleRule == EAttachmentRule::KeepWorld;
	if (bIsKeepWorld)
	{
		Grenade->GetRootComponent()->AttachToComponent(
		HitResult.GetComponent(),
		FAttachmentTransformRules::KeepWorldTransform,
		HitResult.BoneName
		);
	
		if (Grenade->GetRootComponent())
		{
			FVector HitNormal = HitResult.Normal;
			FRotator BaseRotation = HitNormal.Rotation();

			FRotator ExtraRotation = FRotator::ZeroRotator;
			switch (Grenade->GetProjectileData().ForwardAxis)
			{
			case EGrenadeForwardAxis::Forward_X:
				ExtraRotation = FRotator(-90.0f, 0.f, 0.0f);
				break;
			case EGrenadeForwardAxis::Forward_Y:
				ExtraRotation = FRotator(0.0f, 0.0f, -90.0f);
				break;
			case EGrenadeForwardAxis::Forward_Z:
				ExtraRotation = FRotator(90.0f, 0.0f, 0.0f);
				break;
			}

			FRotator FinalRotation = BaseRotation + ExtraRotation;
			Grenade->SetActorRotation(FinalRotation);
		}
	}
	else
	{
		if (!HitResult.Component.IsValid())
		{
			return;
		}
		
		FTransform HitTransform;
		USkeletalMeshComponent* SkeletalComp = Cast<USkeletalMeshComponent>(HitResult.Component.Get());
		if (SkeletalComp)
		{
			if (HitResult.BoneName != NAME_None)
			{
				HitTransform = SkeletalComp->GetBoneTransform(HitResult.BoneName);
			} else
			{
				HitTransform = SkeletalComp->GetComponentTransform();
			}
		}
		else
		{
			HitTransform = HitResult.Component->GetComponentTransform();
		}

	
		const FTransform ProjectileTransform = Grenade->GetActorTransform();
		const FTransform RelativeTransform = ProjectileTransform.GetRelativeTransform(HitTransform);

		// TODO
		// FAttachmentTransformRules Rules = FAttachmentTransformRules(LocationRule, RotationRule, ScaleRule, false);

		auto RootComponent = Grenade->GetRootComponent();
		if (RootComponent)
		{
			RootComponent->AttachToComponent(
				HitResult.Component.Get(), 
				FAttachmentTransformRules::KeepRelativeTransform, 
				HitResult.BoneName
				);
		}

		Grenade->SetActorRelativeTransform(RelativeTransform);
	}

	FStickyGrenadeHandles& Handles = GrenadeHandleMap.FindOrAdd(Grenade);
	if (!Handles.Helper)
	{
		Handles.Helper = NewObject<UStickyGrenadeHelper>();
		Handles.Helper->Initialize(Grenade);
	}
	
	if (AActor* AttachedActor = HitResult.GetActor())
	{
	    Handles.AttachedActor = AttachedActor;
	    AttachedActor->OnDestroyed.AddUniqueDynamic(Handles.Helper.Get(), &UStickyGrenadeHelper::OnActorDestroyed);
	}

	if (ANeonCharacterBase* AttachedCharacter = Cast<ANeonCharacterBase>(HitResult.GetActor()))
	{
		AttachedCharacter->OnCharacterDeath.AddUniqueDynamic(Handles.Helper.Get(), &UStickyGrenadeHelper::OnCharacterDeath);
	}

	Grenade->ProjectileMovement->Deactivate();
	Grenade->SetRotationSimulate(false);
	
	if (bStopTrailWhileAttached)
	{
		if (auto TrailFragment = Grenade->FindProjectileFragmentByClass<UProjectileFragment_Trail>())
		{
			TrailFragment->StopTrailAndSound(Grenade);
		}
	}
}

void UStickyGrenadeHelper::OnActorDestroyed(AActor* DestroyedActor)
{
	if (ANeonProjectileBase* Grenade = LinkedGrenade)
	{
		Grenade->InternalDetonate(EGrenadeDetonationType::Timer, FHitResult());
	}
}

void UStickyGrenadeHelper::OnCharacterDeath(ACharacter* DestroyedActor)
{
	if (ANeonProjectileBase* Grenade = LinkedGrenade)
	{
		Grenade->InternalDetonate(EGrenadeDetonationType::Timer, FHitResult());
	}
}


