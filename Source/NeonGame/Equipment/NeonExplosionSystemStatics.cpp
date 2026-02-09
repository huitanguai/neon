// Fill out your copyright notice in the Description page of Project Settings.


#include "Equipment/NeonExplosionSystemStatics.h"

#include "CollisionQueryParams.h"
#include "DrawDebugHelpers.h"
#include "AI/Character/NeonAICharacter.h"
#include "Base/Hit/NeonHitCommon.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Engine.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Physics/LyraCollisionChannels.h"
#include "Projectile/NeonProjectileBase.h"
#include "Projectile/Subsystem/NeonProjectileSubsystem.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Weapons/NeonGlobalWeaponDataAsset.h"
#include "Weapons/NeonGlobalWeaponSubsystem.h"
#include "Weapons/NeonShootWeaponInstance.h"

#define IS_STANDALONE_OR_DEDICATED(NetMode) ((NetMode) <= NM_DedicatedServer)

static TAutoConsoleVariable<bool> CVarProjectileExplosionDrawDebug(TEXT("NeonProjectileExplosion.ShouldDrawDebug"),
	false,
	TEXT("When set to true or 1 will draw debug drawings of explosion range."));


void UNeonExplosionSystemStatics::GetTargetsInExplosionRange(UObject* WorldContext, FVector Origin,
                                                             const FNeonExplosionParams& Params, TArray<AActor*>& OutActors,
                                                             const TArray<AActor*>& ActorsToIgnore)
{
	if (!WorldContext)
	{
		return;
	}
	const float MaxRadius = FMath::Max(Params.ExplosionOuterRadius, Params.ImpulseRadius);
	UKismetSystemLibrary::SphereOverlapActors(
		WorldContext,
		Origin,
		MaxRadius,
		Params.DamageObjectTypeQueries,
		AActor::StaticClass(),
		ActorsToIgnore,
		OutActors
	);

	#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
		ENetMode NetMode = WorldContext->GetWorld()->GetNetMode();
		const bool bShouldDrawDebug = CVarProjectileExplosionDrawDebug.GetValueOnGameThread();
		if (bShouldDrawDebug)
		{
			FColor UseColor = (IS_STANDALONE_OR_DEDICATED(NetMode)) ? FColor::Red : FColor::Green;
			DrawDebugSphere(WorldContext->GetWorld(), Origin, Params.ImpulseRadius, 10.0f, UseColor, false, 10.0f);
		}
	#endif
}

float UNeonExplosionSystemStatics::CalculateDamageRatio(float Distance, const FNeonExplosionParams& Params)
{
	if (Distance <= Params.ExplosionInnerRadius)
	{
		return 1.0f;
	}

	if (!Params.DamageAttenuationCurve.IsNull())
	{
		if (UCurveFloat* LoadedCurve = Params.DamageAttenuationCurve.LoadSynchronous())
		{
			const float RangePercent = FMath::GetRangePct(Params.ExplosionInnerRadius, Params.ExplosionOuterRadius, Distance);
			return FMath::Clamp(LoadedCurve->GetFloatValue(RangePercent), 0.0f, 1.0f);
		}
	}

	// 默认线性衰减
	return 1.0f - FMath::Clamp((Distance - Params.ExplosionInnerRadius) / (Params.ExplosionOuterRadius - Params.ExplosionInnerRadius), 0.0f, 1.0f);
}

float UNeonExplosionSystemStatics::CalculateImpulseRatio(float Distance, const FNeonExplosionParams& Params)
{
	if (Distance >= Params.ImpulseRadius || Params.ImpulseRadius <= 0.f)
	{
		return 0.f;
	}
	
	if (!Params.ImpulseHitAttenuationCurve.IsNull())
	{
		if (UCurveFloat* Curve = Params.ImpulseHitAttenuationCurve.LoadSynchronous())
		{
			const float RangePercent = FMath::GetRangePct(0.0f, Params.ImpulseRadius, Distance);
			return FMath::Max(Curve->GetFloatValue(RangePercent), 0.0f);
		}
	}
	
	return 0.f;
}

float UNeonExplosionSystemStatics::CalculateRatio(float Distance, const FNeonExplosionParams& Params)
{
	if (Distance >= Params.ImpulseRadius || Params.ImpulseRadius <= 0.f)
	{
		return 0.f;
	}

	if (Distance > Params.ExplosionOuterRadius && Distance < Params.ImpulseRadius)
	{
		return CalculateImpulseRatio(Distance, Params);
	}
	else if (Distance <= Params.ExplosionOuterRadius)
	{
		return CalculateDamageRatio(Distance, Params);
	}
	
	return 1.0f;
}

bool UNeonExplosionSystemStatics::CheckLineOfSight(UObject* WorldContext,FVector Origin,AActor* Target,const FNeonExplosionParams& Params,FHitResult& OutHitResult,const TArray<AActor*>& InActorsToIgnore,bool bShouldReturnPhysicalMaterial)
{
    if (!Target) return false;
    UWorld* World = GEngine->GetWorldFromContextObjectChecked(WorldContext);
    if (!World)
    {
        return false;
    }
	
	TArray<AActor*> IgnoreCopy = InActorsToIgnore;
	IgnoreCopy.Remove(Target);
	if (AActor* WorldContextActor = Cast<AActor>(WorldContext))
	{
		IgnoreCopy.Add(WorldContextActor);
	}
    const ECollisionChannel TraceChannel = ECC_Visibility;
    {
    	FCollisionQueryParams ParamsQuery(SCENE_QUERY_STAT(ExplosionLineOfSight), /*bTraceComplex*/ true);
    	ParamsQuery.bReturnPhysicalMaterial = bShouldReturnPhysicalMaterial;
    	ParamsQuery.AddIgnoredActors(IgnoreCopy);
    	bool bHit = World->LineTraceSingleByChannel(
			OutHitResult,
			Origin,
			Target->GetActorLocation(),
			TraceChannel,
			ParamsQuery
		);
    	if (bHit && OutHitResult.GetActor() == Target)
    	{
    		return true;
    	}
    }
	
    if (Params.bUseMultiOriginLineTrace)
    {
        static const TArray<FVector> Directions = {
            FVector::UpVector,
            FVector::ForwardVector,
            FVector::LeftVector,
            FVector::RightVector,
            FVector::BackwardVector,
            FVector::DownVector,
        };
 
        for (const FVector& Dir : Directions)
        {
            const FVector RawExtendPoint = Origin + Dir * Params.ExplosionOuterRadius;
            FVector ExtendPoint = RawExtendPoint;
            // 从 Origin 到 ExtendPoint 先做一次检测，看是否被阻挡
            {
                FCollisionQueryParams ParamsQuery(SCENE_QUERY_STAT(ExplosionExtendBlock), true);
                ParamsQuery.bReturnPhysicalMaterial = false; 
                ParamsQuery.AddIgnoredActors(IgnoreCopy);
                FHitResult ExtendHit;
                bool bBlocked = World->LineTraceSingleByChannel(
                    ExtendHit,
                    Origin,
                    ExtendPoint,
                    TraceChannel,
                    ParamsQuery
                );
                if (bBlocked)
                {
                    ExtendPoint -= Dir * 10.0f;
                }
            }
 
            //从 ExtendPoint -> Target 再做一次检测
            {
                FCollisionQueryParams ParamsQuery(SCENE_QUERY_STAT(ExplosionMultiOriginLOS), true);
                ParamsQuery.bReturnPhysicalMaterial = bShouldReturnPhysicalMaterial;
                ParamsQuery.AddIgnoredActors(IgnoreCopy);
                FHitResult MultiHit;
                bool bHit = World->LineTraceSingleByChannel(
                    MultiHit,
                    ExtendPoint,
                    Target->GetActorLocation(),
                    TraceChannel,
                    ParamsQuery
                );
                if (bHit && MultiHit.GetActor() == Target)
                {
                    OutHitResult = MultiHit;
                    OutHitResult.Distance = FVector::Dist(Origin, Target->GetActorLocation());
                    return true;
                }
            }
        }
    }
	
    return false;
}

bool UNeonExplosionSystemStatics::CheckAdditionalHitPoints(UObject* WorldContext, const FVector& Origin, const TArray<FVector>& AdditionalHitPoints, const TArray<AActor*>& InActorsToIgnore, AActor* Target, FHitResult& OutHitResult, bool bShouldReturnPhysicalMaterial)
{
	if (!Target || AdditionalHitPoints.IsEmpty())
	{
		return false;
	}

	UWorld* World = GEngine->GetWorldFromContextObjectChecked(WorldContext);

	TArray<AActor*> IgnoreCopy = InActorsToIgnore;
	IgnoreCopy.Remove(Target);

	for (const FVector& HitPoint : AdditionalHitPoints)
	{
		FCollisionQueryParams TraceParams(
			SCENE_QUERY_STAT(CheckAdditionalHitPoints),
			/*bTraceComplex=*/ true
		);
		TraceParams.bReturnPhysicalMaterial = bShouldReturnPhysicalMaterial;
		// 忽略起点自己和传入需要忽略的 Actor
		TraceParams.AddIgnoredActors(IgnoreCopy);

		bool bHit = World->LineTraceSingleByChannel(
			OutHitResult,
			Origin,
			HitPoint,
			Lyra_TraceChannel_Weapon,
			TraceParams
		);

		if (bHit && OutHitResult.GetActor() == Target)
		{
			return true; // 命中了目标
		}
	}

	return false; // 全部额外点都没命中
}

void UNeonExplosionSystemStatics::ApplyExplosionDamage(AActor* Instigator, AActor* DamageCauser, AActor* Target,
                                                       const FHitResult& HitResult, const FNeonExplosionParams& Params, const float& DamageRatio)
{
	if (!DamageCauser) return;
	
	FNeonDamageContext DamageContext;
	DamageContext.Instigator = Instigator;
	DamageContext.DamageCauser = DamageCauser;
	DamageContext.DamageHitResult = HitResult;
	DamageContext.Damage = Params.BaseDamage * DamageRatio;
	DamageContext.CommonDamageInfo = Params.CommonDamageConfig;
	DamageContext.DamageCauserExtendInfo.CauserOrigin = HitResult.TraceStart;

	if (ANeonProjectileBase* ProjectileBase = Cast<ANeonProjectileBase>(DamageCauser))
	{
		if (ProjectileBase->WeaponInstance.Get())
		{
			int32 AttackLevelAdd = 0;
			DamageContext.CommonDamageInfo.AttackLevel += AttackLevelAdd;
			
			float BulletLevelDamageMultiplier = 1.f;
			UNeonBlueprintFunctionLibrary::GetCurrentMagazineItemIDExtraAdd(ProjectileBase, ProjectileBase->WeaponInstance->GetCurrentMagazineItemID(), BulletLevelDamageMultiplier, AttackLevelAdd);
			DamageContext.Damage *= BulletLevelDamageMultiplier;
		}
	}
	
	const float Distance = HitResult.Distance;
	if (Distance <= Params.ExplosionInnerRadius)
	{
		DamageContext.DamageCauserExtendInfo.DamageRadius = Params.ExplosionInnerRadius;
		DamageContext.DamageTypeTag = Params.InnerDamageTypeTag;
	}
	else if (Distance <= Params.ExplosionOuterRadius)
	{
		DamageContext.DamageCauserExtendInfo.DamageRadius = Params.ExplosionOuterRadius;
		DamageContext.DamageTypeTag = Params.OuterDamageTypeTag;
	}
	else if (Distance <= Params.ImpulseRadius)
	{
		DamageContext.Damage = 0.0f;
		DamageContext.DamageCauserExtendInfo.DamageRadius = Params.ImpulseRadius;
		DamageContext.DamageTypeTag = Params.ImpulseTypeTag;
		const float ImpulseRatio = CalculateImpulseRatio(Distance, Params);
		DamageContext.CommonDamageInfo.HitVal = ImpulseRatio;
	}
	
	UE_LOG(LogTemp, Log, TEXT("UNeonExplosionSystemStatics::ApplyExplosionDamage Projectile %p Target %s DamageTypeTag %s Damage %.2f Distance %.2f HitVal %.2f"),
		DamageCauser,*Target->GetName(),*DamageContext.DamageTypeTag.ToString(),DamageContext.Damage,Distance,DamageContext.CommonDamageInfo.HitVal);
	UNeonHitCommon::ApplyDamage(Target, DamageContext);
}

void UNeonExplosionSystemStatics::ApplyImpactToTarget(AActor* DamageCauser, AActor* Target, const float& ImpulseVelocity)
{
	if(!Target || !DamageCauser)
	{
		return;
	}
	ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(Target);
	if (!AICharacter)
	{
		return;
	}
	FVector Dir = Target->GetActorLocation() - DamageCauser->GetActorLocation();
	FVector Impulse = ImpulseVelocity * Dir;
	AICharacter->LaunchCharacter(Impulse, true, true);
}

void UNeonExplosionSystemStatics::ApplyExplosionDamageAndImpact(AActor* Instigator, AActor* DamageCauser, AActor* Target, const FHitResult& HitResult, const FNeonExplosionParams& Params, const float& DamageRatio, const float& ImpulseVelocity)
{
	ApplyExplosionDamage(Instigator,DamageCauser,Target,HitResult,Params,DamageRatio);
	if (ImpulseVelocity > 0)
	{
		ApplyImpactToTarget(DamageCauser,Target,ImpulseVelocity);
	}
}

TArray<FVector> UNeonExplosionSystemStatics::GetTargetAdditionalHitPoints(UObject* WorldContext, const AActor* Target)
{
	TArray<FVector> HitPoints;
	if (!Target) return HitPoints;

	UNeonProjectileSubsystem* GrenadeSystem = WorldContext->GetWorld()->GetSubsystem<UNeonProjectileSubsystem>();
	if (!GrenadeSystem) return HitPoints;

	const TArray<FName>* BoneNames = GrenadeSystem->GetBoneCheckConfig(Target->GetClass());
	if (!BoneNames) return HitPoints;

	if (USkeletalMeshComponent* SkeletalMesh = Target->FindComponentByClass<USkeletalMeshComponent>())
	{
		for (const FName& BoneName : *BoneNames)
		{
			FVector BoneLocation = SkeletalMesh->GetBoneLocation(BoneName);
			if (!BoneLocation.IsZero())
			{
				HitPoints.Add(BoneLocation);
			}
		}
	}

	return HitPoints;
}
