#pragma once


#include "CoreMinimal.h"
#include "NeonGameplayAbility_ShootWeapon.h"
#include "NeonGameplayAbility_ShootWeapon_Reload.h"
#include "NeonGameplayAbility_ShootWeapon_PickCard.generated.h"

/**
 * 
 */
UCLASS()
class  UNeonGameplayAbility_ShootWeapon_PickCard : public UNeonGameplayAbility_ShootWeapon_Reload
{
	GENERATED_BODY()


	virtual void OnGiveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec) override;
	
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
	
public:
	UFUNCTION(BlueprintCallable)
	int32 PickFirstCard();

	UFUNCTION(BlueprintCallable,BlueprintNativeEvent)
	void SwitchCardInTimer();
	
	
protected:

	UFUNCTION()
	void InitializeCardWeights();

	UPROPERTY()
	TArray<int32> CardWeights;
	
	
	UPROPERTY(EditAnywhere,BlueprintReadWrite)
	float SwitchInterval = 1.f;

	UPROPERTY(EditAnywhere,BlueprintReadWrite)
	int32 CurCardID = -1;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FTimerHandle PickCardTimerHandle;
	
};
