
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/Common/NeonInteractableInterface.h"
#include "Task/NeonTaskItemActorBase.h"
#include "NeonInteractableTaskDevice.generated.h"


class UNeonInteractionComponent;
class INeonInteractorInterface;
class UBillboardComponent;

/** 任务交互设备基类 */
UCLASS(Blueprintable, BlueprintType)
class NEONGAME_API ANeonInteractableTaskDevice : public ANeonTaskItemActorBase, public INeonInteractableInterface
{
	GENERATED_BODY()

public:
	ANeonInteractableTaskDevice();
	
	virtual void BeginPlay() override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	
	virtual void Tick(float DeltaTime) override;
	
protected:
	// 交互组件: 负责交互行为的触发、执行
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UNeonInteractionComponent> InteractionComp;
	
	// 交互者, Todo: 后续这里可能需要改成数组, 即交互设备支持多个玩家操作
	UPROPERTY(BlueprintReadWrite)
	TScriptInterface<INeonInteractorInterface> CurrInteractor;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Config")
	bool bEnableDebug = false;
public:
	// INeonInteractableInterface
	virtual void OnInteractStart(const TScriptInterface<INeonInteractorInterface>& Interactor) override;
	virtual void OnInteractEnd(const TScriptInterface<INeonInteractorInterface>& Interactor) override;
	virtual bool CanStartInteracting(const TScriptInterface<INeonInteractorInterface>& Interactor) override;
	virtual FTransform GetInteractEntry() const override;
	
	/** 请求中止交互, 由主控客户端调用 */
	UFUNCTION(BlueprintCallable)
	virtual void TryToEndInteract() override;
	// ~INeonInteractableInterface
	
	/** 权威端 与 当前正在交互的玩家主控端 执行 */
	UFUNCTION(BlueprintNativeEvent, DisplayName="OnInteractStart")
	void K2_OnInteractStart(int64 PlayerUID);
	
	/** 权威端 与 当前正在交互的玩家主控端 执行 */
	UFUNCTION(BlueprintNativeEvent, DisplayName="OnInteractEnd")
	void K2_OnInteractEnd(int64 PlayerUID);
	
	/** 能否开始交互, 由AS实现具体逻辑 */
	UFUNCTION(BlueprintNativeEvent, DisplayName="CanStartInteracting")
	bool K2_CanStartInteracting(int64 PlayerUID);
	
	/** 获取交互接入位置, 默认是Actor位置 */
	UFUNCTION(BlueprintNativeEvent, DisplayName="GetInteractEntry")
	FTransform K2_GetInteractEntry() const;
	
private:
	FTimerHandle StartTimerHandle;
	void HandleAbortTaskDevice();
};