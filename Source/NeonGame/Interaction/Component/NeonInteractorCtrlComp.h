#pragma once

#include "CoreMinimal.h"
#include "Components/ControllerComponent.h"
#include "Interaction/Common/NeonInteractionTypes.h"
#include "Interaction/Common//NeonInteractorInterface.h"
#include "NeonInteractorCtrlComp.generated.h"


class UNeonInteractionComponent;
class UNeonInteractionManager;


/** 玩家控制器交互逻辑, 仅挂载于PlayerController, 用于逻辑分离 */
UCLASS(Blueprintable, meta=(BlueprintSpawnableComponent))
class NEONGAME_API UNeonInteractorCtrlComp : public UControllerComponent, public INeonInteractorInterface
{
	GENERATED_BODY()

public:
	UNeonInteractorCtrlComp(const FObjectInitializer& ObjectInitializer);
	
	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
	                           FActorComponentTickFunction* ThisTickFunction) override;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	
	// Returns the UNeonInteractorCtrlComp if one exists on the Controller.
	UFUNCTION(BlueprintPure, Category="InteractorCtrl")
	static UNeonInteractorCtrlComp* FindInteractorCtrlComp(const AController* Controller) { return (Controller ? Controller->FindComponentByClass<UNeonInteractorCtrlComp>() : nullptr); }
	
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	
#pragma region Interaction
private:
	// 当前交互组件
	UPROPERTY()
	TObjectPtr<UNeonInteractionComponent> CurrInteractionComp;
	
	// 在玩家交互范围内的交互组件
	UPROPERTY()
	TSet<TObjectPtr<UNeonInteractionComponent>> CachedInteractionComps;
	
	// 是否启用交互
	UPROPERTY(EditDefaultsOnly, Category="Config")
	bool bEnableInteractions = false;
	
	// 交互组件查询参数
	UPROPERTY(EditDefaultsOnly, Category="Config")
	FNeonInteractorQueryParams InteractionQueryParams;
	
public:
	// INeonInteractorInterface
	virtual APlayerController* GetInteractingController() override;
	virtual APawn* GetInteractingPawn() override;
	virtual int64 GetInteractingUID() override;
	virtual bool IsInteracting() const override;
	virtual bool IsInteractingWith(UNeonInteractionComponent* Component) const override;
	virtual void UpdateInteractionInfo(float DeltaTime) override;
	
	/** 开始交互入口函数 */
	virtual void TryToActivateInteract(UNeonInteractionComponent* InInteractionComp, int InteractionId, UObject* CustomParameter) override;
	
	/** 结束交互入口函数 */
	virtual void TryToDeactivateInteract(UNeonInteractionComponent* InInteractionComp, UObject* CustomParameter) override;
	
	/** 终止交互,在本地主控端执行 Call Abort in Local Controller */
	virtual void AbortInteractLocally(UNeonInteractionComponent* InInteractionComp) override;
	
	/** 终止交互 */	
	virtual void AbortInteraction(UNeonInteractionComponent* InInteractionComp) override;
	// ~INeonInteractorInterface
	
	/** 获取当前正在交互组件 */
	TObjectPtr<UNeonInteractionComponent> GetCurrInteractionComp() const { return CurrInteractionComp; }
	
	/** 获取区域的交互物件 */
	TSet<TObjectPtr<UNeonInteractionComponent>> GetOverlappingInteractionComps() { return CachedInteractionComps; }
	
	/** 交互管理器相关 */
	void RegisterInteraction();
	void UnRegisterInteraction();
	
	/** 激活交互 */
	UFUNCTION(BlueprintCallable)
	void ActivateInteraction(UNeonInteractionComponent* InteractionComponent, int InteractionId, UObject* CustomParameter);

	/** 停用交互 */
	UFUNCTION(BlueprintCallable)
	void DeactivateInteraction(UNeonInteractionComponent* InteractionComponent, UObject* CustomParameter);
	
	/** 刷新交互缓存 */
	void UpdateInteractionCache(TSet<UNeonInteractionComponent*>& OutInteractions);
	
private:
	/** Client to Server, Call Abort */
	UFUNCTION(Server, Reliable)
	void C2SAbortInteract(UNeonInteractionComponent* InInteractionComp);

protected:
	UPROPERTY()
	TObjectPtr<UNeonInteractionManager> InteractionManager = nullptr;
	
	float QueryTime = 0;
	bool bRegisteredToInteractionManager = false;
#pragma endregion Interaction
};