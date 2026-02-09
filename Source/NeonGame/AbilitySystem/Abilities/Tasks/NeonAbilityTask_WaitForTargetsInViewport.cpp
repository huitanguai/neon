// Fill out your copyright notice in the Description page of Project Settings.


#include "AbilitySystem/Abilities/Tasks/NeonAbilityTask_WaitForTargetsInViewport.h"

#include "ConvexVolume.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "DrawDebugHelpers.h"
#include "TimerManager.h"
#include "AI/Character/NeonAICharacter.h"
#include "Engine/OverlapResult.h"
#include "Misc/ConfigUtilities.h"
#include "Player/LyraPlayerController.h"
#include "Character/LyraCharacter.h"

/*FGameplayAbilityTargetingLocationInfo StartLocation, */
UNeonAbilityTask_WaitForTargetsInViewport* UNeonAbilityTask_WaitForTargetsInViewport::
WaitForTargetsInViewport(UGameplayAbility* OwningAbility, FNeonAbilityScanConfig ScanConfig,  bool bShowDebug)
{
	UNeonAbilityTask_WaitForTargetsInViewport* MyObj = NewAbilityTask<UNeonAbilityTask_WaitForTargetsInViewport>(OwningAbility);

	MyObj->ScanConfig = ScanConfig;
	MyObj->bShowDebug = bShowDebug;

	return MyObj;
}

void UNeonAbilityTask_WaitForTargetsInViewport::Activate()
{
	if (!IsLocallyControlled())
	{
		EndTask();
		return;
	}
	
	Super::Activate();
	SetWaitingOnAvatar();
	
	CurrentTargets.Empty();

	UWorld* World = GetWorld();
	FindNearbyTargetsByDistance();
	World->GetTimerManager().SetTimer(TimerHandle, this, &ThisClass::FindNearbyTargetsByDistance, ScanConfig.ScanRate, true);
}


void UNeonAbilityTask_WaitForTargetsInViewport::OnDestroy(bool AbilityEnded)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(TimerHandle);
	}
	
	Super::OnDestroy(AbilityEnded);
}

void UNeonAbilityTask_WaitForTargetsInViewport::FindNearbyTargetsByDistance()
{
	ALyraCharacter* Character = Cast<ALyraCharacter>(Ability->GetCurrentActorInfo()->AvatarActor.Get());
	if (!Character)
	{
		return;
	}
	FVector CamLoc;
	FRotator CamRot;
	auto LyraPC = Character->GetLyraPlayerController();
	LyraPC->GetPlayerViewPoint(CamLoc, CamRot);

	// Initialize
	TArray<FTargetDistanceInfo> NewTargets;
	TArray<FOverlapResult> OverlapResults;
	QueryOverlapTargets(CamLoc, OverlapResults);

	FilterHitResults(NewTargets, OverlapResults, CamLoc);

	// Refactor
	bool bTargetChanged = false;
	if (CurrentTargets.Num() != NewTargets.Num())
	{
		bTargetChanged = true;
	} else
	{
		// Sort by distance
		NewTargets.Sort();
		for (int i = 0; i < NewTargets.Num(); i++)
		{
			if (CurrentTargets[i] != NewTargets[i])
			{
				bTargetChanged = true;
				break;
			}
		}
	}

	if (bTargetChanged)
	{
		TargetsInViewportChangedEvent.Broadcast(NewTargets);
	}
	
	
	CurrentTargets = NewTargets;
}

void UNeonAbilityTask_WaitForTargetsInViewport::QueryOverlapTargets(const FVector& Origin,
	TArray<FOverlapResult>& OutResults) const
{
	OutResults.Empty();
	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ScanConfig.ObjectType);
	
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(GetAvatarActor());
	
	GetWorld()->OverlapMultiByObjectType(
		OutResults,
		Origin,
		FQuat::Identity,
		ObjectParams,
		FCollisionShape::MakeSphere(ScanConfig.ScanRange),
		QueryParams
		);
	
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
	if (bShowDebug)
	{
		DrawDebugSphere(GetWorld(), Origin, ScanConfig.ScanRange, 80, FColor::Emerald, false, ScanConfig.ScanRate, 0, 5);
	}
#endif
}

void UNeonAbilityTask_WaitForTargetsInViewport::FilterHitResults(TArray<FTargetDistanceInfo>& OutTargets, const TArray<FOverlapResult>& OverlapResults, const FVector& CamLocation)
{
	OutTargets.Empty();
	for (const FOverlapResult& Result : OverlapResults) {
		AActor* Target = Result.GetActor();
		if (!IsValid(Target))
		{
			continue;
		}
		
		const ANeonAICharacter* NeonAI = Cast<ANeonAICharacter>(Target);

		if (!NeonAI->IsAlive())
		{
			continue;
		}

		// filter the monster size
		if (static_cast<uint8>(NeonAI->GetMonsterSizeType()) < static_cast<uint8>(ScanConfig.MinimumMonsterSize))
		{
			continue;
		}

		// TODO check in viewport UGameplayStatics::ProjectWorldToScreen 
		// Loop scene component to check its visibility
		
		// Camera Location
		// Rendered actor is in the viewport, is it also good in the server? To prevent cheating?
		// Check visibility
		if (GetWorld()->GetTimeSeconds() - Target->GetLastRenderTime() < MinRecentTime)
		{
			// TODO check unique
			OutTargets.Emplace(Target, FVector::Distance(Target->GetActorLocation(), CamLocation));
		}
	}

	
	OutTargets.Sort();
}

void UNeonAbilityTask_WaitForTargetsInViewport::CheckTargetsArrayDifference(TArray<FTargetDistanceInfo>& NewTargets)
{
}
