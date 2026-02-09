// Fill out your copyright notice in the Description page of Project Settings.


#include "Equipment/Projectile/Fragments/ProjectileFragment_AOEBuff.h"

#include "AkGameplayStatics.h"
#include "TimerManager.h"
#include "Engine/World.h"
#include "Equipment/Projectile/NeonProjectileBase.h"
#include "Equipment/Projectile/Actor/NeonAOEActorBase.h"
#include "Equipment/Projectile/Actor/NeonPoisonAOEActor.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"


void UProjectileFragment_AOEBuff::OnProjectileExploded(ANeonProjectileBase* Projectile, const FVector& Location,
                                                       const FRotator& Rotation, EGrenadeDetonationType DetonationType, const FHitResult& HitResult) const
{
	if (!IsValid(Projectile) || !Projectile->GetWorld())
		return;
	
	TSubclassOf<ANeonAOEActorBase> SpawnClass = AOEActorClass;

	if (!SpawnClass)
	{
		SpawnClass = ANeonPoisonAOEActor::StaticClass();
	}
	if (bIsServerOnly && !Projectile->HasAuthority()) return;
	
	const FRotator SpawnRot = UKismetMathLibrary::MakeRotFromZ(HitResult.ImpactNormal);
	ANeonAOEActorBase* AOE = Projectile->GetWorld()->SpawnActorDeferred<ANeonAOEActorBase>(
		SpawnClass,
		FTransform(SpawnRot, Projectile->GetActorLocation()),
		Projectile->GetOwner(),
		Cast<APawn>(Projectile->GetOwner()),
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn
	);
	
	if (AOE)
	{
		FNeonAOEInitParamsBase BaseParams;
		BaseParams.InstigatorActor = Projectile->GetOwner();
		BaseParams.Radius = AreaRadius;
		BaseParams.TickInterval = TickInterval;
		BaseParams.DurationTime = AreaDuration;
		BaseParams.AreaColor = AreaColor;
		BaseParams.FadeTime = FadeTime;
		BaseParams.FadeCurve = FadeCurve;
		BaseParams.FadeTick = FadeTick;
		BaseParams.GasSound = GasSound;
		BaseParams.GasSoundEnd = GasSoundEnd;
		BaseParams.NiagaraEffect = NiagaraEffect;
		BaseParams.bShowDebug = bShowDebug;
		BaseParams.IndicatorWidgetClass = IndicatorWidgetClass;

		AOE->InitAOE(BaseParams);
		
		UGameplayStatics::FinishSpawningActor(AOE, FTransform(SpawnRot, Projectile->GetActorLocation()));
	}
}
