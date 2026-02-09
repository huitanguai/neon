// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NeonSkillGameplayAbilityBase.h"
#include "NeonGameplayAbility_Range.generated.h"

class ANeonProjectileBase;

USTRUCT(BlueprintType)
struct FProjectileSolution
{
	GENERATED_BODY()
    
	UPROPERTY(BlueprintReadOnly)
	FVector InitialVelocity;
    
	UPROPERTY(BlueprintReadOnly)
	float Gravity = 0.f;
    
	UPROPERTY(BlueprintReadOnly)
	float RiseTime = 0.f;
    
	UPROPERTY(BlueprintReadOnly)
	bool bIsValid = false;
};

USTRUCT(BlueprintType)
struct FProjectileCalculationParams
{
	GENERATED_BODY()

	FProjectileCalculationParams() = default;
	
	FProjectileCalculationParams(
		const FVector& InStartLocation,
		const FVector& InTargetLocation,
		float InHorizontalVelocity = 0.0f,
		float InMaxHeight = 0.0f,
		float InMinLaunchAngle = 30.0f,
		float InMaxLaunchAngle = 60.0f,
		float InMinGravityAllowed = 300.0f,
		float InRadius = 0.0f)
		: StartLocation(InStartLocation),
		  TargetLocation(InTargetLocation),
		  HorizontalVelocity(InHorizontalVelocity),
		  MaxHeight(InMaxHeight),
		  MinLaunchAngle(InMinLaunchAngle),
		  MaxLaunchAngle(InMaxLaunchAngle),
		  MinGravityAllowed(InMinGravityAllowed),
		  UniformSamplingRadius(InRadius)
	{}
	
	UPROPERTY(BlueprintReadWrite, Category="Projectile")
	FVector StartLocation = FVector::ZeroVector;
	
	UPROPERTY(BlueprintReadWrite, Category="Projectile")
	FVector TargetLocation = FVector::ZeroVector;
    
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Projectile")
	float HorizontalVelocity = 0.f;
    
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Projectile")
	float MaxHeight = 0.0f;

	// Pitch
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Projectile")
	float MinLaunchAngle = 30.0f;

	// Pitch
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Projectile")
	float MaxLaunchAngle = 60.0f;
    
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Projectile")
	float MinGravityAllowed = 300.0f;
    
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Projectile")
	float AngleTolerance = 0.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Projectile")
	float UniformSamplingRadius = 0.0f;
};

USTRUCT(BlueprintType)
struct FProjectileAimClampParams {
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Clamp Settings", meta = (ClampMin = -90, ClampMax = 90))
	float MinPitch = -70.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Clamp Settings", meta = (ClampMin = -90, ClampMax = 90))
	float MaxPitch = -20.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Clamp Settings", meta = (ClampMin = 0, ClampMax = 180))
	float MaxYaw = 90.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Clamp Settings", meta = (ClampMin = 0))
	float TurnSpeed = 10.f;
	
	FProjectileAimClampParams() = default;

	FProjectileAimClampParams(float InMinPitch, float InMaxPitch, float InMaxYaw, float InTurnSpeed)
		: MinPitch(InMinPitch)
		, MaxPitch(InMaxPitch)
		, MaxYaw(InMaxYaw)
		, TurnSpeed(InTurnSpeed)
	{}
};


class ANeonBehaviorProjectileBase;
/**
 * 远程技能
 */
UCLASS()
class NEONGAME_API UNeonGameplayAbility_Range : public UNeonSkillGameplayAbilityBase
{
	GENERATED_BODY()
	
public:
	UNeonGameplayAbility_Range(const FObjectInitializer& ObjectInitializer);

	// Based on the constraint parameters in the class
	UFUNCTION(BlueprintCallable)
	void CalculateProjectileSolution(FProjectileCalculationParams& CalculationParams, FProjectileSolution& OutProjectileSolution, const FVector StartLocation, const FVector EndLocation);

protected:
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category="Config")
	FName SpawnSocket = "Socket_ProjectileSpawn";

	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config|Animation")
	TArray<TObjectPtr<UAnimMontage>> Montages;


	UFUNCTION(BlueprintCallable, Category="Config|Animation")
	FORCEINLINE UAnimMontage* GetRandomMontage()
	{
		if (Montages.Num() == 0)
		{
			K2_EndAbility();
			return nullptr;
		}
	    
		return Montages[FMath::RandRange(0, Montages.Num() - 1)];
	}
	
protected:	
	// Transform will be updated if the socket is valid
	UFUNCTION(BlueprintCallable)
	FTransform GetTransformFromSocket() const;

	// AS调
	UFUNCTION(BlueprintCallable)
	bool HasMatchingGameplayTag_AS(FGameplayTag TagToCheck) const;

	UFUNCTION(BlueprintCallable)
	bool VMM_SetCharacterRotation_AS(FRotator Rotation);

	UFUNCTION(BlueprintCallable)
	float FixedTurn(float CurrentYaw, float TargetYaw, float DeltaYaw);
};
