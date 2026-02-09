#include "ProjectileFragment_Incendiary.h"

#include "AkGameplayStatics.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "Equipment/Projectile/NeonProjectileBase.h"
#include "TimerManager.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Base/Hit/NeonHitCommon.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "AkAudioEvent.h"
#include "Tools/NeonLogSetting.h"

struct FGrenadeBurnTimerHandles
{
	FTimerHandle BurnTickTimerHandle;
	FTimerHandle BurnDurationTimerHandle;
	float AccumulatedBurnTime = 0.0f;
	bool bIsBurning = false;
	UNiagaraComponent* FXComponent = nullptr;
	int32 BurningSoundID = AK_INVALID_PLAYING_ID;
	void Cleanup()
	{
		if (FXComponent)
		{
			FXComponent->Deactivate();
			FXComponent->DestroyComponent();
			FXComponent = nullptr;
		}
        
		if (BurningSoundID != AK_INVALID_PLAYING_ID)
		{
			NEON_UE_LOG(nullptr, LogNeonProjectile, Log, TEXT("UProjectileFragment_Incendiary::StartBurning StopBurning FGrenadeBurnTimerHandles BurningSoundID %d"),BurningSoundID);
			UNeonBlueprintFunctionLibrary::StopSoundEvent(BurningSoundID);
			BurningSoundID = AK_INVALID_PLAYING_ID;
		}
        
		bIsBurning = false;
		AccumulatedBurnTime = 0.0f;
	}
};

TMap<TWeakObjectPtr<ANeonProjectileBase>, FGrenadeBurnTimerHandles> GrenadeTimerMap;

void UProjectileFragment_Incendiary::OnProjectileBounce(ANeonProjectileBase* Projectile, const FHitResult& HitResult) const
{
	Super::OnProjectileBounce(Projectile, HitResult);

	FGrenadeBurnTimerHandles& TimerHandles = GrenadeTimerMap.FindOrAdd(Projectile);

	if (!TimerHandles.bIsBurning)
	{
		TimerHandles.bIsBurning = true;
		StartBurning(Projectile);
	}
}

void UProjectileFragment_Incendiary::OnProjectileLaunched(ANeonProjectileBase* Projectile, float LaunchVelocity, float CustomExplodeDelay) const
{
	if (!IsValid(Projectile))
	{
		return;
	}
	Projectile->StartFallbackTimer();
}

void UProjectileFragment_Incendiary::OnProjectileExploded(ANeonProjectileBase* Projectile, const FVector& Location, const FRotator& Rotation, EGrenadeDetonationType DetonationType,
                                                          const FHitResult& HitResult) const
{
	StopBurningAndExplode(Projectile);
}

void UProjectileFragment_Incendiary::StartBurning(ANeonProjectileBase* Grenade) const
{
	if (!IsValid(Grenade) || !Grenade->GetWorld())
	{
		return;
	}

	FGrenadeBurnTimerHandles& TimerHandles = GrenadeTimerMap.FindOrAdd(Grenade);

	// 设置燃烧效果的Timer
	FTimerDelegate BurnTickDelegate;
	BurnTickDelegate.BindUObject(const_cast<UProjectileFragment_Incendiary*>(this),
	                             &UProjectileFragment_Incendiary::HandleBurnTick,
	                             TWeakObjectPtr<ANeonProjectileBase>(Grenade));
	Grenade->GetWorld()->GetTimerManager().SetTimer(TimerHandles.BurnTickTimerHandle, BurnTickDelegate,
	                                                BurnTickInterval, true);

	// 设置燃烧持续时间的Timer
	FTimerDelegate BurnDurationDelegate;
	BurnDurationDelegate.BindUObject(const_cast<UProjectileFragment_Incendiary*>(this),
	                                 &UProjectileFragment_Incendiary::StopBurningAndExplode,
	                                 TWeakObjectPtr<ANeonProjectileBase>(Grenade));
	Grenade->GetWorld()->GetTimerManager().SetTimer(TimerHandles.BurnDurationTimerHandle, BurnDurationDelegate,
	                                                BurnDuration, false);
	if (!BurnEffect.IsNull() && Grenade)
	{
			TimerHandles.FXComponent = UNiagaraFunctionLibrary::SpawnSystemAttached(
			BurnEffect.LoadSynchronous(),
			Grenade->GetRootComponent(),
			NAME_None,
			FVector::ZeroVector,
			FRotator::ZeroRotator,
			EAttachLocation::KeepRelativeOffset,
			true
		);

	}
	
	if (!BurningSound.IsNull())
	{
		TimerHandles.BurningSoundID = UAkGameplayStatics::PostEvent(
			BurningSound.LoadSynchronous(),
			Grenade,
			0,
			FOnAkPostEventCallback(),
			true
		);
		NEON_UE_LOG(this, LogNeonProjectile, Log, TEXT("UProjectileFragment_Incendiary::StartBurning ANeonProjectileBase %p BurningSoundID %d"), Grenade,TimerHandles.BurningSoundID);
	}
	
	HandleBurnTick(Grenade);
}

void UProjectileFragment_Incendiary::HandleBurnTick(TWeakObjectPtr<ANeonProjectileBase> GrenadePtr) const
{
	ANeonProjectileBase* Grenade = GrenadePtr.Get();
	
	if (!IsValid(Grenade) || !Grenade->GetWorld())
	{
		if (GrenadePtr.IsValid())
		{
			FGrenadeBurnTimerHandles* TimerHandlesPtr = GrenadeTimerMap.Find(GrenadePtr);
			if (TimerHandlesPtr)
			{
				TimerHandlesPtr->Cleanup();
				if (UWorld* World = GrenadePtr->GetWorld())
				{
					World->GetTimerManager().ClearTimer(TimerHandlesPtr->BurnTickTimerHandle);
					World->GetTimerManager().ClearTimer(TimerHandlesPtr->BurnDurationTimerHandle);
				}
				GrenadeTimerMap.Remove(GrenadePtr);
			}
		}
		return;
	}

	FGrenadeBurnTimerHandles* TimerHandlesPtr = GrenadeTimerMap.Find(Grenade);
	if (!TimerHandlesPtr || !TimerHandlesPtr->bIsBurning)
	{
		return; // 未在燃烧状态
	}

	UWorld* World = GrenadePtr->GetWorld();
	if (!World || World->GetNetMode() == NM_Client)
	{
		return;
	}

	TArray<AActor*> OverlappedActors;
	TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECollisionChannel::ECC_Pawn));

	UKismetSystemLibrary::SphereOverlapActors(
		Grenade->GetWorld(),
		Grenade->GetActorLocation(),
		BurnRadius,
		ObjectTypes,
		AActor::StaticClass(),
		TArray<AActor*>(),
		OverlappedActors
	);

	for (AActor* Target : OverlappedActors)
	{
		if (IsValid(Target))
		{
			ApplyBurnDamageToTarget(Grenade, Target);
		}
	}
}

void UProjectileFragment_Incendiary::StopBurningAndExplode(TWeakObjectPtr<ANeonProjectileBase> GrenadePtr) const
{
	ANeonProjectileBase* Grenade = GrenadePtr.Get();
	if (!IsValid(Grenade) || !Grenade->GetWorld())
	{
		if (GrenadePtr.IsValid())
		{
			auto* TimerHandles = GrenadeTimerMap.Find(GrenadePtr);
			if (TimerHandles)
			{
				TimerHandles->Cleanup();
			}
			GrenadeTimerMap.Remove(GrenadePtr);
		}
		return;
	}

	FGrenadeBurnTimerHandles* TimerHandlesPtr = GrenadeTimerMap.Find(Grenade);
	if (TimerHandlesPtr)
	{
		Grenade->GetWorld()->GetTimerManager().ClearTimer(TimerHandlesPtr->BurnTickTimerHandle);
		Grenade->GetWorld()->GetTimerManager().ClearTimer(TimerHandlesPtr->BurnDurationTimerHandle);
		TimerHandlesPtr->Cleanup();
	}

	Grenade->InternalDetonate(EGrenadeDetonationType::Timer, FHitResult());
	GrenadeTimerMap.Remove(Grenade);
}

void UProjectileFragment_Incendiary::ApplyBurnDamageToTarget(ANeonProjectileBase* Grenade, AActor* Target) const
{
	if (!IsValid(Grenade) || !IsValid(Target) || !Grenade->GetOwner())
	{
		return;
	}

	FHitResult LineOfSightHit;
	if (CheckLineOfSight(Grenade, Target, Grenade->GetActorLocation(), LineOfSightHit))
	{
		FNeonDamageContext DamageContext;
		DamageContext.Damage = BurnDamagePerSecond * BurnTickInterval;
		DamageContext.Instigator = Grenade->GetOwner();
		DamageContext.DamageCauser = Grenade;
		DamageContext.CommonDamageInfo.OverrideSameTeamDamageMultiplier = FriendlyDamageRatio;
		DamageContext.DamageHitResult.TraceStart = Grenade->GetActorLocation();
		DamageContext.DamageHitResult.Location = Target->GetActorLocation();
		UNeonHitCommon::ApplyDamage(Target, DamageContext);
	}
}

bool UProjectileFragment_Incendiary::CheckLineOfSight(ANeonProjectileBase* Grenade, AActor* Target, const FVector& Origin,
                                                   FHitResult& OutHitResult) const
{
	if (!IsValid(Grenade) || !IsValid(Target))
	{
		return false;
	}

	FCollisionQueryParams TraceParams(SCENE_QUERY_STAT(IncendiaryLOS), true, Grenade);
	TraceParams.AddIgnoredActor(Grenade);

	bool bHit = Grenade->GetWorld()->LineTraceSingleByChannel(
		OutHitResult,
		Origin,
		Target->GetActorLocation(),
		ECC_Visibility,
		TraceParams
	);

	if (bHit && OutHitResult.GetActor() == Target)
	{
		return true;
	}
	return false;
}
