#include "ProjectileFragment_ExplosionWarning.h"

#include "ProjectileFragment_AOEBuff.h"
#include "ProjectileFragment_Damage.h"
#include "Equipment/Projectile/NeonProjectileBase.h"
#include "GameFramework/Character.h"
#include "UI/IndicatorSystem/LyraIndicatorManagerComponent.h"
#include "Player/LyraPlayerController.h" // Required for GetLyraPlayerController
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Pawn.h"
#include "UI/IndicatorSystem/NeonIndicatorDescriptor.h"

class UProjectileFragment_Damage;

void UProjectileFragment_ExplosionWarning::OnProjectileExploded(ANeonProjectileBase* Projectile, const FVector& Location,
                                                                const FRotator& Rotation,
                                                                EGrenadeDetonationType DetonationType,
                                                                const FHitResult& HitResult) const
{
	Super::OnProjectileExploded(Projectile, Location, Rotation, DetonationType, HitResult);
	DestroyIndicator(Projectile);
}

void UProjectileFragment_ExplosionWarning::OnProjectileBounce(ANeonProjectileBase* Projectile,
	const FHitResult& HitResult) const
{
	Super::OnProjectileBounce(Projectile, HitResult);
	CreateIndicator(Projectile);
}

void UProjectileFragment_ExplosionWarning::CreateIndicator(ANeonProjectileBase* Grenade) const
{
	if (!IsValid(Grenade) || IndicatorWidgetClass.IsNull() || !Grenade->GetWorld())
	{
		return;
	}

	// Ensure we don't create multiple indicators for the same grenade instance by this fragment instance.
	if (GrenadeIndicators.Contains(Grenade) && GrenadeIndicators[Grenade].IsValid())
	{
		return;
	}
	
	// In a multiplayer context, indicators should typically only be shown on the local client.
	// We need to get the local player controller.
	APlayerController* PC = UGameplayStatics::GetPlayerController(Grenade, 0);
	ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(PC);
	if (!IsValid(LyraPC) || !LyraPC->IsLocalController())
	{
		// If not the local player, or if this is a dedicated server, don't create UI.
		return;
	}

	ULyraIndicatorManagerComponent* IndicatorManager = ULyraIndicatorManagerComponent::GetComponent(LyraPC);
	if (!IsValid(IndicatorManager))
	{
		return;
	}

	UNeonIndicatorDescriptor* NewIndicator = NewObject<UNeonIndicatorDescriptor>();
	if (!NewIndicator)
	{
		return;
	}

	NewIndicator->SetIndicatorClass(IndicatorWidgetClass);
	NewIndicator->SetSceneComponent(Grenade->GetRootComponent()); // Attach to the grenade itself
	NewIndicator->SetProjectionMode(EActorCanvasProjectionMode::ComponentBoundingBox);
	NewIndicator->SetBoundingBoxAnchor(FVector(0.5f, 0.5f, 1.0f)); // Top-center of bounding box
	NewIndicator->SetDataObject(Grenade); // Optional: pass the grenade as data object
	NewIndicator->SetVAlign(EVerticalAlignment::VAlign_Bottom);
	NewIndicator->SetAutoRemoveWhenIndicatorComponentIsNull(true);
	NewIndicator->SetClampToScreen(true); // Keep it on screen
	NewIndicator->SetScreenSpaceOffset(IndicatorScreenSpaceOffset);
	// Prefer per-instance item brush if the projectile has cached item data; fall back to fragment default.
	//if (Grenade->GetProjectileItemData().ItemWheelBrush.GetResourceObject())
	//{
	//	NewIndicator->SetBrush(Grenade->GetProjectileItemData().ItemWheelBrush);
	//}
	//else
	{
		NewIndicator->SetBrush(ItemBrush);
	}
	if (const auto Character = Cast<ACharacter>(Grenade->GetOwner()))
	{
		NewIndicator->SetOwningPlayerState(Character->GetPlayerState());
	}

	if (auto DamageFragment = Grenade->FindProjectileFragmentByClass<UProjectileFragment_Damage>())
	{
		float Range = FMath::Max(DamageFragment->ExplosionParams.ExplosionOuterRadius, DamageFragment->ExplosionParams.ExplosionInnerRadius);
		NewIndicator->SetIndicatorRange(Range);
	}
	
	IndicatorManager->AddIndicator(NewIndicator);
	GrenadeIndicators.Add(Grenade, NewIndicator);
}

void UProjectileFragment_ExplosionWarning::DestroyIndicator(ANeonProjectileBase* Grenade) const
{
	if (!IsValid(Grenade))
	{
		// Clean up any stale entries if Grenade is null but was in map
		for (auto It = GrenadeIndicators.CreateIterator(); It; ++It)
		{
			if (!It.Key().IsValid())
			{
				if (It.Value().Get())
				{
					It.Value()->UnregisterIndicator();
				}
				It.RemoveCurrent();
			}
		}
		return;
	}

	TWeakObjectPtr<UIndicatorDescriptor>* ExistingIndicator = GrenadeIndicators.Find(Grenade);
	if (ExistingIndicator && ExistingIndicator->IsValid())
	{
		ExistingIndicator->Get()->UnregisterIndicator();
	}
	GrenadeIndicators.Remove(Grenade);
}
