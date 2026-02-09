// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "GameFramework/CharacterMovementComponent.h"
#include "AbilitySystem/NeonAbilitySystemListener.h"
#include "Character/Movement/NeonMovementConfig.h"
#include "NativeGameplayTags.h"
#include "Base/Components/NeonCharacterMovementComponentBase.h"

#include "LyraCharacterMovementComponent.generated.h"

class UObject;
struct FFrame;

NEONGAME_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Gameplay_MovementStopped);

/**
 * FLyraCharacterGroundInfo
 *
 *	Information about the ground under the character.  It only gets updated as needed.
 */
USTRUCT(BlueprintType)
struct FLyraCharacterGroundInfo
{
	GENERATED_BODY()

	FLyraCharacterGroundInfo()
		: LastUpdateFrame(0)
		, GroundDistance(0.0f)
	{}

	uint64 LastUpdateFrame;

	UPROPERTY(BlueprintReadOnly)
	FHitResult GroundHitResult;

	UPROPERTY(BlueprintReadOnly)
	float GroundDistance;
};


/**
 * ULyraCharacterMovementComponent
 *
 *	The base character movement component class used by this project.
 */
UCLASS(Config = Game)
class NEONGAME_API ULyraCharacterMovementComponent : public UNeonCharacterMovementComponentBase, public INeonAbilitySystemListener
{
	GENERATED_BODY()

public:

	ULyraCharacterMovementComponent(const FObjectInitializer& ObjectInitializer);
	virtual void SimulateMovement(float DeltaTime) override;

	virtual bool CanAttemptJump() const override;

	// Returns the current ground info.  Calling this will update the ground info if it's out of date.
	UFUNCTION(BlueprintCallable, Category = "Lyra|CharacterMovement")
	const FLyraCharacterGroundInfo& GetGroundInfo();

	void SetReplicatedAcceleration(const FVector& InAcceleration);

	//~UMovementComponent interface
	virtual FRotator GetDeltaRotation(float DeltaTime) const override;
	virtual float GetMaxSpeed() const override;
	//~End of UMovementComponent interface

	//~UCharacterMovementComponent interface
	virtual void CalcVelocity(float DeltaTime, float Friction, bool bFluid, float BrakingDeceleration) override;
	virtual void ServerMove_PerformMovement(const FCharacterNetworkMoveData& MoveData) override;
	virtual void SmoothClientPosition_UpdateVisuals() override;
	virtual void UpdateCharacterStateBeforeMovement(float DeltaSeconds) override;
	//~End of UCharacterMovementComponent interface

	//~UNeonCharacterMovementComponentBase interface
	virtual float GetRotationSmoothSpeed(float InRemainingAngle, float InDeltaSeconds) override;
	//~End of UNeonCharacterMovementComponentBase interface

	//~INeonAbilitySystemListener interface
	virtual void InitializeWithAbilitySystem(ULyraAbilitySystemComponent* InASC) override;
	virtual void UninitializeFromAbilitySystem() override;
	//~End of INeonAbilitySystemListener interface

	void UpdateMovementParameter(const FGameplayTag InTag, int32 NewCount);

public:
	UFUNCTION(BlueprintPure, Category="Neon|CharacterMovement")
	bool IsSprinting() const;

	UFUNCTION(BlueprintPure, Category="Neon|CharacterMovement")
	bool IsMoving(float SpeedThreshold=1) const;


	float DashMaxSpeed = 800.f;
	float DiveMaxSpeed = 600.f;

protected:

	virtual void InitializeComponent() override;
	
	ENeonMovementMode SelectMovementMode() const;

protected:

	// Cached ground info for the character.  Do not access this directly!  It's only updated when accessed via GetGroundInfo().
	FLyraCharacterGroundInfo CachedGroundInfo;

	FNeonMovementPatternConfig CurrMovementPatternConfig;

	UPROPERTY(Transient)
	bool bHasReplicatedAcceleration = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<UNeonMovementConfig> MovementConfig;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	ENeonMovementPattern MovementPattern = ENeonMovementPattern::Combat;
	
	UPROPERTY(Transient)
	TObjectPtr<class UVMM_AnimInstance> CachedAnimInstance;
};
