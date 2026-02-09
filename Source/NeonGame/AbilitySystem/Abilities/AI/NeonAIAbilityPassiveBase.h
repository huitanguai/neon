#pragma once
#include "CoreMinimal.h"
#include "NeonAIAbilityMontageBase.h"
#include "NeonAIAbilityPassiveBase.generated.h"

class UNeonAIConditionEventBase;
struct FNeonAIConditionEventSucceedInfo;

UCLASS()
class UNeonAIAbilityPassiveBase : public UNeonAIAbilityBase
{
	GENERATED_BODY()

public:
	UNeonAIAbilityPassiveBase();

	//~ Begin UObject Interface
	virtual void PostLoad() override;
	//~ End UObject Interface

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

	// 是否能激活被动技能
	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags = nullptr, const FGameplayTagContainer* TargetTags = nullptr, FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;

	// 开始监听被动技能
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	// 结束监听被动技能
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	// 真正执行被动技能逻辑
	virtual bool OnTick(float DeltaTime) override;

	virtual bool CanActivateAbility_Passive();

	virtual bool ActivateAbility_Passive();

	virtual bool EndAbility_Passive();

	virtual bool OnTick_Passive(float DeltaTime);

	bool IsActivePassive() const { return bActivePassive; }
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="PassiveAbility")
	float PassiveAbilityCoolDown = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="PassiveAbility")
	uint8 bPauseBrainWhenPassiveActive : 1;

private:
	double LastPassiveAbilityActivateTimeStamp = -1.f;
	uint8 bActivePassive : 1;
};
