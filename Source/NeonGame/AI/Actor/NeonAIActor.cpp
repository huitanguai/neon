// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonAIActor.h"

#include "AI/NeonAILog.h"
#include "AI/Component/NeonAIPerceptionStimuliSourceComponent.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"
#include "Tools/NeonLogSetting.h"

namespace NeonAIActorCVars
{
	static const FName NAME_K2_GetMoveTargetAnchorLocation(TEXT("K2_GetMoveTargetAnchorLocation"));
	static const FName NAME_K2_GetMoveTargetAcceptanceRadiusForDirection(TEXT("K2_GetMoveTargetAcceptanceRadiusForDirection"));
	static const FName NAME_K2_GetMoveTargetAcceptanceRadiusForActor(TEXT("K2_GetMoveTargetAcceptanceRadiusForActor"));
	static const FName NAME_K2_GetMoveTargetDestinationForActor(TEXT("K2_GetMoveTargetDestinationForActor"));
}


ANeonAIActor::ANeonAIActor()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	PerceptionStimuliSourceComponent = CreateDefaultSubobject<UNeonAIPerceptionStimuliSourceComponent>(TEXT("PerceptionStimuliSourceComponent"));
}

void ANeonAIActor::SetGenericTeamId(const FGenericTeamId& NewTeamID)
{
	if (HasAuthority())
	{
		const FGenericTeamId OldTeamID = MyTeamID;

		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, MyTeamID, this);
		MyTeamID = NewTeamID;
		ConditionalBroadcastTeamChanged(this, OldTeamID, NewTeamID);
	}
	else
	{
		NEON_UE_LOG(this, LogNeonAIActor, Error, TEXT("Cannot set team for %s on non-authority"), *GetPathName(this));
	}
}

FGenericTeamId ANeonAIActor::GetGenericTeamId() const
{
	return MyTeamID;
}

FOnLyraTeamIndexChangedDelegate* ANeonAIActor::GetOnTeamIndexChangedDelegate()
{
	return &OnTeamChangedDelegate;
}

void ANeonAIActor::OnRep_MyTeamID(FGenericTeamId OldTeamID)
{
	ConditionalBroadcastTeamChanged(this, OldTeamID, MyTeamID);
}

void ANeonAIActor::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	FDoRepLifetimeParams SharedParams;
	SharedParams.bIsPushBased = true;
	
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, MyTeamID, SharedParams);
}

UAISense_Sight::EVisibilityResult ANeonAIActor::CanBeSeenFrom(const FCanBeSeenFromContext& Context,
	FVector& OutSeenLocation, int32& OutNumberOfLoSChecksPerformed, int32& OutNumberOfAsyncLosCheckRequested,
	float& OutSightStrength, int32* UserData, const FOnPendingVisibilityQueryProcessedDelegate* Delegate)
{
	// 默认直接可见
	OutNumberOfLoSChecksPerformed = 0;
	OutNumberOfAsyncLosCheckRequested = 0;
	OutSightStrength = 1.f;
	return UAISense_Sight::EVisibilityResult::Visible;
}

bool ANeonAIActor::IsDirectionalAcceptanceEnabled() const
{
	return bEnableDirectionalAcceptance;
}

FVector ANeonAIActor::GetMoveTargetAnchorLocation() const
{
	if (GetClass()->IsFunctionImplementedInScript(NeonAIActorCVars::NAME_K2_GetMoveTargetAnchorLocation))
	{
		return const_cast<ANeonAIActor*>(this)->K2_GetMoveTargetAnchorLocation();
	}

	const FVector BaseAnchor = INeonAIMoveTargetInterface::GetMoveTargetAnchorLocation();
	return BaseAnchor + MoveTargetAnchorOffset;
}

float ANeonAIActor::GetMoveTargetAcceptanceRadiusForDirection(const FVector& ApproachDirection) const
{
	if (GetClass()->IsFunctionImplementedInScript(NeonAIActorCVars::NAME_K2_GetMoveTargetAcceptanceRadiusForDirection))
	{
		return const_cast<ANeonAIActor*>(this)->K2_GetMoveTargetAcceptanceRadiusForDirection(ApproachDirection);
	}

	return INeonAIMoveTargetInterface::GetMoveTargetAcceptanceRadiusForDirection(ApproachDirection);
}

float ANeonAIActor::GetMoveTargetAcceptanceRadiusForActor(const AActor* MovingActor) const
{
	if (GetClass()->IsFunctionImplementedInScript(NeonAIActorCVars::NAME_K2_GetMoveTargetAcceptanceRadiusForActor))
	{
		return const_cast<ANeonAIActor*>(this)->K2_GetMoveTargetAcceptanceRadiusForActor(MovingActor);
	}

	return INeonAIMoveTargetInterface::GetMoveTargetAcceptanceRadiusForActor(MovingActor);
}

FVector ANeonAIActor::GetMoveTargetDestinationForActor(const AActor* MovingActor) const
{
	if (GetClass()->IsFunctionImplementedInScript(NeonAIActorCVars::NAME_K2_GetMoveTargetDestinationForActor))
	{
		return const_cast<ANeonAIActor*>(this)->K2_GetMoveTargetDestinationForActor(MovingActor);
	}

	return INeonAIMoveTargetInterface::GetMoveTargetDestinationForActor(MovingActor);
}

bool ANeonAIActor::ShouldUseAdjustedDestinationForHatred() const
{
	return bUseAdjustedDestinationForHatred;
}
