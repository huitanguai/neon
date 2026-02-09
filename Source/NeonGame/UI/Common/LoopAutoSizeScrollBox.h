#pragma once

#include "CoreMinimal.h"
#include "LoopScrollBox.h"
#include "LoopAutoSizeScrollBox.generated.h"

/**
 * 
 */
UCLASS()
class ULoopAutoSizeScrollBox : public ULoopScrollBox
{
	GENERATED_UCLASS_BODY()
	public:
		//UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
		bool IsItemAutoWrap = false;
		void UpdateAllItemPosition();
		/* 重新计算交互的Item,会以该Index的Item为锚点进行offset更新
		 * bIgnoreFlag = true，不以Index为flag
		 */
		UFUNCTION(BlueprintCallable)
		void ReCacheCalculateItem(int32 Index, bool bIgnoreFlag = false);
		/* 设置Index的Item为锚点*/
		UFUNCTION(BlueprintCallable)
		void SetScrollFlag(int32 Index);

		virtual void ScrollToItem(int32 Index) override;

		virtual void ScrollToEndItem(int32 Index) override;

		virtual void SetMoveToIndex(int32 Index,int Speed) override;

		//用户主动滑动
		UFUNCTION(BlueprintCallable)
		void OnlyUserScrolled(float offset);

		virtual bool SetItemCount(int32 Count) override;
	
	protected:
		virtual void SetOnUserScrolled();
		virtual bool RequireOneWidget(int32 Index) override;
		virtual void Tick() override;
		bool CalculateItemSize(UWidget* item, int32 Index);
		void RefreshItemSize();
		void CacheCalculateItem(int32 Index);
		
		void SetLastContentSize();
		void ReCalculateOffset(bool IsForce = false);
		void GetCurScrollIndex();
	
		TMap<int32, float> CalItemSizes;
		TSet<int32> ItemsToCalculates;
		TSet<int32> ItemsNextFrameToCalculates;
		float LastContentsize = 0;

		bool bCallScrollFlag = false;
		int32 ScrollIndexFlag = -1;
		//new - old, >= 0 scroll to bot, < 0 scroll to top 
		float ScrollOrientation = 0;
		//use for calculate new offset after setitemcount
		float ScrollChange = 0;

		//ScrollToEndItem 专用
		bool bCallScrollEndFlag = false;

		virtual TSharedRef<SWidget> RebuildWidget() override;
		//broadcastItem
		TSet<int32> BroadCastingIndex;
};
