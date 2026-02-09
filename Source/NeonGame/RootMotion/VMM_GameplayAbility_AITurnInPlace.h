#pragma once
#include "CoreMinimal.h"
#include "Animation/AnimMontage.h"
#include "TimerManager.h"
#include "GameplayTagContainer.h"
#include "AbilitySystem/Abilities/AI/NeonAIAbilityPassiveBase.h"
#include "AI/NeonAILog.h"
#include "VMM_GameplayAbility_AITurnInPlace.generated.h"

class UBTTask_MoveTo;
// Forward declarations
class ACharacter;
class UAnimInstance;
class UNeonAbilityTask_PlayMontageWaitForEvent;


//@FZJ:把转身抽出来，成为被动技能，与Locomotion并行存在
UCLASS(Blueprintable, Meta = (DisplayName = "VMM AI Turn In Place"))
class NEONGAME_API UVMM_GameplayAbility_AITurnInPlace : public UNeonAIAbilityPassiveBase
{
	GENERATED_BODY()

public:
	UVMM_GameplayAbility_AITurnInPlace();



	//~ Begin UGameplayAbility Interface
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual bool CanActivateAbility_Passive() override;
	virtual bool ActivateAbility_Passive() override;
	virtual bool EndAbility_Passive() override;
	virtual bool OnTick_Passive(float DeltaTime) override;
	//~ End UGameplayAbility Interface
	const UBTTask_MoveTo* GetActiveMoveToTaskNode() const;

	/** Convenience method for abilities to get animation instance - useful for aiming abilities */
	UFUNCTION(BlueprintCallable, DisplayName = "GetAnimInstanceFromActorInfo", Category = Ability)
	UAnimInstance* GetAnimInstanceFromActorInfo() const;

	/** Convenience method for abilities to get movement component - useful for aiming abilities */
	UFUNCTION(BlueprintCallable, DisplayName = "GetMovementComponentFromActorInfo", Category = Ability)
	UMovementComponent* GetMovementComponentFromActorInfo() const;

	/** Convenience method for abilities to get character movement component - useful for aiming abilities */
	UFUNCTION(BlueprintCallable, DisplayName = "GetVirtualCharacterMovementComponentFromActorInfo", Category = Ability)
	UNeonCharacterMovementComponentBase* GetVirtualCharacterMovementComponentFromActorInfo() const;
	

	/** Return desired input angle direction. Example: Start, Pivot */
	//FRotator GetDesiredInputRotation() const;


	/** Return desired input angle direction. Example: Start, Pivot */
	//EAngleDirection GetDesiredInputDirection(FRotator* OutRotation = nullptr) const;

	FChooserFilterParameters GetChooserFilterParameters(FChooserFootPositionSelection InFootPositionSelection);

	UFUNCTION()
	void OnTurnMontageBlendOut(UAnimMontage* InMontage, bool bInterrupted);

	UFUNCTION()
	void OnTurnMontageEnded(UAnimMontage* InMontage, bool bInterrupted);

protected:

	/** Return foot index from last locomotion animation */
	int32 GetFootPosition();


	/** Return whether the change turn animation can be response */
	virtual bool CanChangeTurn(const UVMM_LocomotionData* InData, const FLocomotionParams* InParams
		, bool* OutResult = nullptr, float* OutBlendTime = nullptr);

	/** Plays a skill montage and handles replication and prediction based on passed in ability/activation info */
	virtual int32 PlaySkillMontage(const FVirtualSkillParamsGroup& InSkillParamsGroup, UAnimMontage*& OutPlayMontage, float InPlayRate = 1.f, float InStartPosition = 0.f, const UVMM_LocomotionData* FutureData = nullptr);

protected:

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Turn Ability")
	FVector2D FollowAngleRange = FVector2D(-20.f, 20.f);

	//UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Turn Ability")
	//float PredictTargetMoveTime = 0.3f;

protected:

	/** Cached montage blend out delegate */
	FOnMontageBlendingOutStarted MontageBlendOutDelegate;

	/** Cached montage blend ended delegate */
	FOnMontageEnded MontageBlendEndedDelegate;


	///** Data structure for montages that were instigated locally (everything if server, predictive if client. replicated if simulated proxy) */
	//FVirtualSkillParamsGroup SkillParamsGroup;

	//UPROPERTY()
	//TObjectPtr<const class UVMM_LocomotionData> ActivateDataAsset;


	/** Cached turn in place montage */
	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> TurnMontage;


	TObjectPtr<const UVMM_LocomotionData> LocomotionData;

	/** Cached turn in place montage rotation angle */
	float TurnAngle;


	FRotator FirstTargetRotation;

private:

	/** The target actor that the AI is currently trying to face. Updated on ability activation. */
	/*UPROPERTY(Transient)
	TWeakObjectPtr<const AActor> TrackedTargetActor;*/

	uint8 bPausedMoveToTask : 1;


};
