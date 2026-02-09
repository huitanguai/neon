#pragma once
#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/AI/NeonAIAbilityMontageBase.h"
#include "Animation/AnimMontage.h"
#include "TimerManager.h"
#include "GameplayTagContainer.h"
#include "AI/NeonAILog.h"
#include "VMM_GameplayAbility_AI_Idlebreak.generated.h"

class UBTTask_MoveTo;
// Forward declarations
class ACharacter;
class UAnimInstance;
class UNeonAbilityTask_PlayMontageWaitForEvent;


//@FZJ:把转身抽出来，成为被动技能，与Locomotion并行存在
UCLASS(Blueprintable, Meta = (DisplayName = "VMM AI Idle Break"))
class NEONGAME_API UVMM_GameplayAbility_AI_Idlebreak: public UNeonAIAbilityMontageBase
{
	GENERATED_BODY()

public:
	UVMM_GameplayAbility_AI_Idlebreak();



	//~ Begin UGameplayAbility Interface
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags = nullptr, const FGameplayTagContainer* TargetTags = nullptr, FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;

	virtual bool ChooseMontageToPlay(const FNeonAIAbilityMontageChooseInputParams& InputParams, FNeonAIAbilityMontageChooseOutputParams& OutputParams) const;

	//virtual bool ActivateAbility_Passive() override;
	//virtual bool EndAbility_Passive() override;
	//virtual bool OnTick_Passive(float DeltaTime) override;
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
	
	//void OnRelaxedTimerEvent();
	FChooserFilterParameters GetChooserFilterParameters(FChooserFootPositionSelection InFootPositionSelection);

	UFUNCTION()
	void OnMontageBlendOut(UAnimMontage* InMontage, bool bInterrupted);

	UFUNCTION()
	void OnMontageEnded(UAnimMontage* InMontage, bool bInterrupted);

protected:

	/** Return foot index from last locomotion animation */
	int32 GetFootPosition();

	/** Return desired input angle direction. Example: Start, Pivot */
	//EAngleDirection GetDesiredInputDirection(FRotator* OutRotation = nullptr) const;

	/** Plays a skill montage and handles replication and prediction based on passed in ability/activation info */
	virtual int32 PlaySkillMontage(const FVirtualSkillParamsGroup& InSkillParamsGroup, UAnimMontage*& OutPlayMontage, float InPlayRate = 1.f, float InStartPosition = 0.f, const UVMM_LocomotionData* FutureData = nullptr);

	//UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Turn Ability")
	//FVector2D FollowAngleRange = FVector2D(-20.f, 20.f);

	/** Cached turn in place montage */
	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> LastMontage;


	//TObjectPtr<const UVMM_LocomotionData> LocomotionData;
	//UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Turn Ability")
	//float PredictTargetMoveTime = 0.3f;

protected:

	/** Cached montage blend out delegate */
	FOnMontageBlendingOutStarted MontageBlendOutDelegate;

	/** Cached montage blend ended delegate */
	FOnMontageEnded MontageBlendEndedDelegate;

};
