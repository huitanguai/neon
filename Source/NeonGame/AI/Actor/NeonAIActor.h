// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NeonAIMoveTargetInterface.h"
#include "GameFramework/Actor.h"
#include "Perception/AISightTargetInterface.h"
#include "Teams/LyraTeamAgentInterface.h"
#include "NeonAIActor.generated.h"

class UNeonAIPerceptionStimuliSourceComponent;
//承载AI的最小单位，没有冗余的额外逻辑，可适用于炮台、地雷这样
UCLASS()
class NEONGAME_API ANeonAIActor : public AActor, public ILyraTeamAgentInterface, public IAISightTargetInterface, public INeonAIMoveTargetInterface
{
	GENERATED_BODY()

public:
	ANeonAIActor();

#pragma region ILyraTeamAgentInterface
public:
	virtual void SetGenericTeamId(const FGenericTeamId& NewTeamID) override;
	virtual FGenericTeamId GetGenericTeamId() const override;
	virtual FOnLyraTeamIndexChangedDelegate* GetOnTeamIndexChangedDelegate() override;

	UFUNCTION(BlueprintCallable, Category = "AI")
	void K2_SetGenericTeamId(const FGenericTeamId& NewTeamID) { SetGenericTeamId(NewTeamID); }

	UFUNCTION(BlueprintCallable, Category = "AI")
	FGenericTeamId K2_GetGenericTeamId() const { return MyTeamID; }

protected:
	UPROPERTY(EditDefaultsOnly, ReplicatedUsing = OnRep_MyTeamID)
	FGenericTeamId MyTeamID;

	UPROPERTY()
	FOnLyraTeamIndexChangedDelegate OnTeamChangedDelegate;

	UFUNCTION()
	void OnRep_MyTeamID(FGenericTeamId OldTeamID);
#pragma endregion ILyraTeamAgentInterface

#pragma region IAIightTargetInterface

public:
	virtual UAISense_Sight::EVisibilityResult CanBeSeenFrom(const FCanBeSeenFromContext& Context, FVector& OutSeenLocation, int32& OutNumberOfLoSChecksPerformed, int32& OutNumberOfAsyncLosCheckRequested, float& OutSightStrength, int32* UserData = nullptr, const FOnPendingVisibilityQueryProcessedDelegate* Delegate = nullptr) override;

#pragma endregion

#pragma region INeonAIMoveTargetInterface

public:
	virtual bool IsDirectionalAcceptanceEnabled() const override;
	virtual FVector GetMoveTargetAnchorLocation() const override;
	virtual float GetMoveTargetAcceptanceRadiusForDirection(const FVector& ApproachDirection) const override;
	virtual float GetMoveTargetAcceptanceRadiusForActor(const AActor* MovingActor) const override;
	virtual FVector GetMoveTargetDestinationForActor(const AActor* MovingActor) const override;
	virtual bool ShouldUseAdjustedDestinationForHatred() const override;

	// 是否启用方向接受半径
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "AI|MoveTarget")
	bool bEnableDirectionalAcceptance = false;

	// 是否对仇恨/移动使用修正后的目的地（沿接近方向偏移）
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "AI|MoveTarget")
	bool bUseAdjustedDestinationForHatred = false;

	// 逻辑锚点偏移，默认在 Actor 中心
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "AI|MoveTarget")
	FVector MoveTargetAnchorOffset = FVector::ZeroVector;

	// Blueprint overrides for move target computations (optional).
	UFUNCTION(BlueprintImplementableEvent, Category = "AI|MoveTarget")
	FVector K2_GetMoveTargetAnchorLocation() const;

	UFUNCTION(BlueprintImplementableEvent, Category = "AI|MoveTarget")
	float K2_GetMoveTargetAcceptanceRadiusForDirection(const FVector& ApproachDirection) const;

	UFUNCTION(BlueprintImplementableEvent, Category = "AI|MoveTarget")
	float K2_GetMoveTargetAcceptanceRadiusForActor(const AActor* MovingActor) const;

	UFUNCTION(BlueprintImplementableEvent, Category = "AI|MoveTarget")
	FVector K2_GetMoveTargetDestinationForActor(const AActor* MovingActor) const;
	
#pragma endregion 

protected:
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	UPROPERTY()
	TObjectPtr<UNeonAIPerceptionStimuliSourceComponent> PerceptionStimuliSourceComponent;
};
