// Fill out your copyright notice in the Description page of Project Settings.


#include "AbilitySystem/Abilities/Hero/Hero1002/Base/NeonClientPredictedActorBase.h"

#include "AkComponent.h"
#include "AkGameplayStatics.h"
#include "LyraLogChannels.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "PredictedActorSpawnComponent.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Particles/ParticleSystemComponent.h"


ANeonClientPredictedActorBase::ANeonClientPredictedActorBase()
{
	bReplicates = true;
	PrimaryActorTick.bCanEverTick = true;
}

void ANeonClientPredictedActorBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	
	if (FollowedServerActor.IsValid())
	{
		UpdateFromFollowedActor(FollowedServerActor.Get(), DeltaTime);
	}
}

void ANeonClientPredictedActorBase::BeginPlay()
{
	// This could be:
	// 1. An instance on the listen server: nothing to do 
	// 2. A predictive instance on the owning client : look up the predictive record by ID, update predicted
	// 3. A replicated instance on the owning client : look up the predictive record by ID, update replicated
	// 4. A replicated instance on a non-owning client : nothing to do
	
	Super::BeginPlay();

	if (!GetOwner())
	{
		UE_LOG(LogNeonAbilitySystem, Error, TEXT("MB002 Projectile Owner Is Null!"));
		// Destroy();
		return;
	}
	
	// Standalone should not have predicted actor
	if (IsLocallyOwned() && IsNetMode(NM_Client))
	{
		// Make sure that there is an associated predicted actor
		if (ClientActorID != -1 && GetOwner())
		{
			if (auto PredictedActorSpawnComponent = GetOwner()->FindComponentByClass<UPredictedActorSpawnComponent>())
			{
				// If either of these paths matches us up with our counterpart, will call LinkReplicatedWithPredicted
				if (bIsPredictedCopy)
				{
					// Register ourselves so we can match up
					PredictedActorSpawnComponent->SetPredictedActor(ClientActorID, this);
				}
				else
				{
					// server copy, having been replicated back to the owning client
					SetActorHiddenInGame(true);
					PredictedActorSpawnComponent->SetPredictedActorReplicatedActor(ClientActorID, this);
				}
			}
		}
	}
} 

void ANeonClientPredictedActorBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// If server is destroyed locally, destroyed according predicted copy
	/*if (!bIsPredictedCopy && IsLocallyOwned() && GetWorld()->GetNetMode() == NM_Client)
	{
		if (auto PredictedActorSpawnComponent = GetOwner()->FindComponentByClass<UPredictedActorSpawnComponent>())
		{
			PredictedActorSpawnComponent->DestroyPredictedActor(ClientActorID);
		}
	}*/

	// When the predicted copy is destroyed, remove ID in the PredictedActorMap of PredictedActorSpawnComponent
	if (bIsPredictedCopy)
	{
		if (auto PredictedActorSpawnComponent = GetOwner()->FindComponentByClass<UPredictedActorSpawnComponent>())
		{
			PredictedActorSpawnComponent->CleanupPredictedActor(ClientActorID);
		}
	}
	Super::EndPlay(EndPlayReason);
}

void ANeonClientPredictedActorBase::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(ANeonClientPredictedActorBase, bIsPredictedCopy, COND_InitialOnly);
	DOREPLIFETIME_CONDITION(ANeonClientPredictedActorBase, ClientActorID, COND_InitialOnly);
}

bool ANeonClientPredictedActorBase::ShouldSpawnEffect() const
{
	const ENetRole LocalRole = GetLocalRole();
	return bIsPredictedCopy || (LocalRole == ROLE_SimulatedProxy) || (GetNetMode() == NM_Standalone);
}

void ANeonClientPredictedActorBase::SetPredictedEffect(UNiagaraSystem* NiagaraEffect, FVector Scale)
{
	// TODO Refactor
	if (ShouldSpawnEffect())
	{
		FFXSystemSpawnParameters SpawnParams;
		SpawnParams.SystemTemplate = NiagaraEffect;
		SpawnParams.AttachToComponent = GetRootComponent();
		SpawnParams.Location = FVector::ZeroVector;
		SpawnParams.Rotation = FRotator::ZeroRotator;
		SpawnParams.Scale = Scale;
		SpawnParams.LocationType = EAttachLocation::SnapToTarget;
		SpawnParams.bAutoDestroy = false;
		SpawnParams.bAutoActivate = true;
		SpawnParams.WorldContextObject = this;
		
		auto NiagaraComponent = UNiagaraFunctionLibrary::SpawnSystemAttachedWithParams(SpawnParams);
		if (NiagaraComponent)
		{
			NiagaraComponent->Activate(true);
			NiagaraComponents.Add(NiagaraComponent);
		}
	}
}

void ANeonClientPredictedActorBase::SetPredictedSound(UAkAudioEvent* AkAudio)
{
	if (ShouldSpawnEffect())
	{
		if (!AkComponent)
		{
			AkComponent = NewObject<UAkComponent>(this);
			AkComponent->SetupAttachment(GetRootComponent());
			AkComponent->RegisterComponent();
			AkComponent->Activate(true);
		}
		int32 SoundPlayingID = AkComponent->PostAkEvent(AkAudio, 0, FOnAkPostEventCallback());
		SoundPlayingIDs.Add(SoundPlayingID);
	}
}

void ANeonClientPredictedActorBase::LinkReplicatedWithPredicted(ANeonClientPredictedActorBase* PredictedActor)
{
	PredictedActor->FollowReplicatedActor(this);
}

void ANeonClientPredictedActorBase::InitializeActorAfterSpawn(FVector Direction)
{
	if (!Direction.IsNearlyZero())
	{
		SetActorRotation(Direction.Rotation());
	}
}

bool ANeonClientPredictedActorBase::CanSpawnAuthorizedActor()
{
	return true;
}

void ANeonClientPredictedActorBase::GetPredictedTransform_Implementation(const FTransform& InTransform,
                                                                         FTransform& OutTransform, float DelayTime)
{
	OutTransform = InTransform;
}

void ANeonClientPredictedActorBase::UpdateFromFollowedActor_Implementation(ANeonClientPredictedActorBase* FollowedActor,
                                                                           float DeltaTime)
{
	if ((GetActorLocation() - FollowedActor->GetActorLocation()).IsNearlyZero(0.5f))
	{
		AttachToActor(FollowedActor, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
		// Remove following actor
		FollowedServerActor = nullptr;
		return;
	}
	SetActorLocation(FMath::VInterpTo(GetActorLocation(), FollowedActor->GetActorLocation(), DeltaTime, PredictedActorInterpSpeed));

	SetActorRotation(FMath::RInterpTo(GetActorRotation(), FollowedActor->GetActorRotation(), DeltaTime, PredictedActorInterpSpeed));
}

void ANeonClientPredictedActorBase::DeactivateNiagaraAndSound()
{
	if (AkComponent)
	{
		AkComponent->Stop();
	}
	

	for (auto& NiagaraComponent : NiagaraComponents)
	{
		NiagaraComponent->Deactivate();
	}
}

bool ANeonClientPredictedActorBase::IsLocallyOwned() const
{
	if (!GEngine)
	{
		return false;
	}
	// TODO Switched control?
	if (const auto World = GetWorld())
	{
		// TODO, Character?
		if (const auto PC = GEngine->GetFirstLocalPlayerController(World))
		{
			return IsOwnedBy(PC);
		}
	}
	return false;
}
