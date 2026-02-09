// Fill out your copyright notice in the Description page of Project Settings.


#include "AI/Behavior/Decorators/NeonBTDecorator_CanHitWithProjectile.h"
#include "AIController.h"
#include "AbilitySystem/Abilities/NeonGameplayAbility_Range.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Vector.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/GameplayStaticsTypes.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Tools/NeonLogSetting.h"

UNeonBTDecorator_CanHitWithProjectile::UNeonBTDecorator_CanHitWithProjectile()
{
	INIT_DECORATOR_NODE_NOTIFY_FLAGS();	
	NodeName = TEXT("CanHitWithProjectile");
	TargetActorKey.AddObjectFilter(
		this, GET_MEMBER_NAME_CHECKED(UNeonBTDecorator_CanHitWithProjectile, TargetActorKey), AActor::StaticClass());
	/*LaunchVelocityKey.AddVectorFilter(
		this, GET_MEMBER_NAME_CHECKED(UNeonBTDecorator_CanHitWithProjectile, LaunchVelocityKey));
	GravityOverridenKey.AddFloatFilter(
		this, GET_MEMBER_NAME_CHECKED(UNeonBTDecorator_CanHitWithProjectile, GravityOverridenKey));*/
}

bool UNeonBTDecorator_CanHitWithProjectile::CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp,
                                                                       uint8* NodeMemory) const
{
	UBlackboardComponent* BlackboardComp = OwnerComp.GetBlackboardComponent();
	if (!BlackboardComp)	
	{
		NEON_UE_LOG(this, LogNeonAIBehavior, Warning, TEXT("Blackboard component not found"));
		return false;
	}

	AActor* TargetActor;
	FName KeyName = TargetActorKey.SelectedKeyName;
	if (BlackboardComp->GetKeyID(KeyName) != FBlackboard::InvalidKey)
	{
		TargetActor = Cast<AActor>(BlackboardComp->GetValueAsObject(TargetActorKey.SelectedKeyName));
	}
	else
	{
		NEON_UE_LOG(this, LogNeonAIBehavior, Error, TEXT("Key %s not found in blackboard!"), *KeyName.ToString());
		return false;
	}

	if (!TargetActor)
	{
		NEON_UE_LOG(this, LogNeonAIBehavior, Warning, TEXT("Invalid Target LastTargetActor"));
		return false;
	}
	
	const AAIController* AIController = OwnerComp.GetAIOwner();
	if (!AIController)
	{
		NEON_UE_LOG(this, LogNeonAIBehavior, Warning, TEXT("Missing AIController!"));
		return false;
	}
	
	APawn* ControlledPawn = AIController->GetPawn();
	if (ControlledPawn == nullptr)
	{
		return false;
	}

	ACharacter* Character = Cast<ACharacter>(ControlledPawn);
	if (!Character)
	{
		NEON_UE_LOG(this, LogNeonAIBehavior, Warning, TEXT("Controlled Pawn is not a character"));
		return false;
	}
	
	USkeletalMeshComponent* MeshComp = Character->GetMesh();
	if (!MeshComp)
	{
		NEON_UE_LOG(this, LogNeonAIBehavior, Warning, TEXT("No Mesh Found"));
		return false;
	}
	
	if (!MeshComp->DoesSocketExist(ProjectileSpawnSocket))
	{
		NEON_UE_LOG(this, LogNeonAIBehavior, Warning, TEXT("Socket '%s' not found"), *ProjectileSpawnSocket.ToString());
		return false;
	}

	FVector TargetLocation = FVector::ZeroVector;
	float CapsuleHalfHeight = 0.0f;

	FVector CenterLocation = TargetActor->GetActorLocation();
	
	if (ACharacter* TargetCharacter = Cast<ACharacter>(TargetActor))
	{
		if (UCapsuleComponent* CapsuleComp = TargetCharacter->GetCapsuleComponent())
		{
			CapsuleHalfHeight = CapsuleComp->GetScaledCapsuleHalfHeight();
		}
	}
	else
	{
		TArray<UCapsuleComponent*> CapsuleComponents;
		TargetActor->GetComponents<UCapsuleComponent>(CapsuleComponents);
    
		if (CapsuleComponents.Num() > 0)
		{
			CapsuleHalfHeight = CapsuleComponents[0]->GetScaledCapsuleHalfHeight();
		}
	}

	if (CapsuleHalfHeight > 0.0f)
	{
		TargetLocation = CenterLocation - FVector(0, 0, CapsuleHalfHeight);
	}
	
	const FVector InitialLocation = MeshComp->GetSocketLocation(ProjectileSpawnSocket);
	
	FProjectileSolution ProjectileSolution;
	FProjectileCalculationParams Params = FProjectileCalculationParams(InitialLocation, TargetLocation, HorizontalVelocity,
		MaxHeight, MinLaunchAngle, MaxLaunchAngle, MinGravityAllowed);

	UNeonBlueprintFunctionLibrary::CalculateProjectileSolution(ProjectileSolution, Params);
	
	if (ProjectileSolution.bIsValid)
	{
		FPredictProjectilePathParams ProjectilePathParams;
		FVector Location = InitialLocation;
		TArray<AActor*> IgnoreActors;
		IgnoreActors.Add(ControlledPawn);

		// Use weapon trace for now
		FCollisionQueryParams TraceParams(SCENE_QUERY_STAT(WeaponTrace), /*bTraceComplex=*/ true);
		const ECollisionChannel TraceChannel = UNeonBlueprintFunctionLibrary::DetermineBulletCollisionChannel(
			TraceParams, false);
	
		ProjectilePathParams.StartLocation = Location;
		ProjectilePathParams.LaunchVelocity = ProjectileSolution.InitialVelocity;
		ProjectilePathParams.bTraceWithCollision = true;
		ProjectilePathParams.ProjectileRadius = ProjectileRadius;
		ProjectilePathParams.MaxSimTime = ProjectileSolution.RiseTime;
		ProjectilePathParams.ActorsToIgnore = IgnoreActors;
		ProjectilePathParams.bTraceWithChannel = false;
		ProjectilePathParams.TraceChannel = TraceChannel;
		// ProjectilePathParams.ObjectTypes = ObjectTypes;
		ProjectilePathParams.SimFrequency = 20.0f;
		/*ProjectilePathParams.DrawDebugType = EDrawDebugTrace::ForDuration;
		ProjectilePathParams.DrawDebugTime = 5.0f;*/
		ProjectilePathParams.bTraceComplex = false;
		// The gravity calculated is positive so nagate it
		ProjectilePathParams.OverrideGravityZ = -ProjectileSolution.Gravity;
		FPredictProjectilePathResult Result;

		if (!UGameplayStatics::Blueprint_PredictProjectilePath_Advanced(this, ProjectilePathParams, Result))
		{
			// Not needed
			/*if(OwnerComp.GetBlackboardComponent())
			{
				OwnerComp.GetBlackboardComponent()->SetValueAsVector(LaunchVelocityKey.SelectedKeyName, ProjectileSolution.InitialVelocity);
				OwnerComp.GetBlackboardComponent()->SetValueAsFloat(GravityOverridenKey.SelectedKeyName, ProjectileSolution.Gravity);
			}*/
			NEON_UE_LOG(this, LogNeonAIBehavior, Warning, TEXT("Projectile Solution is valid"));
			return true;
		}
		NEON_UE_LOG(this, LogNeonAIBehavior, Warning, TEXT("Projectile Solution Not valid hitting %s"), *Result.HitResult.Component.Get()->GetName());
		NEON_UE_LOG(this, LogNeonAIBehavior, Warning, TEXT("Projectile Solution Not valid hitting %s"), *Result.HitResult.GetActor()->GetName());
	}
	return false;
}
	
