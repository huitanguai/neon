// Copyright Epic Games, Inc. All Rights Reserved.

#include "NeonPlayerController.h"

#include "GameFramework/Pawn.h"
#include "Audio/NeonMusicSubsystem.h"
#include "Engine/GameInstance.h"
#include "Inventory/LyraInventoryManagerComponent.h"
#include "Net/UnrealNetwork.h"
#include "Player/NeonHeroSkillDefine.h"
#include "NeonInputTraceComponent.h"

#if WITH_EDITOR
#include "InputTrace.h"
#endif

ANeonPlayerController::ANeonPlayerController(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bAutoManageActiveCameraTarget = false;
}

void ANeonPlayerController::PreInitializeComponents()
{
	Super::PreInitializeComponents();
}

void ANeonPlayerController::BeginPlay()
{
	Super::BeginPlay();
}

void ANeonPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
}

void ANeonPlayerController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

#if WITH_EDITOR
	const auto InputTraceComponent = Cast<UNeonInputTraceComponent>(
		GetComponentByClass(UNeonInputTraceComponent::StaticClass()));
	if (!IsValid(InputTraceComponent))
	{
		return;
	}

	for (auto& InputDesc : InputTraceComponent->InputHudDesc)
	{
		if (!InputDesc.bDraw)
		{
			continue;
		}

		TRACE_INPUT(GetCharacter(), InputDesc)

		break;
	}
#endif
}

void ANeonPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
}

void ANeonPlayerController::OnUnPossess()
{
	Super::OnUnPossess();
}

void ANeonPlayerController::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
}

bool ANeonPlayerController::InputKey(const FInputKeyEventArgs& Params)
{
	if (const auto InputTraceComponent = Cast<UNeonInputTraceComponent>(
		GetComponentByClass(UNeonInputTraceComponent::StaticClass())))
	{
		InputTraceComponent->InputKey(Params);
	}

	OnInputKeyDelegate.Broadcast(Params.Key, Params.Event);
	return Super::InputKey(Params);
}

FRotator ANeonPlayerController::GetControlRotationByPawn(APawn* InPawn) const
{
	if (InPawn == (APawn*)GetCharacter())
	{
		return GetControlRotation();
	}
	else
	{
		return InPawn->GetActorRotation();
	}
}