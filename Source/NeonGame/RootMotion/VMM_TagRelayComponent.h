// VMM_TagRelayComponent.h

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "VMM_Types.h"
#include "VMM_TagRelayComponent.generated.h"

class UAbilitySystemComponent;
class UVMM_AnimInstance;
/**
 * 简单的 Tag 转发组件：
 * 监听 SourceASC 上的 Tag 变化，根据 TagMap 把对应的 Tag 加到 TargetASC 上。
 * 例如：hero.sprint -> monster.sprint
 * 强制覆盖LocomotionStatus 让Chooser表能正常进对应的行
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class NEONGAME_API UTagRelayComponent : public UActorComponent
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintPure, Category="Ability System")
	UAbilitySystemComponent* GetOwnerASC() const;

	/** 直接从组件设置 LocomotionStatus（可选是否同步到正在运行的 Locomotion GA） */
	UFUNCTION(BlueprintCallable, Category="VMM|Locomotion")
	void SetLocomotionStatus(ELocomotionStatus InStatus, bool bAlsoUpdateAbility = true);
protected:
	// 保证 AbilitySystemComponent 在 C++ 中初始化
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Ability System")
	TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;

	/** 获取当前角色的 VMM_AnimInstance */
	UVMM_AnimInstance* GetVMMAnimInstance() const;

public:
	UTagRelayComponent();

	/** 源 ASC Tag -> 目标 ASC Tag 映射表 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="TagRelay")
	TMap<FGameplayTag, FGameplayTag> TagMap;

	/** 初始化转发（一般在 BeginPlay 或外部手动调用） */
	UFUNCTION(BlueprintCallable, Category="TagRelay")
	void InitializeRelay(UAbilitySystemComponent* InSourceASC, UAbilitySystemComponent* InTargetASC);

	
	/** 在某个 ASC 上绑定 Tag1→Tag2 的“切换”逻辑（Tag1 被加上时：移除 Tag1，改加 Tag2） */
	UFUNCTION(BlueprintCallable, Category="TagRelay")
	void BindTagSwitchOnASC(
		UAbilitySystemComponent* ASC,
		const TMap<FGameplayTag, FGameplayTag>& TagSwitchMap);
	
	UFUNCTION(BlueprintCallable, Category="TagRelay")
	void PrintLocomotionTags();
	
	UFUNCTION(BlueprintCallable, Category="TagRelay")
	void AddAndEnsureMutualExclusivity(UAbilitySystemComponent* ASC, const FGameplayTag& NewTag);
	
	UFUNCTION(BlueprintCallable, Category="TagRelay")
	void RemoveTagAndChildren(UAbilitySystemComponent* ASC, const FGameplayTag& ParentTag);

	/** 从蓝图触发，强制让 VMM_AnimInstance 重新跑一遍 UpdateLocomotionData */
	UFUNCTION(BlueprintCallable, Category = "VMM|TagRelay")
	bool K2_UpdateVMM_LocomotionData();
protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** 主角/源 ASC */
	UPROPERTY()
	TObjectPtr<UAbilitySystemComponent> SourceASC;

	/** 怪物/目标 ASC */
	UPROPERTY()
	TObjectPtr<UAbilitySystemComponent> TargetASC;

	/** 记录已经注册的 Tag 事件，方便 EndPlay 里注销 */
	// UPROPERTY()
	TMap<FGameplayTag, FDelegateHandle> RegisteredHandles;

	void RegisterAll();
	void UnregisterAll();

	/** 源 ASC 上任意一个被监听的 Tag 计数变化时回调 */
	void OnSourceTagChanged(const FGameplayTag InTag, int32 NewCount);

	/** 防止在回调里改 Tag 导致递归触发 */
	bool bIsSwitchingTags = false;


	
};
