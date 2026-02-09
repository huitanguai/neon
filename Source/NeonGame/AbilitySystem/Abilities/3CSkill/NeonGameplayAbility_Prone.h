#pragma once
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"

#include "NeonGameplayAbility_Prone.generated.h"

class UObject;
struct FFrame;
struct FGameplayAbilityActorInfo;
struct FGameplayTagContainer;
class UCurveFloat;
class ALyraCharacter;


/**
 * UNeonGameplayAbility_Prone
 *
 *	Gameplay ability used for character Swoop.
 */
UCLASS()
class UNeonGameplayAbility_Prone : public ULyraGameplayAbility
{
	GENERATED_BODY()

public:
	UNeonGameplayAbility_Prone(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
protected:
	virtual void StartTick() override;

	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const override;
	virtual bool ShouldAbilityRespondToEvent(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayEventData* Payload) const override;
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual bool OnTick(float DeltaTime) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
	UFUNCTION()
	void OnMontageBlendOut(FGameplayTag EventTag, FGameplayEventData EventData);

	UFUNCTION()
	void OnCharacterDiveStepEvent(AActor* Actor, ECharacterDiveStep DiveStep);
	void OnTickCheckProne2Stand(AActor* Actor);

	UFUNCTION()
	void OnCharacterInputTagEvent(ACharacter* Character, FGameplayTag InputTag);
public:
	void EnableProneCapsuleCollisionComponent(bool bEnable);

	// 匍匐起身时间, 大于此时间退出匍匐
	UPROPERTY(EditAnywhere, Category = "Prone")
	float GettingUpUntilEndTime = 1.0f;

	// 匍匐起身结束之后(退出匍匐之后), 下一次可以飞扑的间隔时间
	UPROPERTY(EditAnywhere, Category = "Prone")
	float DiveIntervalTimeAfterProneEnd = 2.0f;

	// @muchen：临时功能，用于测试匍匐移动表现
	UPROPERTY(EditAnywhere, Category = "Prone")
	bool UseProneMove = false;

	UPROPERTY(EditAnywhere, Category = "Prone")
	float ProneHalfHeight = 50.f;

	UPROPERTY(EditAnywhere, Category = "Debug")
	bool bDebug = false;

	bool bProne2LandOver = false;
	bool bDelayNextTick = false;

	double CurGettingUpTime = 0.f;
	bool bStartGettingUp = false;
};
