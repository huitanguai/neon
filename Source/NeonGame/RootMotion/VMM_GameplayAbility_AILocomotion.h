
#pragma once

#include "RootMotion/VMM_GameplayAbility_Locomotion.h"
#include "VMM_GameplayAbility_AILocomotion.generated.h"


//For Monster Locomotion ： avoid influence hero Locomotion
UCLASS()
class NEONGAME_API UVMM_GameplayAbility_AILocomotion : public UVMM_GameplayAbility_Locomotion
{
	GENERATED_BODY()

public:

#pragma region BaseFunction
	/** Actually activate ability, do not call this directly */
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle InHandle
		, const FGameplayAbilityActorInfo* InActorInfo, const FGameplayAbilityActivationInfo InActivationInfo
		, const FGameplayEventData* InTriggerEventData) override;

	/** Native function, called if an ability ends normally or abnormally. If bReplicate is set to true, try to replicate the ending to the client/server */
	virtual void EndAbility(const FGameplayAbilitySpecHandle InHandle
		, const FGameplayAbilityActorInfo* InActorInfo, const FGameplayAbilityActivationInfo InActivationInfo
		, bool bReplicateEndAbility, bool bWasCancelled) override;

	virtual const ELocomotionStatus GetLocomotionStatus() const;

	virtual void ResponseMovementDirection(UNeonCharacterMovementComponentBase* InMovementComp);

	virtual void OnCharacterRotationModeChanged(const ECharacterRotationMode InCharacterRotationMode, const ECharacterRotationMode InLastCharacterRotationMode);
	//怪物有很多全身技能，用来处理技能结束的时候输入问题
	void  OnAbilitySystemTriggerEnded(const FAbilityEndedData& AbilityThatEnded);

	virtual void SetLocomotionData(const UVMM_LocomotionData* InData);

	virtual void ResetSameLocomotionStatus(const ELocomotionStatus& InStatus);

	virtual void OnAnimSkillMontageBlendOutEvent(UAnimMontage* InMontage, bool bInterrupted, ELocomotionStatus InStaus);

	/** Response play start animation */
	virtual bool ResponseMovementStart(const FGameplayTag& InGait, const EAngleDirection& InFaceDirection, const ECardinalDirection& InDirection);

	/** Response play Loop animation */
	virtual bool ResponseMovementLoop(const FGameplayTag& InGait, const ECardinalDirection& InDirection);
	
	/** Response play stop animation */
	virtual bool ResponseMovementStop(const FGameplayTag& InGait, const ECardinalDirection& InDirection);

	virtual FChooserFilterParameters GetChooserFilterParameters(ELocomotionStatus InLocomotionStatus, FChooserFootPositionSelection InFootPositionSelection);


	// Rotation Mode Changed Event
	UFUNCTION()
	virtual void OnBlockInputModeChangedEventCallback(const FGameplayTag InTag, int32 InTagCount);

	void RegisterBlockInputModeChangedEvent(UAbilitySystemComponent* InAbilityComponent, UNeonCharacterMovementComponentBase* InCMC);

	void UnRegisterBlockInputModeChangedEvent(UAbilitySystemComponent* InAbilityComponent, UNeonCharacterMovementComponentBase* InCMC);

	virtual float GetAcceptableRadius(bool bIsMaxDist);


	virtual void TryEnterRelaxed();

#pragma endregion

#pragma region Trun
	/** Response face rotation changed, @See ACharacter::FaceRotation() - Client */
	virtual void OnFaceRotation(const float InDeltaSeconds, const FRotator InControlRotation);

	/** Return desired input angle direction. Example: Start, Pivot */
	virtual FRotator GetDesiredInputRotation() const;

	/** Update play turn in place animation */
	virtual bool UpdateTurnInPlace(const float InDeltaSeconds);

	/** Response play turn in place animation */
	virtual bool ResponseTurnInPlace(const FGameplayTag& InGait, const EAngleDirection& InDirection);
#pragma endregion


#pragma region Jump

	/** Response movement mode changed callback from character - Any */
	virtual void OnMovementModeChange(ACharacter* InCharacter, EMovementMode PrevMovementMode, uint8 PreviousCustomMode);

	virtual const FLocomotionParams* GetJumpParams(const ELocomotionStatus InStatus, float& InStartPosition);

	virtual bool ResponseMovementJump(UNeonCharacterMovementComponentBase* InMovementComp, const ELocomotionStatus InStatus);
#pragma endregion




protected:


private:
	float LastEmotionTime;
};
