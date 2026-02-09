#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "NeonInteractionTypes.h"
#include "Templates/UniquePtr.h"
#include "NeonInteractionHashGrid.h"
#include "Interaction/Component/NeonInteractionComponent.h"
#include "NeonInteractionManager.generated.h"


class UNeonInteractionComponent;
class INeonInteractorInterface;

namespace UE::Neon::InteractionManager
{
	static TAutoConsoleVariable<bool> CVar_EnableDebug(
		TEXT("NeonInteraction.EnableDebug"), 
		false, 
		TEXT("1 to enable draw debug"),
		ECVF_Scalability | ECVF_RenderThreadSafe
	);
}

/** 交互物件管理器 */
UCLASS()
class NEONGAME_API UNeonInteractionManager : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Tick(float DeltaTime) override;
	// UTickableWorldSubsystem必须实现的虚函数, 否则会报错
	virtual TStatId GetStatId() const override;
	 
	static UNeonInteractionManager* Get(const UObject* WorldContextObject);

	/** Implement this for initialization of instances of the system */
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** Implement this for deinitialization of instances of the system */
	virtual void Deinitialize() override;
	
	/** 交互物件相关 */
	virtual void RegisterInteractionComp(UNeonInteractionComponent* InteractionComp);
	virtual void UnRegisterInteractionComp(UNeonInteractionComponent* InteractionComp);
	
	/** 交互者(玩家)相关 */
	void RegisterInteractor(const TScriptInterface<INeonInteractorInterface>& QuerySource);
	void UnRegisterInteractor(const TScriptInterface<INeonInteractorInterface>& QuerySource);
	
	/** 获取范围内的交互物件 */
	template <typename ContainerType>
	bool GetAvailableInteractions(const FNeonInteractorQueryParams& Params, ContainerType& OutInteractions, bool CheckCanInteract=true);

	void AddToMovingList(UNeonInteractionComponent* InteractionComp);
	
	/** 目标正在交互中 */
	void OnTargetInteracting(const UNeonInteractionComponent* InteractionComp, bool bActive) const;
	
protected:
	// 交互物件 空间查询网格
	TUniquePtr<FNeonInteractionHashGrid> SpatialQueryGrid;
	
	// 等待刷新的交互组件
	UPROPERTY()
	TSet<TObjectPtr<UNeonInteractionComponent>> PendingUpdates;
	
	// 交互物件管理网格的 查询发起方or交互发起方 
	UPROPERTY()
	TSet<TWeakObjectPtr<UObject>> QuerySources;
};