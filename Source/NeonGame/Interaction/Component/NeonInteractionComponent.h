// Fill out your copyright notice in the Description page of Project Settings.
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/ActorComponent.h"
#include "Interaction/NeonInteractDeviceBase.h"
#include "Interaction/Common/NeonInteractionTypes.h"
#include "NeonInteractionComponent.generated.h"


class INeonInteractorInterface;
class UNeonInteractionManager;
class UBillboardComponent;


/** 交互组件, 挂载在可交互物件之上, 例如交互设备 */
UCLASS(Blueprintable)
class NEONGAME_API UNeonInteractionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UNeonInteractionComponent();

	/** UActorComponent */
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	/** ~UActorComponent */
	
#pragma region Old Interaction
public:
	UFUNCTION(Server, Reliable)
	void StartInteract(ANeonInteractDeviceBase* InDevice);

	UFUNCTION(Server, Reliable)
	void EndInteract(ANeonInteractDeviceBase* InDevice);

	UFUNCTION(BlueprintCallable)
	ANeonInteractDeviceBase* GetCurrentInteractDevice();
	
	UFUNCTION(BlueprintCallable,Server,Reliable,Category="InteractionDevice|UI")
	void Server_SendUIStateMessage(ANeonInteractDeviceBase* InteractDevice,const FName& Message);

	UFUNCTION(NetMulticast,Reliable,Category="InteractionDevice|UI")
	void Multicast_SendUIStateMessage(ANeonInteractDeviceBase* InteractDevice,const FName& Message);
	
protected:
	UPROPERTY(Replicated)
	TObjectPtr<ANeonInteractDeviceBase> CurrentInteractDevice;
#pragma endregion Old Interaction 
	
#pragma region New Interaction
private:
	UPROPERTY(transient)
	TScriptInterface<INeonInteractorInterface> CurrentInteractor;
	
	UPROPERTY()
	TObjectPtr<UNeonInteractionManager> InteractionManager = nullptr;

protected:
	// 交互基本配置
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Config")
	FNeonInteractionConfig NeonInteractionConfig;
	
public:
	// 注册交互组件到管理器
	void RegisterInteraction();
	
	// 解注册
	void UnRegisterInteraction();
	
	/** 尝试锁定交互 */
	virtual bool TryToLockInteraction(const TScriptInterface<INeonInteractorInterface>& Interactor, bool bActive);
	
	/** 尝试释放交互 */
	bool TryToReleaseInteraction(const TScriptInterface<INeonInteractorInterface>& Interactor);
	
	/** 能否进行交互 */
	UFUNCTION(BlueprintNativeEvent, DisplayName="CanInteractWith")
	bool K2_CanInteractWith(const TScriptInterface<INeonInteractorInterface>& Interactor, bool bActive) const;	
	virtual bool CanInteractWith(const TScriptInterface<INeonInteractorInterface>& Interactor, bool bActive) const;

	/** 判定是否正在交互流程中 */
	UFUNCTION(BlueprintNativeEvent, DisplayName="HandleInteractionInput")
	bool K2_HandleInteractionInput();
	virtual bool HandleInteractionInput();
	
	/** 获取交互配置 */
	FNeonInteractionConfig GetInteractionConfig() const { return NeonInteractionConfig; }
	
	/** 获取Owner交互点位置 */
	FVector GetOwnerInteractLocation() const;
	
	/** 获取交互接入点 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	bool GetInteractEntry(const TScriptInterface<INeonInteractorInterface>& Interactor, FTransform& EntryPoint);
	
	/** 交互激活与结束 */
	virtual void OnInteractionActivate(const TScriptInterface<INeonInteractorInterface>& Interactor, int InteractionId, UObject* CustomParameter);
	virtual void OnInteractionDeactivate(const TScriptInterface<INeonInteractorInterface>& Interactor, UObject* CustomParameter);
	
private:
	/** 上报交互状态 */
	void ReportInteractStata(bool bActive) const;
#pragma endregion New Interaction 
};