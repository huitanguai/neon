// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonAIBaseTurret.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "LyraLogChannels.h"
#include "TimerManager.h"
#include "Components/ShapeComponent.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/PlayerState.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Net/UnrealNetwork.h"
#include "GameFramework/Pawn.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Tools/NeonLogSetting.h"


ANeonAIBaseTurret::ANeonAIBaseTurret()
{
	PrimaryActorTick.bCanEverTick = true;
}

void ANeonAIBaseTurret::SetNewTargetComponent(USceneComponent* NewTarget)
{
	if (HasAuthority() == false)
		return;

	if (TargetComponent != NewTarget)
	{
		TargetComponent = NewTarget;
		MuzzleRotation = GetTurretHeadComponent()->GetComponentRotation();
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, TargetComponent, this);
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, MuzzleRotation, this);
		OnRep_TargetComponent();
	}
}

bool ANeonAIBaseTurret::CanOpenFire_Implementation()
{
	if (GetTargetComponent() == nullptr)
		return false;
	
	if (GetTurretHeadComponent())
	{
		if (IsFiring == true)
			return ExpectRotation.EqualsOrientation(GetTurretHeadComponent()->GetComponentRotation(), StopFireTolerance);
		else
			return ExpectRotation.EqualsOrientation(GetTurretHeadComponent()->GetComponentRotation(), OpenFireTolerance);
	}
	return false;
}

void ANeonAIBaseTurret::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority())
	{
		if (APlayerState* PlayerState = Cast<APlayerState>(GetOwner()))
			ActorsToIgnore.Emplace(PlayerState->GetPawn());
		else
			ActorsToIgnore.Emplace(GetOwner());

		if (ILyraTeamAgentInterface* TeamAgentInterface = Cast<ILyraTeamAgentInterface>(GetOwner()))
			SetGenericTeamId(TeamAgentInterface->GetGenericTeamId());

		GetWorld()->GetTimerManager().SetTimer(FindEnemiesTimerHandle, this, &ThisClass::FindEnemiesTimer, TraceInterval, true);
	}
}

void ANeonAIBaseTurret::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (GetTurretHeadComponent() && GetTargetComponent())
	{
		FVector CurrentLocation = GetTurretHeadComponent()->GetComponentLocation();
		FVector TargetLocation = GetTargetComponent()->GetComponentLocation();

		ExpectRotation = (TargetLocation - CurrentLocation).Rotation();
		FRotator NextRotation = FMath::RInterpConstantTo(GetTurretHeadComponent()->GetComponentRotation(), ExpectRotation, DeltaTime, SteeringSpeed);
		GetTurretHeadComponent()->SetWorldRotation(FRotator(NextRotation.Pitch, NextRotation.Yaw, 0.f));
	}

	if (HasAuthority())
	{
		bool IsCanOpenFire = CanOpenFire();
		if (IsCanOpenFire && IsFiring == false)
		{
			SetIsFiring(true);
			StartOpenFire(GetTargetComponent()->GetAttachParentActor(), GetTargetComponent());
		}
		else if (IsCanOpenFire == false && IsFiring)
		{
			SetIsFiring(false);
			StopOpenFire();
		}
	}
}

void ANeonAIBaseTurret::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	FDoRepLifetimeParams SharedParams;
	SharedParams.bIsPushBased = true;

	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, TargetComponent, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, MuzzleRotation, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, IsFiring, SharedParams);
}

void ANeonAIBaseTurret::OnTargetComponentUpdate_Implementation(USceneComponent* NewTarget)
{
}

void ANeonAIBaseTurret::StartOpenFire_Implementation(AActor* TargetActor, USceneComponent* TargetComp)
{
	// 检测优化但是会影响射击逻辑
	// GetWorld()->GetTimerManager().PauseTimer(FindEnemiesTimerHandle);
	GetWorld()->GetTimerManager().SetTimer(OpenFireTimerHandle, this, &ThisClass::OpenFireLoop, OpenFireInterval, true);
}

void ANeonAIBaseTurret::OpenFireLoop_Implementation()
{
}

void ANeonAIBaseTurret::StopOpenFire_Implementation()
{
	// 检测优化但是会影响射击逻辑
	// GetWorld()->GetTimerManager().UnPauseTimer(FindEnemiesTimerHandle);
	GetWorld()->GetTimerManager().ClearTimer(OpenFireTimerHandle);
}

bool ANeonAIBaseTurret::IsEnemies(AActor* Target)
{
	if (Target->GetClass()->ImplementsInterface(ULyraTeamAgentInterface::StaticClass()))
	{
		if (ILyraTeamAgentInterface* TeamAgentInterface = Cast<ILyraTeamAgentInterface>(Target))
		{
			return GetGenericTeamId() != TeamAgentInterface->GetGenericTeamId();
		}
	}
	return false;
}

USceneComponent* ANeonAIBaseTurret::GetTargetComponent()
{
	return TargetComponent;
}

void ANeonAIBaseTurret::SetIsFiring(bool Value)
{
	IsFiring = Value;
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, IsFiring, this);
}


void ANeonAIBaseTurret::OnRep_TargetComponent()
{
	OnTargetComponentUpdate(TargetComponent);
}

void ANeonAIBaseTurret::OnRep_MuzzleRotation()
{
	//todo : 这里可以用Lerp + 阈值来表现的平滑一些
	GetTurretHeadComponent()->SetWorldRotation(MuzzleRotation);
}

void ANeonAIBaseTurret::OnRep_IsFiring()
{
	if (IsFiring == true)
		StartOpenFire(nullptr, nullptr);
	else
		StopOpenFire();
}

void ANeonAIBaseTurret::FindEnemiesTimer()
{
	if (GetEnemyDetectionComponent() == nullptr)
	{
		NEON_UE_LOG(this, LogNeonBase, Error, TEXT("Enemy Detection Component is NULL! ActorName:%s"), *GetName());
		return;
	}

	FVector Start = GetTurretHeadComponent() ? GetTurretHeadComponent()->GetComponentLocation() : GetActorLocation();
	float DistanceFromNearestActor = TNumericLimits<float>::Max();
	AActor* NearestActor = nullptr;

	TArray<AActor*> TargetArray;
	GetEnemyDetectionComponent()->GetOverlappingActors(TargetArray);
	for (auto Target : TargetArray)
	{
		if (IsValid(Target) && IsEnemies(Target))
		{
			FHitResult WallTestResult;
			if (GetWorld()->LineTraceSingleByProfile(WallTestResult, Start, Target->GetActorLocation(), TraceProfileName))
			{
				//墙体检测，如果有墙体就跳过这个目标
				if (UAbilitySystemComponent* TargetGAS = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(WallTestResult.GetActor()))
				{
					//目标拥有任一Tag就跳过该目标
					if(TargetGAS->HasAnyMatchingGameplayTags(TagsToIgnore))
						continue;
					
					const float DistanceFromActorToCheck = (Start - Target->GetActorLocation()).Size();
					if (DistanceFromActorToCheck < DistanceFromNearestActor && DistanceFromActorToCheck < MaxRadius)
					{
						NearestActor = Target;
						DistanceFromNearestActor = DistanceFromActorToCheck;
					}
				}
			}
		}
	}

	if (NearestActor)
		SetNewTargetComponent(NearestActor->GetRootComponent());
	else
		SetNewTargetComponent(nullptr);
}

#if WITH_EDITOR
TArray<FName> ANeonAIBaseTurret::GetCollisionProfileNames()
{
	TArray<TSharedPtr<FName>> SharedNames;
	UCollisionProfile::GetProfileNames(SharedNames);

	TArray<FName> Names;
	Names.Reserve(SharedNames.Num());
	for (const TSharedPtr<FName>& SharedName : SharedNames)
	{
		if (const FName* Name = SharedName.Get())
		{
			Names.Add(*Name);
		}
	}

	return Names;
}
#endif

