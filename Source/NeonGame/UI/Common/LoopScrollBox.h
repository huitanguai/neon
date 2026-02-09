
#pragma once

#include "CoreMinimal.h"
#include "ScrollViewBase.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "LoopScrollBox.generated.h"

USTRUCT()
struct FMutableItemSize
{
	GENERATED_BODY()

	UPROPERTY()
		int Index;
	//当前itemsize
	UPROPERTY()
		float Size;

	//前面ItemSize总和
	UPROPERTY()
		float Up2TopSize;
};


/**
 * 循环轮播滑动列表
 */
UCLASS()
class ULoopScrollBox : public UScrollViewBase
{
	GENERATED_UCLASS_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
		float ItemSize = 10.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Item")
		bool IsMutableItemSize = false; //是否可变ItemSize

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
		float Padding = 1.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
		int32 AlwaysLoadItemNum = 0;

#if WITH_EDITORONLY_DATA
	//编辑器预览,点击编译才能刷新
	//UPROPERTY(BlueprintReadWrite, Category = "Item")
	//TArray<int32> DesignMutableItemSize;
#endif

	UFUNCTION()
		void ScrollToItem(int32 Index) override;
	UFUNCTION()
		virtual void ScrollToEndItem(int32 Index);

	// 设置可变的ItemSizes
	UFUNCTION(BlueprintCallable)
		void SetItemSizes(TArray<int32> itemSizes);

	//有过渡动画的ScrollToItem
	UFUNCTION()
		virtual void SetMoveToIndex(int32 Index,int Speed);

	UFUNCTION()
		virtual void ResetMoveToAnim();

	UFUNCTION()
		virtual void SetMoveSpeed(float MoveSpeed);
	
	UFUNCTION()
		void SetInitSize(FVector2D size);

	UFUNCTION(BlueprintCallable)
		void SetTempInitSize(FVector2D InTempInitSize, bool bInUseTempInitSize);

	UFUNCTION(BlueprintCallable)
		void SetViewPortSize(FVector2D size, bool bAutoSize);

	// 设置滚动的位置，使用百分比
	UFUNCTION(BlueprintCallable)
		void SetScrollPosition(float Perc);
	// 设置滚动的位置，使用距离
	UFUNCTION(BlueprintCallable)
		void SetScrollDistance(float Perc);
	UFUNCTION(BlueprintCallable)
		void UpdateAllItemPosition();

		virtual float GetMaxScroll() override;

	UFUNCTION(BlueprintCallable)
		int32 GetBeginIndexExtern();

	UFUNCTION(BlueprintCallable)
		int32 GetEndIndexExtern();

	// 获取可视窗口最后一个item Index
	//virtual int32 GetViewPortEndIndex(float offset) override;
	//int32 GetMutableViewPortIndex(float Offset, bool BeginOrEnd) const;

	// 检查指定的index的item是否在视野内
	UFUNCTION(BlueprintCallable)
		bool CheckItemInViewPort(int32 Index);
		
	virtual bool SetItemCount(int32 Count) override;
	
	UFUNCTION(BlueprintCallable)
		bool UpdateScrollSize(int32 Count);
	
	UFUNCTION(BlueprintCallable)
		bool GetTouchPanningCapture();

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
		bool IsDebugLog = false;	

	

protected:
	float GetContentSize(int32 Count) const override;
	float GetRealContentSize(int32 Count) const override;
	bool CheckNeedLoop() override;
	float GetMoveTargetOffsetValue(int32 Index) override;

	int32 GetBeginIndex(float Offset) override;
	int32 GetEndIndex(float Offset) override;

	void SetItemOffset(int32 Index) override;
	float GetItemOffset(int32 Index);

	bool GetIsMutableItemSize() override;

	FVector2D TempInitSize;
	bool bUseTempInitSize = false;

	TSharedRef<SWidget> RebuildWidget() override;


	int32 GetMutableIndex(float Offset, bool BeginOrEnd) const;
	TArray<FMutableItemSize> MutableItemSizes;
	float MutableTotaleSize = 0;
	float MutableMaxItemSize = 0;//最大的itemSize
};

