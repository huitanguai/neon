// Fill out your copyright notice in the Description page of Project Settings.


#include "AbilitySystem/Abilities/Hero/Hero1002/Base/NeonBehaviorProjectileBase.h"

#include "AkGameplayStatics.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "PredictedActorSpawnComponent.h"
#include "ProjectileBehaviorInterface.h"
#include "TimerManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/GameplayStaticsTypes.h"
#include "Net/UnrealNetwork.h"
#include "Particles/ParticleSystemComponent.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"


ANeonBehaviorProjectileBase::ANeonBehaviorProjectileBase()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;

	SphereComponent = CreateDefaultSubobject<USphereComponent>(TEXT("SphereComp"));
	RootComponent = SphereComponent;
	SphereComponent->SetCollisionProfileName(TEXT("Projectile"));
	// TODO AI pawn
	// SphereComponent->SetCollisionResponseToChannel()

	ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovementComp"));
	ProjectileMovement->UpdatedComponent = SphereComponent;

	ProjectileMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ProjectileMesh"));
	ProjectileMesh->SetupAttachment(RootComponent);
	ProjectileMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Let Client simulate the movement
	// SetReplicatingMovement(true);
}

void ANeonBehaviorProjectileBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// ProjectileBehaviorInterface TODO
	/*for (auto& Behavior : BehaviorComponents)
	{
		Behavior->OnProjectileTick(DeltaTime);
	}*/
}

void ANeonBehaviorProjectileBase::BeginPlay()
{
	if (SphereComponent)
	{
		SphereComponent->OnComponentHit.AddUniqueDynamic(this, &ANeonBehaviorProjectileBase::OnProjectileHit);
	}

	TArray<UActorComponent*> Components;
	GetComponents(Components);
	for (UActorComponent* Comp : Components)
	{
		if (Comp->GetClass()->ImplementsInterface(UProjectileBehaviorInterface::StaticClass()))
		{
			BehaviorComponents.Add(Comp);
		}
	}
	
	IgnoreInstigatorCollisionTemporarily();
	InitializeProjectileData();

	// Set projectile velocity and gravity may be before BeginPlay
	if (ProjectileMovement && ProjectileVelocity.Size() > 0)
	{
		// Replicated variable to client for projectile movement simulation
		ProjectileMovement->Velocity = ProjectileVelocity;
		ProjectileMovement->ProjectileGravityScale = ProjectileGravityScale; // ProjectileMovement->GetGravityZ()
	}

	// ProjectileBehaviorInterface
	for (auto& Behavior : BehaviorComponents)
	{
		Behavior->OnProjectileSpawned();
	}	

	// TODO Move somewhere else, set actor rotation to velocity
	if (ProjectileMovement)
	{
		ProjectileMovement->bRotationFollowsVelocity = true;
	}
	
	Super::BeginPlay();
}         

void ANeonBehaviorProjectileBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	/*if (WhizzSoundPlayingID != AK_INVALID_PLAYING_ID)
	{
		UNeonBlueprintFunctionLibrary::StopSoundEvent(WhizzSoundPlayingID);
		WhizzSoundPlayingID = AK_INVALID_PLAYING_ID;
	}*/
	// ProjectileBehaviorInterface
	for (auto& Behavior : BehaviorComponents)
	{
		Behavior->OnProjectileDestroyed();
	}
	
	Super::EndPlay(EndPlayReason);
}

void ANeonBehaviorProjectileBase::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	// This only activate once?
	DOREPLIFETIME(ANeonBehaviorProjectileBase, ProjectileVelocity);
	DOREPLIFETIME(ANeonBehaviorProjectileBase, ProjectileGravityScale);
}

void ANeonBehaviorProjectileBase::LaunchProjectile(const FVector& InDirection, const float InDeltaVelocity)
{
	// Replicated variable
	// FProjectileData* ProjectileData = ProjectileDataHandle.GetRow<FProjectileData>(TEXT("Projectile Initialization"));
	// ProjectileVelocity = InDirection.GetSafeNormal() * (ProjectileData->InitialSpeed + InDeltaVelocity);
	if (ProjectileMovement)
	{
		ProjectileMovement->Velocity = ProjectileVelocity;
	}
}

void ANeonBehaviorProjectileBase::LaunchProjectileWithVelocityOverride(const FVector& InDirection,
	const float OverridenVelocity)
{
	ProjectileVelocity = InDirection.GetSafeNormal() * OverridenVelocity;
	if (ProjectileMovement)
	{
		ProjectileMovement->Velocity = ProjectileVelocity;
	}
}

void ANeonBehaviorProjectileBase::ProjectileVelocityOverride(const FVector OverridenVelocity)
{
	if (ProjectileMovement)
	{
		ProjectileMovement->Velocity = OverridenVelocity;
	}
}

void ANeonBehaviorProjectileBase::ProjectileVelocityGravityOverride(const FVector OverridenVelocity,
	const float InGravity)
{
	if (ProjectileMovement)
	{
		// Replicated variable to client for projectile movement simulation
		ProjectileVelocity = OverridenVelocity;
		ProjectileGravityScale = InGravity / 980.f;
		ProjectileMovement->Velocity = ProjectileVelocity;
		ProjectileMovement->ProjectileGravityScale = ProjectileGravityScale;
	}
	ForceNetUpdate();
}

void ANeonBehaviorProjectileBase::InitializeProjectileData()
{
	
}

void ANeonBehaviorProjectileBase::GetPredictedTransform_Implementation(const FTransform& InTransform,
	FTransform& OutTransform, float DelayTime)
{
	
}

void ANeonBehaviorProjectileBase::IgnoreInstigatorCollisionTemporarily(const float Delay)
{
	ACharacter* Character = Cast<ACharacter>(GetInstigator());
	if (!Character)
	{
		return;
	}
	Character->GetCapsuleComponent()->IgnoreActorWhenMoving(this, true);
	SphereComponent->IgnoreActorWhenMoving(GetInstigator(), true);

	GetWorld()->GetTimerManager().SetTimer(ResetCollisionTimerHandle, this, &ANeonBehaviorProjectileBase::ResetInstigatorCollision, Delay, false);
}

void ANeonBehaviorProjectileBase::ResetInstigatorCollision()
{
	if (auto Character = Cast<ACharacter>(GetInstigator()))
	{
		Character->GetCapsuleComponent()->IgnoreActorWhenMoving(this, false);
		SphereComponent->IgnoreActorWhenMoving(GetInstigator(), false);
		GetWorld()->GetTimerManager().ClearTimer(ResetCollisionTimerHandle);
	}
}

void ANeonBehaviorProjectileBase::IgnoreActorCollisionPermanently(AActor* OtherActor)
{
	SphereComponent->IgnoreActorWhenMoving(OtherActor, false);
}

void ANeonBehaviorProjectileBase::SetLaunchEffectAndSound()
{
	
}

void ANeonBehaviorProjectileBase::Multicast_TriggerBehaviorComponent_Implementation(const TScriptInterface<IProjectileBehaviorInterface>& BehaviorComponent)
{
	BehaviorComponent->TriggerBehavior();
}

void ANeonBehaviorProjectileBase::OnProjectileHit(UPrimitiveComponent* HitComponent, AActor* OtherActor,
                                                  UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	// Server hit 不触发
	/*if (GetNetMode() == NM_DedicatedServer)
	{
		ServerHandleHit(HitComponent, OtherActor, OtherComp, NormalImpulse, Hit);
	}*/
	
	// Standalone game
	/*if (GetNetMode() == NM_Standalone)
	{
		ServerHandleHit(HitComponent, OtherActor, OtherComp, FTransform(), Hit);
	} else 
	{
		// Client Report
		if (GetInstigator()->Controller && GetInstigator()->Controller->IsLocalController())
		{
			Server_ReportHit(HitComponent, OtherActor, OtherComp, FTransform(), Hit);
		}
	}*/
	
	// Predicted Actor 只做视觉效果不做伤害。
	OnProjectileHitDelegate.Broadcast();
	// For non-adhesive projectile only
	ProjectileMesh->SetHiddenInGame(true);
	ResetInstigatorCollision();
	SetActorEnableCollision(false);

	// If server replicated copy is destroyed locally, destroyed according predicted copy TODO turn it somewhere else
	if (!bIsPredictedCopy && IsLocallyOwned() && GetWorld()->GetNetMode() == NM_Client)
	{
		if (auto PredictedActorSpawnComponent = GetOwner()->FindComponentByClass<UPredictedActorSpawnComponent>())
		{
			PredictedActorSpawnComponent->DestroyPredictedActor(ClientActorID);
		}
	}

	DeactivateNiagaraAndSound();
	
	if (HasAuthority())
	{
		GetWorld()->GetTimerManager().SetTimer(
			DestroyTimerHandle, 
			this,
			&ThisClass::DelayedDestroy,
			DestroyDelayTime
		);
	}
}

void ANeonBehaviorProjectileBase::Multicast_ConfirmHit_Implementation(UPrimitiveComponent* HitComponent,
                                                                      AActor* OtherActor, UPrimitiveComponent* OtherComp, const FTransform& AdditionalTransform, const FHitResult& Hit)
{
	if (GetOwner()->GetLocalRole() == ROLE_SimulatedProxy)
	{
		ClientHandleHit(HitComponent, OtherActor, OtherComp, AdditionalTransform, Hit);
	}
}

void ANeonBehaviorProjectileBase::Server_ReportHit_Implementation(UPrimitiveComponent* HitComponent, AActor* OtherActor,
                                                                  UPrimitiveComponent* OtherComp, const FTransform& AdditionalTransform, const FHitResult& Hit)
{
	if (GetOwner()->GetLocalRole() == ROLE_Authority)
	{
		ServerHandleHit(HitComponent, OtherActor, OtherComp, AdditionalTransform, Hit);
	}
	
	/*if (GetNetMode() == NM_Standalone)
	{
		
	}*/
}

void ANeonBehaviorProjectileBase::ServerHandleHit(UPrimitiveComponent* HitComponent, AActor* OtherActor,
                                                  UPrimitiveComponent* OtherComp, const FTransform& AdditionalTransform, const FHitResult& Hit)
{
	// Since the projectile is now spawned only in the server TODO
	ProjectileMovement->StopMovementImmediately();
	ProjectileMovement->Deactivate();
	
	// TODO Multicast is it really necessary?
	Multicast_ConfirmHit(HitComponent, OtherActor, OtherComp, AdditionalTransform, Hit);
}


void ANeonBehaviorProjectileBase::OnRep_ProjectileVelocity()
{
	if (ProjectileMovement)
	{
		ProjectileMovement->Velocity = ProjectileVelocity;
	}
}

void ANeonBehaviorProjectileBase::OnRep_ProjectileGravityScale()
{
	if (ProjectileMovement)
	{
		ProjectileMovement->ProjectileGravityScale = ProjectileGravityScale;

	}
}

void ANeonBehaviorProjectileBase::DelayedDestroy()
{
	Destroy();
}
