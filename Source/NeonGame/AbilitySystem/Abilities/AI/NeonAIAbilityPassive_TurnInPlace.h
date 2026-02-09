#pragma once
#include "CoreMinimal.h"
#include "NeonAIAbilityPassiveBase.h"
#include "Animation/AnimMontage.h"
#include "TimerManager.h"
#include "GameplayTagContainer.h"
#include "AI/NeonAILog.h"
#include "NeonAIAbilityPassive_TurnInPlace.generated.h"

class UBTTask_MoveTo;
// Forward declarations
class ACharacter;
class UAnimInstance;
class UNeonAbilityTask_PlayMontageWaitForEvent;

// TODO: 合入到Condition中
/**
 * @struct FNeonAIAbilityTurnInPlaceInfo
 * @brief Configuration for a single turn animation, defining its applicable angle range and rotational properties.
 */
USTRUCT(BlueprintType)
struct FNeonAIAbilityTurnInPlaceInfo
{
	GENERATED_BODY()

	/** The minimum angle (degrees) this animation is suitable for. Positive for right turn, negative for left. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation", meta = (ToolTip = "Minimum angle (degrees) this animation is suitable for. E.g., 30 for right turn, -60 for left."))
	float MinAngle = 0.f;

	/** The maximum angle (degrees) this animation is suitable for. Positive for right turn, negative for left. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation", meta = (ToolTip = "Maximum angle (degrees) this animation is suitable for. E.g., 60 for right turn, -30 for left."))
	float MaxAngle = 0.f;

	/** Animation montage for this specific turn. Must have root motion that contributes to rotation. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation", meta = (ToolTip = "Animation montage for this turn. Must use root motion for rotation."))
	TSoftObjectPtr<UAnimMontage> Montage;

	void Initialize()
	{
		if (MinAngle > MaxAngle)
		{
			float Temp = MinAngle;
			MinAngle = MaxAngle;
			MaxAngle = Temp;
		}
	}
};

// TODO:结合MotionWrapping实现精准转向
/**
 * @class UNeonAIAbilityPassive_TurnInPlace
 * @brief A passive AI ability that makes the character turn to face a target by playing a root motion animation.
 * The ability handles selection of the appropriate animation based on the required turn angle and
 * calculates a RootMotionTranslationScale to achieve precise orientation.
 * It also supports early termination if the target is aligned before the animation completes.
 */
UCLASS(Blueprintable, Meta = (DisplayName = "Passive Ability: Turn In Place"))
class NEONGAME_API UNeonAIAbilityPassive_TurnInPlace : public UNeonAIAbilityPassiveBase
{
	GENERATED_BODY()

public:
	UNeonAIAbilityPassive_TurnInPlace();

	//~ Begin UGameplayAbility Interface
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	//~ End UGameplayAbility Interface

	virtual bool CanActivateAbility_Passive() override;
	virtual bool ActivateAbility_Passive() override;
	virtual bool EndAbility_Passive() override;
	virtual bool OnTick_Passive(float DeltaTime) override;

	void InitializeTurnAnims();

	bool CheckActiveMontageSlotsPass(const ACharacter* Character) const;

	bool PlayAbilityMontage(UAnimMontage* AbilityMontage, float PlayRate = 1.f, const FName& StartSection = NAME_None, bool bStopWhenAbilityEnds = true, float RootMotionTranslationScale = 1.f);

	const UBTTask_MoveTo* GetActiveMoveToTaskNode() const;

	UFUNCTION()
	void OnAnimMontageTaskCompleted(FGameplayTag EventTag, FGameplayEventData EventData);

	UFUNCTION()
	void OnAnimMontageTaskBlendOut(FGameplayTag EventTag, FGameplayEventData EventData);

	UFUNCTION()
	void OnAnimMontageTaskInterrupted(FGameplayTag EventTag, FGameplayEventData EventData);

	UFUNCTION()
	void OnAnimMontageTaskCancelled(FGameplayTag EventTag, FGameplayEventData EventData);

protected:
	// 配置的槽位如果有正在激活的蒙太奇将会阻挡当前技能的激活
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Turn Ability|Animation", meta=(GetOptions = "/Script/NeonGame.NeonAIAbilitySettings.GetCommonAnimationSlotOptions"))
	TArray<FName> BlockAbilityWhenActiveMontageSlots;
	
	/** Main configuration for turn animations. Define animations for different turn angle ranges. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Turn Ability|Animation", Meta = (ToolTip = "Define animations for different turn angle ranges."))
	TArray<FNeonAIAbilityTurnInPlaceInfo> TurnAnimations;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Turn Ability")
	float SpeedAsStill = 50.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Turn Ability")
	float EarlyEndAngleThreshold = 5.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Turn Ability")
	FVector2D NotPredictMoveAngleRange = FVector2D(-45.f, 45.f);
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Turn Ability")
	float PredictTargetMoveTime = 0.3f;

	/**
	 * Selects the best montage based on the required turn angle and starts playing it.
	 * Calculates and applies the necessary RootMotionTranslationScale.
	 * @param RequiredAngleDifference The yaw angle (degrees) the AI needs to turn. Positive for right, negative for left.
	 * @return True if a montage was successfully found and an attempt to play it was made.
	 */
	virtual UAnimMontage* SelectAndPlayTurnMontage(float RequiredAngleDifference) const;

	/**
	 * Calculates the yaw angle difference (in degrees) from the AI character to the target actor.
	 * @param TargetActor The actor to calculate the angle to.
	 * @return The yaw angle difference. Positive if target is to the AI's right, negative if to the left. Returns 0.f if no valid actors.
	 */
	float CalculateYawAngleDifferenceToActor(const AActor* TargetActor) const;

private:

	/** The target actor that the AI is currently trying to face. Updated on ability activation. */
	UPROPERTY(Transient)
	TWeakObjectPtr<const AActor> TrackedTargetActor;

	uint8 bPausedMoveToTask : 1;

	// TODO: 提取到基类
	// RootMotionScale 目前对旋转RM无效
	mutable float RootMotionScale = 1.f;
	mutable int32 LastChosenMontageIndex = -1;
	UPROPERTY(Transient)
	TObjectPtr<UNeonAbilityTask_PlayMontageWaitForEvent> MontageTask;
};
