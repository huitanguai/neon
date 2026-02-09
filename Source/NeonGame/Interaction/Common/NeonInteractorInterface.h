#pragma once

#include "UObject/Interface.h"
#include "NeonInteractorInterface.generated.h"


class UNeonInteractionComponent;

UINTERFACE(Meta=(CannotImplementInterfaceInBlueprint="true"))
class NEONGAME_API UNeonInteractorInterface : public UInterface
{
	GENERATED_UINTERFACE_BODY()
};

/** 交互者接口类, 由玩家继承, 交互发起者 */
class NEONGAME_API INeonInteractorInterface : public IInterface
{
	GENERATED_IINTERFACE_BODY()

public:
	UFUNCTION(BlueprintCallable)
	virtual void FinishInteraction(bool bDeactive) PURE_VIRTUAL(INeonInteractorInterface::FinishInteraction, );

	/** 终止交互 */
	UFUNCTION(BlueprintCallable)
	virtual void AbortInteraction(UNeonInteractionComponent* Component) PURE_VIRTUAL(INeonInteractorInterface::AbortInteraction, );

	/** 获取交互者Controller对象 */
	virtual APlayerController* GetInteractingController() PURE_VIRTUAL(INeonInteractorInterface::GetInteractingController, return nullptr; );
	
	/** 获取交互者Pawn对象 */
	UFUNCTION(BlueprintCallable)
	virtual APawn* GetInteractingPawn() PURE_VIRTUAL(INeonInteractorInterface::GetInteractingPawn, return nullptr; );
	
	/** 获取交互者UID */
	UFUNCTION(BlueprintCallable)
	virtual int64 GetInteractingUID() PURE_VIRTUAL(INeonInteractorInterface::GetInteractingUID, return -1; );
	
	/** 尝试激活交互 */
	UFUNCTION(BlueprintCallable)
	virtual void TryToActivateInteract(UNeonInteractionComponent* Component, int InteractionId, UObject* CustomParameter) PURE_VIRTUAL(INeonInteractorInterface::TryToActivateInteract, );
	
	/** 尝试退出交互 */
	UFUNCTION(BlueprintCallable)
	virtual void TryToDeactivateInteract(UNeonInteractionComponent* Component, UObject* CustomParameter) PURE_VIRTUAL(INeonInteractorInterface::TryToDeactivateInteract, );

	/** 终止交互 */
	UFUNCTION(BlueprintCallable)
	virtual void AbortInteractLocally(UNeonInteractionComponent* InInteractionComp) PURE_VIRTUAL(INeonInteractorInterface::AbortInteractLocally, );
	
	/** 是否正与指定的组件进行交互 */
	UFUNCTION(BlueprintCallable)
	virtual bool IsInteractingWith(UNeonInteractionComponent* Component) const PURE_VIRTUAL(INeonInteractorInterface::IsInteractingWith, return false; );

	/** 交互者是否处于交互状态 */
	UFUNCTION(BlueprintCallable)
	virtual bool IsInteracting() const PURE_VIRTUAL(INeonInteractorInterface::IsInteracting, return false; );
	
	/** 刷新交互数据 */
	UFUNCTION(BlueprintCallable)
	virtual void UpdateInteractionInfo(float DeltaTime) PURE_VIRTUAL(INeonInteractorInterface::UpdateInteractionInfo, );
};