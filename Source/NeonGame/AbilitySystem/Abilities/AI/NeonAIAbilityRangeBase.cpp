// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonAIAbilityRangeBase.h"

#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "AbilitySystem/Abilities/NeonGameplayAbility_Range.h"
#include "AbilitySystem/Abilities/Hero/Hero1002/Base/NeonBehaviorProjectileBase.h"
#include "AI/NeonAIBlueprintLibrary.h"
#include "AI/Character/NeonAIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Components/CapsuleComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"

UNeonAIAbilityRangeBase::UNeonAIAbilityRangeBase()
{
	bCheckTargetActor = true;
	TraceRange=45.f;
}

bool UNeonAIAbilityRangeBase::CanActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                                 const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags,
                                                 const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	return Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags);
}

void UNeonAIAbilityRangeBase::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{	
	if (auto BBComponent = GetNeonAIController()->GetBlackboardComponent())
	{
		TargetActor = Cast<AActor>(BBComponent->GetValueAsObject(TargetActorKeyName));
		if (!TargetActor)
		{
			K2_CancelAbility();
			return;
		}
		OriginalTargetLocation = TargetActor->GetActorLocation();
	}

	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
}

void UNeonAIAbilityRangeBase::EndAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility, bool bWasCancelled)
{
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UNeonAIAbilityRangeBase::SpawnMultiProjectile()
{
	if (!GetTargetActor())
	{
		return;
	}
	float AngleTarget=AngleBetweenVector(GetAvatarActorFromActorInfo()->GetActorForwardVector(),(GetTargetActor()->GetActorLocation()-GetAvatarActorFromActorInfo()->GetActorLocation()).GetSafeNormal(0.0001));
	FTransform SpawnTransform;
	ACharacter*Character=Cast<ACharacter>(GetAvatarActorFromActorInfo());
	if (AngleTarget > TraceRange)
	{
        FRotator TargetRotator(SpawnRotator.Pitch+FMath::FRandRange(CahcePitch*-1.0, .0),SpawnRotator.Yaw+FMath::FRandRange(BRadius*-1.0,BRadius),SpawnRotator.Roll);
		SpawnTransform=FTransform(TargetRotator,SpawnProjectileLocation,FVector(1.0,1.0,1.0));
		
		AActor* actor=GetWorld()->SpawnActorDeferred<AActor>(ProjectileBaseClass,SpawnTransform,Character,Character);
		UGameplayStatics::FinishSpawningActor (actor,SpawnTransform);

	}
	else
	{
		CurrentLocationB=GetTargetActor()->GetActorLocation();
		FVector Location=GetAvatarActorFromActorInfo()->GetActorLocation();
		CurrentDistance=FVector::DistXY(CurrentLocationB, Location);
		CacheRate=CurrentDistance/DistanceB;
		if (CurrentDistance>=DistanceB)
		{
			CahcePitch=ARadius*(VelocityWeight/DistanceFarRage)*CacheRate;
		}
		else
		{
			CahcePitch=ARadius*(VelocityWeight/DistanceCloseRage)*CacheRate;
		}
		auto R1=UKismetMathLibrary::FindLookAtRotation(SpawnProjectileLocation,CacheBLocation);
		auto R2=UKismetMathLibrary::FindLookAtRotation(SpawnProjectileLocation,CurrentLocationB);
		float  LocLerp=UNeonBlueprintFunctionLibrary::LerpAngle(R1.Yaw,R2.Yaw,AlphaRate);
		//LocLerp+FMath::FRandRange(BRadius*-1.f, BRadius);
		auto LocSpawnRotation=FRotator(R1.Pitch+FMath::FRandRange(CahcePitch*(-1.f),0.f),LocLerp+FMath::FRandRange(BRadius*(-1.f), BRadius),R1.Roll);
        SpawnRotator=LocSpawnRotation;
		SpawnTransform=FTransform(LocSpawnRotation,SpawnProjectileLocation,FVector(1.0,1.0,1.0));

		AActor* actor=GetWorld()->SpawnActorDeferred<AActor>(ProjectileBaseClass,SpawnTransform,Character,Character);
		UGameplayStatics::FinishSpawningActor (actor,SpawnTransform);

	}
	SpawnMultiProjectileAfter();
}

void UNeonAIAbilityRangeBase::SpawnSingleProjectile()
{
	if (!GetTargetActor())
	{
		return;
	}
	FRotator R1=UKismetMathLibrary::FindLookAtRotation(SpawnProjectileLocation,CacheBLocation);
	ACharacter*Character=Cast<ACharacter>(GetAvatarActorFromActorInfo());
	FTransform SpawnTransform(R1,SpawnProjectileLocation,FVector(1.0,1.0,1.0));
	AActor* actor=GetWorld()->SpawnActorDeferred<AActor>(ProjectileBaseClass,SpawnTransform,Character,Character);
	UGameplayStatics::FinishSpawningActor (actor,SpawnTransform);

}

void UNeonAIAbilityRangeBase::BeforeSpawnProjectile()
{
	if (!GetTargetActor())
	{
		return;
	}
	CacheBLocation=GetTargetActor()->GetActorLocation();
	DistanceB=FVector::DistXY(CacheBLocation,GetAvatarActorFromActorInfo()->GetActorLocation());
	ACharacter*Character=Cast<ACharacter>(GetAvatarActorFromActorInfo());
	if (!Character)
	{
		K2_EndAbility();
	}
	SpawnProjectileLocation=Character->GetMesh()->GetSocketLocation(InSocketName);
}

float UNeonAIAbilityRangeBase::AngleBetweenVector(const FVector& From, const FVector& To)
{
	float AngleRad = FMath::Acos(FVector::DotProduct(From, To));
	float AngleDeg = FMath::RadiansToDegrees(AngleRad);
	//return FMath::RadiansToDegrees(FMath::Acos(From.GetSafeNormal() | To.GetSafeNormal()));
	return AngleDeg;
}

bool UNeonAIAbilityRangeBase::IsInRangeAngle()
{
	
	float AngleRad = FMath::Acos(FVector::DotProduct(GetAvatarActorFromActorInfo()->GetActorForwardVector(), (GetTargetActor()->GetActorLocation()-GetAvatarActorFromActorInfo()->GetActorLocation()).GetSafeNormal(0.0001)));
	float AngleDeg = FMath::RadiansToDegrees(AngleRad);
	//return FMath::RadiansToDegrees(FMath::Acos(From.GetSafeNormal() | To.GetSafeNormal()));
	return AngleDeg<TraceRange;
}

void UNeonAIAbilityRangeBase::LaunchProjectile()
{
	CalculateAndSpawnProjectile(TargetActor);
}

void UNeonAIAbilityRangeBase::CalculateAndSpawnProjectile(AActor* Target)
{
	if (!HasAuthority(&CurrentActivationInfo))
	{
		return;
	}
	
	FVector StartLocation;
	FVector EndLocation;
	FTransform SpawnTransform;
	if (auto Character = Cast<ACharacter>(GetAvatarActorFromActorInfo()))
	{
		if (auto Mesh = Character->GetMesh())
		{
			StartLocation = Mesh->GetSocketLocation(ProjectileSpawnSocket);
			SpawnTransform = Mesh->GetSocketTransform(ProjectileSpawnSocket);
		}
	}

	if (Target)
	{
		if (auto Character = Cast<ACharacter>(Target))
		{
			if (auto Capsule = Character->GetCapsuleComponent())
			{
				EndLocation = Character->GetActorLocation();
				EndLocation.Z -= Capsule->GetScaledCapsuleHalfHeight();
			}
		}
	}

	if (!StartLocation.IsNearlyZero() && !EndLocation.IsNearlyZero())
	{
		FProjectileSolution ProjectileSolution;
		CalculateProjectileSolution(ProjectileSolution, StartLocation, EndLocation);
		if (ProjectileSolution.bIsValid)
		{
			SpawnTransform.SetLocation(StartLocation);
			SpawnTransform.SetRotation(ProjectileSolution.InitialVelocity.Rotation().Quaternion());
			FActorSpawnParameters SpawnParams;
			SpawnParams.Owner = GetNeonAICharacter();
			SpawnParams.Instigator = GetNeonAICharacter();
			AActor* ProjectileActor = GetWorld()->SpawnActor<AActor>(
				ProjectileClass,
				SpawnTransform,
				SpawnParams
			);
			if (auto Projectile = Cast<ANeonBehaviorProjectileBase>(ProjectileActor))
			{
				Projectile->ProjectileVelocityGravityOverride(ProjectileSolution.InitialVelocity, ProjectileSolution.Gravity);
			}
			//ProjectileActor->FinishSpawning(SpawnTransform);
		} else
		{
			K2_EndAbility();
		}
	}
}

void UNeonAIAbilityRangeBase::UpdateEffectRotation(float DeltaTime)
{
	if (!TargetActor || !GetNeonAICharacter() || !GetNeonAICharacter()->GetMesh())
	{
		return;
	}
	
	FVector TargetLocation = TargetActor->GetActorLocation();
	FVector InstigatorLocation = GetNeonAICharacter()->GetMesh()->GetSocketLocation(ProjectileSpawnSocket);
	// UNeonAIBlueprintLibrary::CalculateAimingDirection(CurrentAimingDirection, InstigatorLocation, TargetLocation, DeltaTime, TurnSpeed, MinLaunchPitch, MaxLaunchPitch, 50);
	// TODO: 应用给特效旋转或者Actor朝向等
}

float UNeonAIAbilityRangeBase::CalculateAngleBetweenVectorsXY(const FVector& A, const FVector& B) const
{
	FVector AXY = FVector(A.X, A.Y, 0.0f);
	FVector BXY = FVector(B.X, B.Y, 0.0f);
	float DotProduct = FVector::DotProduct(AXY.GetSafeNormal(), BXY.GetSafeNormal());
	float AngleRad = FMath::Acos(DotProduct);

	return FMath::RadiansToDegrees(AngleRad);
}

void UNeonAIAbilityRangeBase::LaunchMultiProjectile()
{
}

void UNeonAIAbilityRangeBase::CalculateProjectileSolution(FProjectileSolution& OutProjectileSolution, const FVector StartLocation, const FVector EndLocation)
{
	const float MaxHeightCap = FMath::Abs(StartLocation.Z - EndLocation.Z) + MaxHeight;
	
	FProjectileCalculationParams Params = FProjectileCalculationParams(StartLocation, EndLocation, HorizontalVelocity,
		MaxHeightCap, MinLaunchPitch, MaxLaunchPitch, MinGravityAllowed, RandomRadius);

	UNeonBlueprintFunctionLibrary::CalculateProjectileSolution(OutProjectileSolution, Params);
}

void UNeonAIAbilityRangeBase::SpawnMultiProjectileAfter_Implementation()
{
	FRotator Rotator;
	if (CacheNiagara)
	{
		Rotator=FRotator(SpawnRotator.Pitch-VFXOffet,SpawnRotator.Yaw,SpawnRotator.Roll);
		CacheNiagara->SetWorldRotation(Rotator);
	}
	else
	{
		USkeletalMeshComponent* Mesh=Cast<ACharacter>(GetAvatarActorFromActorInfo())->GetMesh();
		Rotator=FRotator(SpawnRotator.Pitch-VFXOffet,SpawnRotator.Yaw,SpawnRotator.Roll);
		CacheNiagara=UNiagaraFunctionLibrary::SpawnSystemAttached(SystemTemplate_1,Mesh,InSocketName,SpawnProjectileLocation,Rotator,EAttachLocation::KeepWorldPosition,true);
	}
}
