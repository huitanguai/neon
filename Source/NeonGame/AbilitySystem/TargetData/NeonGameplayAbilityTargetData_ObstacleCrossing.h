// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbilityTargetTypes.h"
#include "UObject/Object.h"
#include "InputActionValue.h"
#include "Engine/HitResult.h"
#include "Components/PrimitiveComponent.h"
#include "GameFramework/Actor.h"
#include "Character/NeonCharacterDefines.h"
#include "NeonGameplayAbilityTargetData_ObstacleCrossing.generated.h"

/**
 * 
 */
USTRUCT(BlueprintType)
struct NEONGAME_API FNeonGameplayAbilityTargetData_ObstacleCrossing : public FGameplayAbilityTargetData
{
	GENERATED_USTRUCT_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	FVector ActorLocation = FVector::Zero();

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	FVector ActorRotator = FVector::Zero();

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	int32 ObstacleCrossingType = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	ENeonCharacterState NeonCharacterState = ENeonCharacterState::Stand;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	uint8 FootType = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	TObjectPtr<AActor> ObstacleActor = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	TObjectPtr<UPrimitiveComponent> ObstacleComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	FVector ArmSupportTarget = FVector::Zero();

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	FVector ObstacleTargetUp = FVector::Zero();

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	FVector ObstacleTargetDown = FVector::Zero();

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	FVector ObstacleTargetGround = FVector::Zero();

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	FRotator ObstacleRotation = FRotator::ZeroRotator;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	float ObstacleHeight = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	float ObstacleDepth = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	bool AllowGroundTarget = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	bool IsAcross = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	float Dist2DToObstacle = 0.f;

	
	bool NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess);

	virtual UScriptStruct* GetScriptStruct() const override
	{
		return FNeonGameplayAbilityTargetData_ObstacleCrossing::StaticStruct();
	}
};

template<>
struct TStructOpsTypeTraits<FNeonGameplayAbilityTargetData_ObstacleCrossing> : public TStructOpsTypeTraitsBase2<FNeonGameplayAbilityTargetData_ObstacleCrossing>
{
	enum
	{
		WithNetSerializer = true	// For now this is REQUIRED for FGameplayAbilityTargetDataHandle net serialization to work
	};
};


USTRUCT(BlueprintType)
struct NEONGAME_API FNeonGameplayAbilityTargetData_ObstacleCrossingFullInfo
{
	GENERATED_BODY()
	
	bool bResult = false;
	int32 CurStep = 0;
	int32 ObstacleCrossingType = 0;
	ENeonCharacterState NeonCharacterState;
	FVector ActorLocation = FVector::Zero();
	FQuat ActorRotation;
	FVector Velocity = FVector::Zero();
	FQuat CurrentRotation;
	float CapsuleHalfHeight = 0.f;
	float CapsuleRadius = 0.f;
	float AttachOffset = 0.f;
	float MaxVaultDepth = 0.f;
	float ActorStandRadius = 0.f;
	float CheckDistance = 0.f;
	float MinClimbHeight = 0.f;
	float MaxClimbHeight = 0.f;
	float VerticalLimitPitchAngle = 0.f;
	FVector CharGroundPos = FVector::Zero();
	FHitResult HitResult;

	// Step1:
	TObjectPtr<AActor> ObstacleActor = nullptr;
	TObjectPtr<UPrimitiveComponent> ObstacleComponent = nullptr;
	FVector MinClimbCheckStartPos = FVector::Zero();
	FVector MinClimbCheckTargetPos = FVector::Zero();
	float Step1VerticalSidePitch = 0.f;
	FVector Step1_1MinClimbCheckStartPos = FVector::Zero();
	FVector Step1_1MinClimbCheckTargetPos = FVector::Zero();
	float Step1_1VerticalSidePitch = 0.f;

	//Step2:
	FVector WallNormalCheckStart = FVector::Zero();
	FVector WallNormalCheckTarget = FVector::Zero();
	float Dist2DToObstacle = 0;
	float ActorLocation2DToObstacle = 0;
	FVector WallContactGroundLocation = FVector::Zero();

	//Step3:
	FRotator ObstacleRotation;
	uint8 FootType = 0;
	float Actor2ObstracleYawAngle = 0.f;
	float Actor2ObstracleLimitYawAngle = 0.f;

	//Step4:
	FVector ObstacleTargetUp = FVector::Zero();
	FVector ObstacleTargetUpOffset = FVector::Zero();
	FVector MaxClimbCheckStartPos = FVector::Zero();
	FVector MaxClimbCheckTargetPos = FVector::Zero();
	float DepthCheckDist4_1 = 0.f;
	FVector MaxClimbCheckStartPos4_2 = FVector::Zero();
	FVector MaxClimbCheckTargetPos4_2 = FVector::Zero();
	float DepthCheckDist4_2 = 0.f;
	FVector ArmSupportTarget = FVector::Zero();
	
	//Step5:
	FVector OnTheWallCheckStartPos = FVector::Zero();
	FVector OnTheWallCheckTargetPos = FVector::Zero();
	float ObstacleHeight = 0.f;
	float HorizontalTopPitchAngle = 0.f;

	//Step6:
	FVector WallNormalCheckStartL = FVector::Zero();
	FVector WallNormalCheckTargetL = FVector::Zero();
	FVector WallNormalCheckStartR = FVector::Zero();
	FVector WallNormalCheckTargetR = FVector::Zero();

	//Step7:
	FVector CanStandCheckStartPos = FVector::Zero();
	FVector CanStandCheckTargetPos = FVector::Zero();
	float DepthCheckDist7 = 0.f;

	//Step8:
	FVector CheckVaultCheckStartPos = FVector::Zero();
	FVector CheckVaultCheckTargetPos = FVector::Zero();
	
	//Step9:
	FVector VaultDepthCheckStartPos = FVector::Zero();
	FVector VaultDepthCheckTargetPos = FVector::Zero();
	float ObstacleDepth = 0.f;
	FVector ObstacleTargetDown = FVector::Zero();

	//Step10:
	FVector LandHeightCheckStartPos = FVector::Zero();
	FVector LandHeightCheckTargetPos = FVector::Zero();
	FVector ObstacleTargetGround = FVector::Zero();
	bool bAllowGroundTarget = false;

	FString ToString()
	{
		FString NoneStr(TEXT("None"));
		FString NeonCharacterStateStr = TEXT("Idle");
		if (NeonCharacterState == ENeonCharacterState::Sprint)
		{
			NeonCharacterStateStr = TEXT("Sprint");
		}
		else if (NeonCharacterState == ENeonCharacterState::Run)
		{
			NeonCharacterStateStr = TEXT("Run");
		}
		
		FString FootTypeStr = TEXT("Left");
		if (FootType != 0)
		{
			FootTypeStr = TEXT("Right");
		}
		
		FString FullStr = FString::Printf(
			TEXT("ObstacleCrossingFullInfo:\nbResult:%d, CurStep:%d, ObstacleCrossingType:%d,NeonCharacterState:%s,FootType:%s\nActorLocation:%s, CharGroundPos%s,  ActorRotation:%s, Velocity:%s, Velocity2D:%f\n"
				"CapsuleHalfHeight:%f, CapsuleRadius:%f, AttachOffset:%f, ActorStandRadius:%f, MaxVaultDepth:%f, CheckDistance:%f, MinClimbHeight:%f, MaxClimbHeight:%f, VerticalLimitPitchAngle:%f\n"
				"ObstacleActor:%s, ObstacleComponent:%s\n"
				"Step1:MinClimbCheckStartPos:%s, MinClimbCheckTargetPos:%s, Step1VerticalSidePitch:%f, Step1_1MinClimbCheckStartPos:%s, Step1_1MinClimbCheckTargetPos:%s, Step1_1VerticalSidePitch:%f\n"
				"Step2:WallContactGroundLocation=%s, WallNormalCheckStart:%s, WallNormalCheckTarget:%s, Dist2DToObstacle:%f, ActorLocation2DToObstacle:%f\n"
				"Step3:ObstacleRotation:%s, Actor2ObstracleYawAngle:%f, Actor2ObstracleLimitYawAngle:%f\n"
				"Step4:ObstacleTargetUp:%s, ObstacleTargetUpOffset:%s, MaxClimbCheckStartPos:%s, MaxClimbCheckTargetPos:%s, DepthCheckDist4_1:%f, MaxClimbCheckStartPos4_2:%s, MaxClimbCheckTargetPos4_2:%s, DepthCheckDist4_2:%f\n"
				"Step5:ObstacleHeight:%f, HorizontalTopPitchAngle:%f, OnTheWallCheckStartPos:%s, OnTheWallCheckTargetPos%s\n"
				"Step6:WallNormalCheckStartL:%s, WallNormalCheckTargetL:%s, WallNormalCheckStartR:%s, WallNormalCheckTargetR:%s\n"
				"Step7:CanStandCheckStartPos:%s, CanStandCheckTargetPos:%s, DepthCheckDist7:%f\n"
				"Step8:CheckVaultCheckStartPos:%s, CheckVaultCheckTargetPos:%s\n"
				"Step9:ObstacleTargetDown:%s, ObstacleDepth:%f, VaultDepthCheckStartPos:%s, VaultDepthCheckTargetPos:%s\n"
				"Step10:ObstacleTargetGround:%s, LandHeightCheckStartPos:%s, LandHeightCheckTargetPos:%s\n"
			),
			bResult, CurStep, ObstacleCrossingType, *NeonCharacterStateStr, *FootTypeStr, *ActorLocation.ToString(), *CharGroundPos.ToString(), *ActorRotation.Rotator().ToString(), *Velocity.ToString(), Velocity.Size2D(),
			CapsuleHalfHeight, CapsuleRadius, AttachOffset, ActorStandRadius, MaxVaultDepth, CheckDistance, MinClimbHeight, MaxClimbHeight, VerticalLimitPitchAngle,
			ObstacleActor == nullptr ? *NoneStr : *ObstacleActor->GetName(), ObstacleComponent == nullptr ? *NoneStr : *ObstacleComponent->GetName(),
			*MinClimbCheckStartPos.ToString(), *MinClimbCheckTargetPos.ToString(), Step1VerticalSidePitch, *Step1_1MinClimbCheckStartPos.ToString(), *Step1_1MinClimbCheckTargetPos.ToString(), Step1_1VerticalSidePitch,
			*WallContactGroundLocation.ToString(), *WallNormalCheckStart.ToString(), *WallNormalCheckTarget.ToString(), Dist2DToObstacle, ActorLocation2DToObstacle,
			*ObstacleRotation.ToString(), Actor2ObstracleYawAngle, Actor2ObstracleLimitYawAngle,
			*ObstacleTargetUp.ToString(), *ObstacleTargetUpOffset.ToString(), *MaxClimbCheckStartPos.ToString(), *MaxClimbCheckTargetPos.ToString(), DepthCheckDist4_1, *MaxClimbCheckStartPos4_2.ToString(), *MaxClimbCheckTargetPos4_2.ToString(), DepthCheckDist4_2,
			ObstacleHeight, HorizontalTopPitchAngle, *OnTheWallCheckStartPos.ToString(), *OnTheWallCheckTargetPos.ToString(),
			*WallNormalCheckStartL.ToString(), *WallNormalCheckTargetL.ToString(), *WallNormalCheckStartR.ToString(), *WallNormalCheckTargetR.ToString(),
			*CanStandCheckStartPos.ToString(), *CanStandCheckTargetPos.ToString(), DepthCheckDist7,
			*CheckVaultCheckStartPos.ToString(), *CheckVaultCheckTargetPos.ToString(), 
			*ObstacleTargetDown.ToString(), ObstacleDepth, *VaultDepthCheckStartPos.ToString(), *VaultDepthCheckTargetPos.ToString(),
			*ObstacleTargetGround.ToString(), *LandHeightCheckStartPos.ToString(), *LandHeightCheckTargetPos.ToString()
		);
		return FullStr;
	}
};