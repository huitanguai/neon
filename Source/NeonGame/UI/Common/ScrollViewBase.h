// Copyright 1998-2017 Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ScrollBox.h"
#include "Components/Image.h"
#include "Blueprint/UserWidget.h"
#include "Kismet/KismetSystemLibrary.h"
#include "WidgetProxy.h"
#include "ScrollViewBase.generated.h"

/**
 * An arbitrary scrollable collection of widgets.  Great for presenting 10-100 widgets in a list.  Doesn't support virtualization.
 */
UCLASS()
class UScrollViewBase : public UScrollBox
{
	GENERATED_UCLASS_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	bool bDelayLoad = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	bool bDelayRefresh = true;

	// 刷新时延迟显示，传奇列表的功能,需要配合bDelayRefresh一起使用
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	bool bDelayShow = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	bool bReleaseNotify = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	int32 StepRefreshCount = 1;

	//多生成item个数用于循环;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	int MoreNum = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	FName ItemBaseName = NAME_None;
	
#if WITH_EDITORONLY_DATA
	//编辑器预览数量,展示的Item数量,修改此数值后,点击编译才能刷新
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	int32 DesignItemCount = 2;
#endif
	//movetarget动画时，按帧移动，否则按deltaTime移动
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	bool IsFrameMove = true;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	bool IsClosingLoop = false;

	//每个Item播放Anim的间隔
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item|AnimIn")
	float AnimDelayTime = 0.05;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item|AnimIn")
	FString DelayAnimName = "Anim_in";

public:
	//~ Begin UVisual Interface
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
	//~ End UVisual Interface

	UFUNCTION(BlueprintCallable)
	void InitAllItems();
	
	UFUNCTION(BlueprintCallable)
	void ReleaseAllItems();
	
	UFUNCTION(BlueprintCallable)
	void SetItemType(TSubclassOf<UWidget> _ItemType);

	UFUNCTION(BlueprintCallable)
	virtual bool SetItemCount(int32 Count);

	UFUNCTION(BlueprintCallable)
	int GetItemCount();

	UFUNCTION(BlueprintCallable)
	void InsertItem(int32 Index);

	UFUNCTION(BlueprintCallable)
	void RemoveItem(int32 Index);

	// RefreshItem和Lua中的接口重名,改为RefreshScrollItem
	UFUNCTION(BlueprintCallable)
	bool RefreshScrollItem(int32 Index);

	// 获取可视窗口最后一个item Index
	//virtual int32 GetViewPortEndIndex(float Offset);

	UFUNCTION(BlueprintCallable)
	void RefreshItemEndIndex(int32 Index);

	UFUNCTION(BlueprintCallable)
	void RefreshItemIndexChange(int32 StartIndex, int32 EndIndex);

	UFUNCTION(BlueprintCallable)
	void ScrollItemToEndChange();

	UFUNCTION(BlueprintCallable)
	void RefreshAllItems();

	virtual void ScrollToItem(int32 Index) {};

	UFUNCTION(BlueprintCallable)
	void InitItemCount(int32 Count);

	DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnRefreshItem, UWidget*, Item, int32, Index);
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnRefreshItemByStep, UWidget*, Item, int32, Index);
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnItemCreated, UWidget*, Item, int32, Index);
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRefreshItemEndIndex, int32, Index);
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnRefreshItemIndexChange, int32, StartIndex, int32, EndIndex);
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnScrollItemEnd, bool, bScrollEnd);
	DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnMoveEnd);
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnReleaseItem, UWidget*, Item, int32, Index);

	UPROPERTY(BlueprintAssignable)
	FOnRefreshItem OnRefreshItem;

	UPROPERTY(BlueprintAssignable)
	FOnRefreshItemByStep OnRefreshItemByStep;

	UPROPERTY(BlueprintAssignable)
	FOnReleaseItem OnReleaseItem;

	UPROPERTY(BlueprintAssignable)
	FOnItemCreated OnItemCreated;

	UPROPERTY()
	FOnRefreshItemEndIndex OnRefreshItemEndIndex;

	UPROPERTY()
	FOnRefreshItemIndexChange OnRefreshItemIndexChange;

	UPROPERTY()
	FOnMoveEnd OnMoveEnd;

	UPROPERTY()
	FOnScrollItemEnd OnScrollItemEnd;

	UPROPERTY()
	int32 ItemStartIndex;
	UPROPERTY()
	int32 ItemEndIndex;
	// 入场动画相关
	UPROPERTY()
	bool AnimIndexLock = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	bool bThrowScrollItemEndDelegate = false;

	UFUNCTION()
	void AutoSize(bool bAutoSize);

	UFUNCTION()
	void AdaptiveView();

	UFUNCTION(BlueprintCallable)
		int32 GetWidgetIndex(UWidget* Item);

	UFUNCTION(BlueprintCallable)
		UWidget* GetIndexOfWidget(int32 Index);

	UFUNCTION(BlueprintCallable)
		UCanvasPanel* GetCanvasPanel() { return CanvasPanel; }

	UFUNCTION(BlueprintCallable)
		virtual float GetMaxScroll() { return 0; };

	UFUNCTION(BlueprintCallable)
		void CallTick();

protected:
	virtual float GetContentSize(int32 Count) const { return 0; };
	virtual float GetRealContentSize(int32 Count) const { return 0; };
	virtual bool CheckNeedLoop() { return false;};
	virtual float GetMoveTargetOffsetValue(int32 Index){return 0;}
	
	UFUNCTION()
	FVector2D GetViewSize();

	virtual bool UpdateContentSize(int32 Count);

	virtual bool RequireOneWidget(int32 Index);
	void ReleaseItem(int32 Index);

	

	void GetBeginEndIndex(float Offset, int32 &Begin, int32 &End);
	virtual int32 GetBeginIndex(float Offset)  { return 0; }
	virtual int32 GetEndIndex(float Offset)  { return 0; }

	virtual void SetItemOffset(int32 Index) {}
	virtual bool GetIsMutableItemSize() { return false;}

	virtual bool PreventScrollOutOfSize(bool bScroll) { return false; }

	FTimerHandle TimerHandle;

	virtual void Tick();

	virtual void BeginDestroy() override;

	virtual UWidget* CreateWidget();

	UFUNCTION()
	void UserScrolled(float offset);

	// 设置滑动回调函数，用来驱动refreshItem
	UFUNCTION()
	virtual void SetOnUserScrolled();
	
	UFUNCTION()
	void ClearOnUserScrolled();
	
	/** Constructs the widget, and adds it to the tree. */
	template< class T >
	FORCEINLINE T* ConstructWidget(TSubclassOf<UWidget> WidgetType = T::StaticClass(), FName WidgetName = NAME_None)
	{
		EObjectFlags NewObjectFlags = RF_Transactional;
		if (HasAnyFlags(RF_Transient))
		{
			NewObjectFlags |= RF_Transient;
		}

		if (WidgetType)
		{
			if (WidgetType->IsChildOf(UUserWidget::StaticClass()))
			{
				UClass* UserWidgetClass = WidgetType;
				UUserWidget* Widget = UUserWidget::CreateWidgetInstance(*this, UserWidgetClass, WidgetName);
				check(Widget);
				Widget->Initialize();
				return (T*)Widget;
			}
			else
			{
				UWidget* Widget = (UWidget*)NewObject<UWidget>(this, WidgetType, WidgetName, NewObjectFlags);
				return (T*)Widget;
			}
		}
		else
		{
			//UE_LOG(LogGnyxTemp, Log, TEXT("UScrollViewBase::ConstructWidget WidgetType == null."));
			WidgetType = UImage::StaticClass();
			UWidget * Widget = (UWidget*)NewObject<UWidget>(this, WidgetType, WidgetName, NewObjectFlags);
			return (T*)Widget;
		}
	}

	FVector2D ViewSize;

	TMap<int32, WidgetProxy> CurrentItems;

	//int32 ViewPortEndIndex = 0;

	TArray<WidgetProxy> UnusedItems;

	TSet<int32> ItemsToLoad;
	TSet<int32> ItemsToRefreshByStep;

	bool bViewSizeInit;

	int32 ItemCount;

	const int32 INVALID_SCROLL_INDEX = -1;
	int32 ScrollToIndex;

	//移动目标偏移
	float TargetOffset;
	//移动目标Index
	int32 MoveTargetIndex;
	//每帧偏移
	float PerOffset;
	//移动速度
	int32 MoveSpeed;
	// 是否偏移到卷轴末尾
	bool bScrollToEnd = true;
protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	TSubclassOf<UWidget> ItemType = UImage::StaticClass();

	//~ Begin UWidget Interface
	virtual TSharedRef<SWidget> RebuildWidget() override;
	//~ End UWidget Interface

	const FName CanvasPanelBGName = "CanvasPanelBG";
	const FName CanvasPanelName = "CanvasPanelList";

	UPROPERTY(EditAnywhere)
	TObjectPtr<UCanvasPanel> CanvasPanel;

	int32 WidgetIndex;
};
