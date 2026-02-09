#pragma once

#include "UObject/Interface.h"
#include "NeonInteractableInterface.generated.h"


class UNeonInteractionComponent;
class INeonInteractorInterface;


UINTERFACE(Meta=(CannotImplementInterfaceInBlueprint="true"))
class NEONGAME_API UNeonInteractableInterface : public UInterface
{
	GENERATED_UINTERFACE_BODY()
};

/** 可交互物接口类, 由交互物件继承, 交互接收者 */
class NEONGAME_API INeonInteractableInterface : public IInterface
{
	GENERATED_IINTERFACE_BODY()

public:
	/** 交互操作开始时, 服务器与主控客户端执行 */
	UFUNCTION(BlueprintCallable)
	virtual void OnInteractStart(const TScriptInterface<INeonInteractorInterface>& Interactor) PURE_VIRTUAL(INeonInteractableInterface::OnInteractStart, );

	/** 交互操作结束时, 服务器与主控客户端执行 */
	UFUNCTION(BlueprintCallable)
	virtual void OnInteractEnd(const TScriptInterface<INeonInteractorInterface>& Interactor) PURE_VIRTUAL(INeonInteractableInterface::OnInteractEnd, );
	
	/** 能否开始交互操作 */
	UFUNCTION(BlueprintCallable)
	virtual bool CanStartInteracting(const TScriptInterface<INeonInteractorInterface>& Interactor) PURE_VIRTUAL(INeonInteractableInterface::CanStartInteracting, return false;);
	
	/** 请求中止交互, 由主控客户端调用 */
	virtual void TryToEndInteract() PURE_VIRTUAL(INeonInteractableInterface::TryToEndInteract, );
	
	/** 获取交互接入点位置 */
	virtual FTransform GetInteractEntry() const PURE_VIRTUAL(INeonInteractableInterface::GetInteractEntry, return FTransform::Identity;);
};