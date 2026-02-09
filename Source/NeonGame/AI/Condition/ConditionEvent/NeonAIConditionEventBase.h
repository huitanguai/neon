// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AI/Condition/NeonAIConditionTypes.h"
#include "UObject/Object.h"
#include "NeonAIConditionEventBase.generated.h"

class UNeonAIConditionEventBase;

USTRUCT(BlueprintType)
struct FNeonAIConditionEventSucceedInfo
{
	GENERATED_BODY()

	FNeonAIConditionEventSucceedInfo() = default;
	FNeonAIConditionEventSucceedInfo(const UNeonAIConditionEventBase* InConditionEvent) : ConditionEvent(InConditionEvent)
	{
		
	}
	
	/** 成功的条件事件的实例 */
	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<const UNeonAIConditionEventBase> ConditionEvent;
};

DECLARE_DYNAMIC_DELEGATE_OneParam(FOnNeonAIConditionEventSucceed, FNeonAIConditionEventSucceedInfo, EventInfo);

/**
 * 
 */
UCLASS(DefaultToInstanced, Blueprintable, EditInlineNew, Abstract)
class NEONGAME_API UNeonAIConditionEventBase : public UObject
{
	GENERATED_BODY()

public:
	UNeonAIConditionEventBase(const FObjectInitializer& ObjectInitializer);

	virtual UWorld* GetWorld() const override;

	/** 创建AI条件事件实例 */
	UFUNCTION(BlueprintCallable)
	static UNeonAIConditionEventBase* CreateAIConditionEvent(
		AActor* InOwner,
		UNeonAIConditionEventBase* Template,
		const FOnNeonAIConditionEventSucceed& BindEventSucceed);

	/** 移除AI条件事件实例（回收对象） */
	UFUNCTION(BlueprintCallable)
	static void RemoveAIConditionEvent(UNeonAIConditionEventBase* Instance);
	
	/** 处理初始化逻辑 */
	virtual void Initialize(AActor* InOwner);
	/** 处理初始化逻辑 */
	UFUNCTION(BlueprintImplementableEvent, DisplayName = "OnInitialize")
	void K2_OnInitialize(AActor* InOwner);

	/** 处理销毁初始化逻辑 */
	virtual void Deinitialize();
	/** 处理销毁初始化逻辑 */
	UFUNCTION(BlueprintImplementableEvent, DisplayName = "OnDeinitialize")
	void K2_OnDeinitialize();

	/** 尝试处理条件事件的成功 */
	UFUNCTION(BlueprintCallable)
	virtual void TryHandleEventSucceed();
	/** 当尝试处理条件事件的成功 */
	UFUNCTION(BlueprintImplementableEvent, DisplayName = "OnTryHandleEventSucceed")
	void K2_OnTryHandleEventSucceed();

	/** 执行事件成功 */
	UFUNCTION(BlueprintCallable)
	virtual void EventSucceed();
	/** 当条件事件成功了 */
	UFUNCTION(BlueprintImplementableEvent, DisplayName = "OnEventSucceed")
	void K2_OnEventSucceed();

	UFUNCTION(BlueprintCallable)
	void StartTick();

	UFUNCTION(BlueprintCallable)
	void EndTick();
	
	void ExecuteTick();
	virtual void Tick(float DeltaTime);
	UFUNCTION(BlueprintImplementableEvent, DisplayName = "OnTick")
	void K2_OnTick(float DeltaTime);

protected:
	/** 触发事件后的验证条件 */
	UPROPERTY(EditAnywhere, Category = "Config")
	FNeonAIConditionQueryDefinition Condition;

	/** 启用Tick事件 */
	UPROPERTY(BlueprintReadWrite, Category = "Config")
	bool bEnableTick;

	/** Tick的频率如果为0则为默认帧率频率 */
	UPROPERTY(BlueprintReadWrite, Category = "Config")
	float TickRate;
	
	/** 事件的拥有Actor */
	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<AActor> OwnerActor;

	/** 事件成功回调 */
	FOnNeonAIConditionEventSucceed OnEventSucceed;

	/** tick的定时器句柄 */
	FTimerHandle Tick_TimerHandle;
private:
	uint8 bHasK2_OnInitialize : 1;
	uint8 bHasK2_OnDeinitialize : 1;
	uint8 bHasK2_OnTick : 1;
	uint8 bHasK2_OnTryHandleEventSucceed : 1;
	uint8 bHasK2_OnEventSucceed : 1;
};
