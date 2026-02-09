// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ScrollViewBase.h"
#include "LoopScrollGrid.generated.h"

/**
 * 循环轮播滑动列表
 */
UCLASS()
class ULoopScrollGrid : public UScrollViewBase
{
	GENERATED_UCLASS_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
		FVector2D ItemSize = FVector2D(10, 10);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
		FVector2D Padding;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
		int32 GridItemCount = 2;


	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
		bool bAdaptItemSize;
	
	UFUNCTION()
		void ScrollToItem(int32 Index) override;

	UFUNCTION()
		FVector2D GetItemSize() { return ItemSize; };
	UFUNCTION()
		FVector2D GetPadding() { return Padding; };

	UFUNCTION()
		void AdaptItemSize(float WidgetWidth);

	//是否对齐网格
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Style")
		bool bAlignGrid = false;

	//是否动画对齐网格
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Style")
		bool bAlignAnimation = false;

	UFUNCTION(BlueprintCallable)
		void SetScrollPosition(float Perc);
	
		virtual float GetMaxScroll() override;

	UFUNCTION(BlueprintCallable)
		void SetScrollDistance(float Distance);
protected:
	UFUNCTION()
	FVector2D GetGridContentSize(int32 Count);

	bool UpdateContentSize(int32 Count) override;
	
	int32 GetOneLineCount() const;

	int32 GetBeginIndex(float Offset) override;
	int32 GetEndIndex(float Offset) override;

	void SetItemOffset(int32 Index) override;
	FVector2D GetItemOffset(int32 Index);

	bool PreventScrollOutOfSize(bool bScroll) override;
	UWidget* CreateWidget() override;

	void Tick() override;
	virtual void OnTouchStarted();
	virtual void OnTouchEnded();

	//是否正在对齐网格动画中
	bool m_bGridAnimationIng;
	//是否等待滑动结束
	bool m_bWaitScrollEnd;
	//动画开始位移
	float m_fromScrollOffset;
	//动画结束位移
	float m_toScrollOffset;
	//当前位移
	float m_curScrollOffset;
	//上一帧位移
	float m_preScrollOffset;
};