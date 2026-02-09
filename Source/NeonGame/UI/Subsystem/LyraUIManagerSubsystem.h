// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "GameplayTagContainer.h"
#include "Containers/Ticker.h"
#include "GameUIManagerSubsystem.h"
#include "UnrealClient.h"

#include "Blueprint/UserWidgetPool.h"
#include "LyraUIManagerSubsystem.generated.h"

class FSubsystemCollectionBase;
class UObject;
class UUserWidget;
class UPanelWidget;
class UCommonActivatableWidget;
class UPrimaryGameLayout;
struct FGameplayTag;
struct FNeonCommonUIData;

USTRUCT(BlueprintType)
struct FNeonUIStateInfo
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	FGameplayTag StateTag;

	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<UUserWidget> Widget;
	
};


USTRUCT(BlueprintType)
struct FPointerEventParam
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	FPointerEvent PointerEvent;
};

USTRUCT(BlueprintType)
struct FOnViewportResizedParam
{
	GENERATED_BODY()
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnViewportResizedDelegate);

UCLASS()
class ULyraUIManagerSubsystem : public UGameUIManagerSubsystem
{
	GENERATED_BODY()

public:

	ULyraUIManagerSubsystem();

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	static ULyraUIManagerSubsystem* Get(const UObject* WorldContextObject);

private:
	bool Tick(float DeltaTime);
	void SyncRootLayoutVisibilityToShowHUD();
	
	FTSTicker::FDelegateHandle TickHandle;

	FDelegateHandle viewportResizeDelegateHandle;

	void ResizedOnEnable();

	void ResizedOnDisable();

	void OnViewportResized(FViewport* viewport, uint32);

	void OnApplicationMousePreInputButtonDown(const FPointerEvent& PointerEvent);

	void OnApplicationMousePreInputButtonUp(const FPointerEvent& PointerEvent);

	void OnApplicationMousePreInputButtonMove(const FPointerEvent& PointerEvent);

public:
	UPROPERTY(BlueprintReadWrite)
	FOnViewportResizedDelegate OnViewportResizedDelegate;

	//加载完后
	UFUNCTION(BlueprintNativeEvent)
	void OnExperienceLoaded();

	//后续删掉
	UFUNCTION(BlueprintNativeEvent)
	void OnMainHudAddedToList();

	//创建widget容器层
	UFUNCTION(BlueprintCallable)
	bool CreateLayer(const FGameplayTag& LayerID, int32 ZOrder);

	//创建widget容器层然后放入CommonActivatableWidget
	UFUNCTION(BlueprintCallable)
	bool CreateLayerAndPushWidget(const FName& ConfigName);

	//在某一UI层压入新UI并激活新UI(UI要继承于CommonActivatableWidget)
	UFUNCTION(BlueprintCallable)
	UCommonActivatableWidget* PushContentToLayer(const FName& ConfigName);

	//获得某层级正在激活的CommonActivatableWidget
	UFUNCTION(BlueprintCallable)
	UCommonActivatableWidget* GetActivatableWidgetFormLayer(const FGameplayTag& LayerID);

	//在某一UI层压入新UI并激活新UI(UI要继承于CommonActivatableWidget)
	UFUNCTION(BlueprintCallable)
	void PushContentToLayerAsync(const FName& ConfigName);

	//在某一UI层弹出新UI并激活新UI(UI要继承于CommonActivatableWidget)
	UFUNCTION(BlueprintCallable)
	void PopContentFromLayer(const FName& ConfigName);

	//在某一UI层当前激活的Widget里动态创建子Widget
	UFUNCTION(BlueprintCallable)
	UUserWidget* ShowWidget(const FName& ConfigName);

	//在某一UI层当前激活的Widget里动态创建子Widget
	UFUNCTION(BlueprintCallable)
	void ShowWidgetAsync(const FName& ConfigName);

	void HandleNeonCommonUIDataLoaded(const FName& ConfigName, const FNeonCommonUIData* CommonUIData);

	//通过配置获得Widget
	UFUNCTION(BlueprintCallable)
	UUserWidget* GetWidget(const FName& ConfigName);

	UFUNCTION(BlueprintCallable)
	UCommonActivatableWidget* GetActivatableWidget(const FName& ConfigName);

	//在某一UI层当前激活的Widget里移除子Widget
	UFUNCTION(BlueprintCallable)
	void HideWidget(const FName& ConfigName, bool bRemoveToPool = false);

	//把创建的Widget挂载到对应的PanelWidget上
	bool AddViewToContain(UUserWidget* UserWidget, const FNeonCommonUIData* CommonUIData);

	///找到最高的可挂载子Widget的Widget
	UPanelWidget* FindHighestPanelWidget(UCommonActivatableWidget * ActivatableWidget);

	// 移除栈上的Widget
	void RemoveContentFromLayer(UCommonActivatableWidget * ActivatableWidget);


	UFUNCTION(BlueprintCallable)
	void OnGameOver();

	UPrimaryGameLayout* GetCurNeonRootLayout();

	const FNeonCommonUIData* GetCommonUIData(const FName& ConfigName);
private:
	// 拖进激活的当前栈顶Widget的子Widget
	UPROPERTY()
	TMap<FName, TObjectPtr<UUserWidget>> CommonUIWidgetsMap;

	// 当前栈顶Widget
	UPROPERTY()
	TMap<FName, TObjectPtr<UCommonActivatableWidget>> CommonActivatableWidgetsMap;

	//UI对象池
	UPROPERTY()
	FUserWidgetPool CommonUIWidgetsPool;

	// 资源缓存
	UPROPERTY()
	TMap <FName, TSubclassOf<UUserWidget>> WidgetAssetCache;
	
};
