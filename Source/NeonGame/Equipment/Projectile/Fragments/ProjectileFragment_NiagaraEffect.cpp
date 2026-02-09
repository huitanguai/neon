// Fill out your copyright notice in the Description page of Project Settings.


#include "Equipment/Projectile/Fragments/ProjectileFragment_NiagaraEffect.h"

#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "Components/StaticMeshComponent.h"
#include "Equipment/Projectile/NeonProjectileBase.h"
#include "Materials/MaterialInstanceDynamic.h"


TMap<TWeakObjectPtr<ANeonProjectileBase>, TArray<TWeakObjectPtr<UNiagaraComponent>>> ProjectileEffectMap;

void UProjectileFragment_NiagaraEffect::OnProjectileLaunched(ANeonProjectileBase* Projectile, float LaunchVelocity,
                                                             float CustomExplodeDelay) const
{
	if (!Projectile || !Projectile->GetWorld())
	{
		return;
	}

	if (IsValid(SpawnNiagaraSystem))
	{
		FRotator SpawnRotator = (Projectile->GetActorRotation().Quaternion() * SpawnNiagaraParamConfig.Rotation.Quaternion()).Rotator();
		FVector SpawnLocation = Projectile->GetActorLocation() + SpawnRotator.RotateVector(SpawnNiagaraParamConfig.OffsetLocation);
		if (UNiagaraComponent* SpawnNiagaraComponentTem = UNiagaraFunctionLibrary::SpawnSystemAtLocation(Projectile, SpawnNiagaraSystem, SpawnLocation, SpawnRotator, SpawnNiagaraParamConfig.Scale))
		{
			ProjectileEffectMap.FindOrAdd(Projectile).Add(SpawnNiagaraComponentTem);
		}
	}
	
	if (IsValid(NiagaraSystem))
	{
		auto NiagaraComp = UNiagaraFunctionLibrary::SpawnSystemAttached(
			NiagaraSystem,
			Projectile->GetRootComponent(),
			NAME_None,
			SpawnNiagaraParamConfig.OffsetLocation,
			SpawnNiagaraParamConfig.Rotation,
			SpawnNiagaraParamConfig.Scale,
			EAttachLocation::SnapToTarget,
			true,
			ENCPoolMethod::None,
			true,
			true);
		
		// Server no niagara
		if (NiagaraComp)
		{
			ProjectileEffectMap.FindOrAdd(Projectile).Add(NiagaraComp);
		}
	}
	
	// Overlay Materials
	if (Projectile->GetNetMode() != NM_DedicatedServer && Projectile->GrenadeMesh && OverlayMaterial)
	{
		UMaterialInstanceDynamic* OverlayMID = Cast<UMaterialInstanceDynamic>(Projectile->GrenadeMesh->GetOverlayMaterial());
		if (!OverlayMID || OverlayMID->Parent != OverlayMaterial)
		{
			OverlayMID = UMaterialInstanceDynamic::Create(OverlayMaterial, Projectile->GrenadeMesh);
			Projectile->GrenadeMesh->SetOverlayMaterial(OverlayMID);
			if (bRenderCustomDepth && CustomDepthStencilValue > 0)
			{
				Projectile->GrenadeMesh->SetRenderCustomDepth(bRenderCustomDepth);
				Projectile->GrenadeMesh->SetCustomDepthStencilValue(CustomDepthStencilValue);
			}
		}

		if (OverlayMID)
		{
			for (const auto& KVP : MaterialParameters)
			{
				OverlayMID->SetScalarParameterValue(KVP.Key, KVP.Value);
			}
		}
	}	
}

void UProjectileFragment_NiagaraEffect::OnProjectileExploded(ANeonProjectileBase* Projectile, const FVector& Location,
                                                             const FRotator& Rotation, EGrenadeDetonationType DetonationType, const FHitResult& HitResult) const
{
	if (!Projectile || !Projectile->GetWorld())
	{
		return;
	}
	
	if  (TArray<TWeakObjectPtr<UNiagaraComponent>>* NiagaraCompWeakArrayPtr = ProjectileEffectMap.Find(Projectile))
	{
		for (TWeakObjectPtr<UNiagaraComponent> NiagaraCompWeakPtr : (*NiagaraCompWeakArrayPtr))
		{
			UNiagaraComponent* NiagaraComp = NiagaraCompWeakPtr.Get();
			if (IsValid(NiagaraComp))
			{
				NiagaraComp->Deactivate();
				NiagaraComp->DestroyComponent();
			}
		}
		ProjectileEffectMap.Remove(Projectile);
	}

	// Overlay Materials
	if (Projectile->GetNetMode() != NM_DedicatedServer && Projectile->GrenadeMesh && OverlayMaterial)
	{
		Projectile->GrenadeMesh->SetOverlayMaterial(nullptr);
		if (bRenderCustomDepth && CustomDepthStencilValue > 0)
		{
			Projectile->GrenadeMesh->SetRenderCustomDepth(!bRenderCustomDepth);
			Projectile->GrenadeMesh->SetCustomDepthStencilValue(0);
		}
	}
}
