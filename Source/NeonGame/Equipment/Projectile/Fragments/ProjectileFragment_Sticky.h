#pragma once

#include "CoreMinimal.h"
#include "Base/Character/NeonCharacterBase.h"
#include "ProjectileFragment.h"
#include "Components/SceneComponent.h"
#include "Equipment/Projectile/NeonProjectileBase.h"
#include "GameFramework/Character.h"
#include "ProjectileFragment_Sticky.generated.h"

UCLASS()
class NEONGAME_API UStickyGrenadeHelper : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION()
	void OnActorDestroyed(AActor* DestroyedActor);
	UFUNCTION()
	void OnCharacterDeath(ACharacter* DestroyedActor);

	void Initialize(ANeonProjectileBase* InGrenade)
	{
		LinkedGrenade = InGrenade;
	}

private:
	UPROPERTY()
	TObjectPtr<ANeonProjectileBase> LinkedGrenade;
};

USTRUCT()
struct FStickyGrenadeHandles
{
	GENERATED_BODY()

	TWeakObjectPtr<AActor> AttachedActor;

	UPROPERTY()
	TObjectPtr<UStickyGrenadeHelper> Helper;

	void Cleanup()
	{
		if (AttachedActor.IsValid() && Helper)
		{
			AttachedActor->OnDestroyed.RemoveDynamic(Helper.Get(), &UStickyGrenadeHelper::OnActorDestroyed);

			if (ANeonCharacterBase* AttachedCharacter = Cast<ANeonCharacterBase>(AttachedActor.Get()))
			{
				AttachedCharacter->OnCharacterDeath.RemoveDynamic(Helper.Get(),	&UStickyGrenadeHelper::OnCharacterDeath);
			}
		}


		
		AttachedActor = nullptr;
		Helper = nullptr;
	}
};

static TMap<TWeakObjectPtr<ANeonProjectileBase>, FStickyGrenadeHandles> GrenadeHandleMap;

/**
 * 投掷物黏着Fragment
 * 拥有这个Fragment会黏着到目标上
 */
UCLASS(DefaultToInstanced, EditInlineNew)
class NEONGAME_API UProjectileFragment_Sticky : public UProjectileFragment
{
	GENERATED_BODY()

public:
	virtual void OnProjectileLaunched(ANeonProjectileBase* Projectile, const FProjectileLaunchParams& LaunchParams) const override;
	
	virtual void OnProjectileBounce(ANeonProjectileBase* Projectile, const FHitResult& HitResult) const override;

	virtual void OnProjectileExploded(ANeonProjectileBase* Projectile, const FVector& Location, const FRotator& Rotation, EGrenadeDetonationType DetonationType, const FHitResult& HitResult) const override;

protected:
	// 黏的选项
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sticky")
	EAttachmentRule LocationRule = EAttachmentRule::KeepWorld;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sticky")
	EAttachmentRule RotationRule = EAttachmentRule::KeepWorld;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sticky")
	EAttachmentRule ScaleRule = EAttachmentRule::KeepWorld;

	// 黏住时是否关掉拖尾
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sticky")
	bool bStopTrailWhileAttached = false;

private:
	void StickToTarget(ANeonProjectileBase* Grenade, const FHitResult& HitResult) const;
};

static void CleanupAndDetach(ANeonProjectileBase* Grenade)
{
	if (!IsValid(Grenade)) return;

	if (auto Handles = GrenadeHandleMap.Find(Grenade))
	{
		if (Grenade->GetRootComponent() && Grenade->GetRootComponent()->GetAttachParent())
		{
			Grenade->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
		}
		Handles->Cleanup();
		GrenadeHandleMap.Remove(Grenade);
	}
}
