// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NeonSkillGABase_TargetMarking.h"
#include "NeonSkillGABase_UltMarkEmit.h"
#include "NeonSkillBase_TopDownSkill.generated.h"

class UNeonCam_TopDown;
class UInputAction;
class UInputMappingContext;
/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonSkillBase_TopDownSkill : public UNeonSkillGABase_UltMarkEmit
{
	GENERATED_BODY()
public:
	UNeonSkillBase_TopDownSkill();
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
protected:
	virtual void OnMarkTargetDataCompleted(const FGameplayAbilityTargetDataHandle& Data) override;

	UFUNCTION()
	void BindInput();
	UFUNCTION()
	void RemoveInputBind();
	UFUNCTION()
	void InitCameraModeInstance();
	UFUNCTION()
	void Input_MouseRightClick(const FInputActionValue& InputValue);
	UFUNCTION()
	void Input_MouseWheel(const FInputActionValue& InputValue);
	
	
protected:
	UPROPERTY(BlueprintReadWrite,EditDefaultsOnly,Category = "TopDown | Config")
	TObjectPtr<UInputMappingContext >InputMappingContext;
	UPROPERTY(BlueprintReadWrite,EditDefaultsOnly,Category = "TopDown | Config")
	TObjectPtr<UInputAction> MouseRightClickAction;
	UPROPERTY(BlueprintReadWrite,EditDefaultsOnly,Category = "TopDown | Config")
	TObjectPtr<UInputAction >MouseWheelAction;
	UPROPERTY(BlueprintReadWrite,EditDefaultsOnly,Category = "TopDown | Config")
	TSubclassOf<UNeonCam_TopDown> TopDownCameraModeClass;
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category = "TopDown | Config")
	bool bEnableMinDistanceClamp = false;
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category = "TopDown | Config")
	float MinDistance = 500.0f;
private:
	UPROPERTY()
	TWeakObjectPtr<UNeonCam_TopDown> TopDownCameraModeInstance;
	
	uint32 RightClickBindHandle;
	uint32 WheelInputBindHandle;
};
