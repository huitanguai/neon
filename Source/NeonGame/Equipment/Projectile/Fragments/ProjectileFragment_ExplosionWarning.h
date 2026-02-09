#pragma once

#include "CoreMinimal.h"
#include "ProjectileFragment.h"
#include "Styling/SlateBrush.h"
#include "Templates/SubclassOf.h"
#include "ProjectileFragment_ExplosionWarning.generated.h"

class ANeonProjectileBase;
class UUserWidget;
class UIndicatorDescriptor;
class ULyraIndicatorManagerComponent;

/**
 * Fragment that displays an explosion warning indicator for the grenade.
 */
UCLASS()
class NEONGAME_API UProjectileFragment_ExplosionWarning : public UProjectileFragment
{
	GENERATED_BODY()

public:
	// The widget class to use for the indicator.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ExplosionWarning")
	TSoftClassPtr<UUserWidget> IndicatorWidgetClass;

	// 会被覆盖
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ExplosionWarning")
	FSlateBrush ItemBrush;

	// Screen space offset for the indicator.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ExplosionWarning")
	FVector2D IndicatorScreenSpaceOffset = FVector2D(0.f, -50.f);

	// Called when the grenade explodes or is otherwise destroyed.
	virtual void OnProjectileExploded(ANeonProjectileBase* Projectile, const FVector& Location, const FRotator& Rotation, EGrenadeDetonationType DetonationType, const FHitResult& HitResult) const override;

	virtual void OnProjectileBounce(ANeonProjectileBase* Projectile, const FHitResult& HitResult) const override;
private:
	// Creates the indicator for the given grenade.
	void CreateIndicator(ANeonProjectileBase* Grenade) const;

	// Destroys the indicator for the given grenade.
	void DestroyIndicator(ANeonProjectileBase* Grenade) const;

	// Store indicator instances per grenade instance
	// Using TMap as a grenade can be instanced multiple times in the world
	// And this fragment is a UObject, shared among grenade instances of the same type.
	UPROPERTY(Transient)
	mutable TMap<TWeakObjectPtr<ANeonProjectileBase>, TWeakObjectPtr<UIndicatorDescriptor>> GrenadeIndicators;
};