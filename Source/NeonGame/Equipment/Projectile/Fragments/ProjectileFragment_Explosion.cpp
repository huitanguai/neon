#include "ProjectileFragment_Explosion.h"
#include "Equipment/Projectile/NeonProjectileBase.h"
#include "NiagaraFunctionLibrary.h"
#include "AkGameplayStatics.h"
#include "Camera/CameraShakeBase.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "AkAudioEvent.h"
#include "ProjectileFragment_Damage.h"
#include "Character/LyraCharacter.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Weapons/NeonShootWeaponInstance.h"

void UProjectileFragment_Explosion::OnProjectileExploded(ANeonProjectileBase* Projectile, const FVector& Location,
                                                         const FRotator& Rotation, EGrenadeDetonationType DetonationType,
                                                         const FHitResult& HitResult) const
{
	Super::OnProjectileExploded(Projectile, Location, Rotation, DetonationType, HitResult);

	const FVector& LocalScale = bUseProjectileActorScale ? Projectile->GetActorScale() : FVector(1.0f);
	if (auto DamageFragment = Projectile->FindProjectileFragmentByClass<UProjectileFragment_Damage>())
	{
		PlayExplodedEffect(Projectile,Location,Rotation,DamageFragment,LocalScale);
	}
}

void UProjectileFragment_Explosion::PlayExplodedEffect(AActor* Owner, const FVector& Location, const FRotator& Rotation,
	const UProjectileFragment_Damage* DamageFragment, FVector NiagaraLocalScale) const
{
	if (!IsValid(Owner)) return;
	UWorld* World = Owner->GetWorld();
	if (!IsValid(World)) return;
	APlayerController* TargetPC = Owner->GetWorld()->GetFirstPlayerController();
	if (!IsValid(TargetPC)) return;
	
		// 播放爆炸特效
	if (!ExplosionEffect.IsNull())
	{
		// 特效面向玩家
		FRotator EffectRotation = FRotator::ZeroRotator;
		if (TargetPC)
		{
			if (APawn* Pawn = TargetPC->GetPawn())
			{
				FVector PlayerLocation = Pawn->GetActorLocation();
				FVector DirectionToPlayer = (PlayerLocation - Location).GetSafeNormal();
				// 计算特效到玩家的方向 X轴正方向指向玩家
				EffectRotation = FRotationMatrix::MakeFromX(DirectionToPlayer).Rotator();
			}
		}
		if (auto Effect = ExplosionEffect.LoadSynchronous())
		{
			UNeonBlueprintFunctionLibrary::SpawnLocationAutoReleaseFX(World,
				Effect,
				Location,
				EffectRotation,
				ExplosionEffectLiftime,ExplosionEffectDelayReleaseTime,NiagaraLocalScale);

		}
	}

	// 播放爆炸贴花
	if (!DecalMaterial.IsNull())
	{
		FHitResult DecalHitResult;
		TArray<TWeakObjectPtr<const AActor>> MoveIgnoreActors;
		MoveIgnoreActors.Add(Owner);
		if (UNeonBlueprintFunctionLibrary::NeonShootWeaponSingleTrace(Owner,Location,Location - FVector::UpVector * DecalHitTraceDistance,
					0,false,DecalHitResult,MoveIgnoreActors))
		{
			if(UPrimitiveComponent* HitComp = DecalHitResult.GetComponent())
			{
				FDecalSpawnParameters DecalSpawnParameters;
				DecalSpawnParameters.DecalMaterial = DecalMaterial.LoadSynchronous();
				DecalSpawnParameters.DecalSize = DecalSize;
				DecalSpawnParameters.DecalFadeScreenSize = DecalFadeScreenSize;
				DecalSpawnParameters.DecalFadeStartDelay = DecalFadeStartDelay;
				DecalSpawnParameters.DecalFadeDuration = DecalFadeDuration;
				UNeonBlueprintFunctionLibrary::SpawnTripleDecals(Owner,DecalSpawnParameters,HitComp,DecalHitResult.BoneName,
					Location,DecalHitResult.Normal);
			}
		}	
	}

	// 播放爆炸音效
	if (!ExplosionSound.IsNull())
	{
		UAkGameplayStatics::PostEventAtLocation(
			ExplosionSound.LoadSynchronous(),
			Location,
			Rotation,
			Owner
		);
	}

	// 镜头抖动
	if (CameraShake)
	{
		if (TargetPC && TargetPC->PlayerCameraManager && TargetPC->IsLocalController())
		{
			APawn* Pawn = TargetPC->GetPawn();
			if (Pawn)
			{
				const FVector PawnLocation = Pawn->GetActorLocation();
				const float Distance = FVector::Dist(Location, PawnLocation);

				if (DamageFragment)
				{
					float Range = FMath::Max(DamageFragment->ExplosionParams.ExplosionOuterRadius, DamageFragment->ExplosionParams.ExplosionInnerRadius);
					// 计算衰减强度
					float FalloffIntensity = 0.0f;
				
					if (Distance > Range && CameraShakeRadius > Range)
					{
						FalloffIntensity = 1.0f - FMath::Clamp((Distance - Range) / (CameraShakeRadius - Range), 0.0f, 1.0f);
					}

					// 指数衰减
					FalloffIntensity = FMath::Pow(FalloffIntensity, 2.0f); 

					if (FalloffIntensity > 0.0f)
					{
						TargetPC->PlayerCameraManager->StartCameraShake(
							CameraShake, FalloffIntensity, ECameraShakePlaySpace::CameraLocal, FRotator::ZeroRotator);
					}
				}
			}
		}
	}
}
