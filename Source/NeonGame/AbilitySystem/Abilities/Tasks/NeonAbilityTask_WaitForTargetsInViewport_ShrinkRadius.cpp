// Fill out your copyright notice in the Description page of Project Settings.


#include "AbilitySystem/Abilities/Tasks/NeonAbilityTask_WaitForTargetsInViewport_ShrinkRadius.h"

#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "AI/Character/NeonAICharacter.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Character/LyraCharacter.h"
#include "Engine/OverlapResult.h"
#include "Player/LyraPlayerController.h"
#include "Tools/NeonLogSetting.h"


UNeonAbilityTask_WaitForTargetsInViewport_ShrinkRadius* UNeonAbilityTask_WaitForTargetsInViewport_ShrinkRadius::
WaitForTargetsInViewport_ShrinkRadius(UGameplayAbility* OwningAbility, const FNeonAbilityScanConfig ScanConfig,
	const FNeonShrinkingScanConfig ShrinkingScanConfig, bool bShowDebug)
{
	UNeonAbilityTask_WaitForTargetsInViewport_ShrinkRadius* MyObj = NewAbilityTask<UNeonAbilityTask_WaitForTargetsInViewport_ShrinkRadius>(OwningAbility);

	MyObj->ScanConfig = ScanConfig;
	MyObj->ShrinkingScanConfig = ShrinkingScanConfig;
	MyObj->bShowDebug = bShowDebug;

	return MyObj;
}

void UNeonAbilityTask_WaitForTargetsInViewport_ShrinkRadius::Activate()
{
	
	
	CurrentBoxRatio = ShrinkingScanConfig.MaxScanRatio;
	DeltaCurrentBoxRatio = (ShrinkingScanConfig.MaxScanRatio - ShrinkingScanConfig.MinScanRatio) * ScanConfig.ScanRate / ShrinkingScanConfig.ScanRadiusReductionTime;
	// Super set the timer to scan
	Super::Activate();
}

void UNeonAbilityTask_WaitForTargetsInViewport_ShrinkRadius::FilterHitResults(TArray<FTargetDistanceInfo>& OutTargets,
	const TArray<FOverlapResult>& OverlapResults, const FVector& CamLocation)
{
	if (CurrentBoxRatio > ShrinkingScanConfig.MinScanRatio)
	{
		CurrentBoxRatio -= DeltaCurrentBoxRatio;
	}
	
	
	for (const FOverlapResult& Result : OverlapResults) {
		AActor* Target = Result.GetActor();
		bool bAlive = Cast<ANeonAICharacter>(Target)->IsAlive();
		// TODO 筛选敌人 大怪，精准制导可能需要小怪
		if (!Target || !Cast<ANeonAICharacter>(Target) || !bAlive) continue;
		float Distance;
		if (CheckInsideBox(Target->GetActorLocation(), Distance))
		{
			OutTargets.Emplace(Target, Distance);
		}
	}
	
	if (OutTargets.Num() > ScanConfig.MaxLockedTargets)
	{
		// TODO partial sort, filter elite enemies
		OutTargets.Sort();

		OutTargets.SetNum(ScanConfig.MaxLockedTargets);
	}
	

	// Fully Charged Targeting
	if (CurrentBoxRatio <= ShrinkingScanConfig.MinScanRatio)
	{
		OutTargets.Sort();
		OutTargets.SetNum(1);
	}
}

float UNeonAbilityTask_WaitForTargetsInViewport_ShrinkRadius::GetNormalizedDistanceToScreenCenter(
	const FVector& WorldLocation) const
{
	APlayerController* PlayerController = nullptr;
	AActor* AvatarActor = GetAvatarActor();
	if (AvatarActor)
	{
		APawn* Pawn = Cast<APawn>(AvatarActor);
		if (Pawn)
		{
			PlayerController = Cast<APlayerController>(Pawn->GetController());
		}
	}

	if (!PlayerController)
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Error, TEXT("PlayerController is null in UNeonAbilityTask_WaitForTargetsInViewport"));
		return TNumericLimits<float>::Max();;
	}
	
	FVector2D ScreenPosition;
	bool bIsOnScreen = PlayerController->ProjectWorldLocationToScreen(WorldLocation, ScreenPosition);

	if (!bIsOnScreen)
	{
		return TNumericLimits<float>::Max();; // 如果位置没有投影到当前屏幕视图，直接认为超出范围
	}

	FVector2D ViewportSize;
	GEngine->GameViewport->GetViewportSize(ViewportSize);
	FVector2D ScreenCenter = ViewportSize * 0.5f;
	float MaximumAimDistane = FMath::Min(ScreenCenter.X, ScreenCenter.Y);
	float DistanceToCenter = FVector2D::Distance(ScreenPosition, ScreenCenter);

	return DistanceToCenter / MaximumAimDistane;
}

bool UNeonAbilityTask_WaitForTargetsInViewport_ShrinkRadius::CheckInsideBox(const FVector& WorldLocation,
	float& OutDistanceToCenter) const
{
	OutDistanceToCenter = -1.f;
	
	APlayerController* PC = nullptr;
	if (Ability)
	{
		const FGameplayAbilityActorInfo* ActorInfo = Ability->GetCurrentActorInfo();
		if (ActorInfo)
		{
			PC = ActorInfo->PlayerController.Get();
		}
	}
	if (!PC)
	{
		// Need error message @TODO
		return false;
	}
	// 2038 1250
	int32 ViewportX, ViewportY;
	PC->GetViewportSize(ViewportX, ViewportY);
	float BoxWidth = ViewportX * CurrentBoxRatio;
	float BoxHeight = ViewportY * CurrentBoxRatio;
	FVector2D BoxCenter(ViewportX * 0.5f, ViewportY * 0.5f);
	FVector2D BoxMin = BoxCenter - FVector2D(BoxWidth, BoxHeight) * 0.5f;
	FVector2D BoxMax = BoxCenter + FVector2D(BoxWidth, BoxHeight) * 0.5f;

	FVector2D ScreenPos;
	bool bProjected = PC->ProjectWorldLocationToScreen(WorldLocation, ScreenPos);
	if (!bProjected) return false;
	
	bool bInBox =
	ScreenPos.X >= BoxMin.X && ScreenPos.X <= BoxMax.X &&
	ScreenPos.Y >= BoxMin.Y && ScreenPos.Y <= BoxMax.Y;

	if (bInBox)
	{
		OutDistanceToCenter = FVector2D::Distance(ScreenPos, BoxCenter);
	}
	return bInBox;
}


void UNeonAbilityTask_WaitForTargetsInViewport_ShrinkRadius::OnDestroy(bool AbilityEnded)
{
	Super::OnDestroy(AbilityEnded);
}
