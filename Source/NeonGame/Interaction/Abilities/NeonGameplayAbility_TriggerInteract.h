#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/NeonGameplayAbility.h"
#include "NeonGameplayAbility_TriggerInteract.generated.h"

class UNeonInteractionComponent;


// 触发交互信息
USTRUCT(BlueprintType)
struct FTriggerInteractionInfos
{
	GENERATED_BODY()

	// 交互组件
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<UNeonInteractionComponent> InteractionComponent;
	
	// 交互ID
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int InteractionId;

	// 激活标记位
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bActive;
};


/** 由按键触发流程 */
UCLASS()
class NEONGAME_API UNeonGameplayAbility_TriggerInteract : public UNeonGameplayAbility
{
	GENERATED_BODY()
	
public:
	UNeonGameplayAbility_TriggerInteract(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
	
	/** 视锥夹角角度 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Interact Detect")
	float SightConeAngle = 90.f;

	/** 距离相近阈值, 当交互物都在该范围以内时, 玩家到交互物的距离视为相同, 此时使用优先级策略 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Interact Detect")
	float DistTolerance = 50.0f;
	
	/** 技能冷却时间 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Config")
	float CooldownDuration = 0.2f;
	
	/** 获取能够进行交互的组件列表 */
	UFUNCTION(BlueprintNativeEvent)
	bool GetTriggerInteractionComps(TArray<FTriggerInteractionInfos>& TriggerInteractions);

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void ApplyCooldown(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) const override;
	virtual const FGameplayTagContainer* GetCooldownTags() const override;
	
private:
	/** 执行交互触发流程 */
	void ExecuteTrigger();
	
	/** 绘制视锥范围的交互物件 */
	void DrawDebugInSightCone(TArray<TWeakObjectPtr<UNeonInteractionComponent>> InSightCones) const;
};