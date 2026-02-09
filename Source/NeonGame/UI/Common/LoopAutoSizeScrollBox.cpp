#include "LoopAutoSizeScrollBox.h"

#include "Misc/AssetRegistryInterface.h"
//#include "AClient.h"
//#include "UnrealClient.h"
#include "Components/CanvasPanel.h"
#include "Blueprint/UserWidget.h"
#include "Components/CanvasPanelSlot.h"
#include "Math/UnrealMathUtility.h"
#include <algorithm>
#include "Components/SizeBoxSlot.h"
#include "Tools/NeonLogSetting.h"

ULoopAutoSizeScrollBox::ULoopAutoSizeScrollBox(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

void ULoopAutoSizeScrollBox::Tick()
{
	if (bViewSizeInit)
	{
		if (ItemsToCalculates.Num() > 0)
		{
			SetLastContentSize();
			TSet<int32> successList;
			//计算上一帧的需要计算的item
			for (int32 Index : ItemsToCalculates)
			{
				WidgetProxy* Proxy = CurrentItems.Find(Index);
				if (Proxy != nullptr)
				{
					bool isSuc = CalculateItemSize(Proxy->GetWidget(), Index);
					if (isSuc)
					{
						successList.Add(Index);
						
						//test
						// ItemsToCalculates.Remove(Index);
						// UpdateContentSize(ItemCount);
						// UpdateAllItemPosition();
						// ReCalculateOffset(true);
						// break;
					}
				}
			}
			if (successList.Num() > 0)
			{
				for (int32 Index : successList)
				{
					ItemsToCalculates.Remove(Index);
				}
				//处理content变小造成的回弹
				UpdateContentSize(ItemCount);
				UpdateAllItemPosition();
				ReCalculateOffset(true);
			}
		}
	}
	
	if (!bViewSizeInit)
	{
		FVector2D CurrentSize = GetViewSize();
		if (!CurrentSize.IsZero())
		{
			bViewSizeInit = true;
			ViewSize = CurrentSize;

			int Count = ItemCount;
			//ItemCount = 0;
			
			SetScrollOffset(0.0f);
			UpdateContentSize(Count);

			if (ScrollToIndex != INVALID_SCROLL_INDEX)
			{
				ScrollToItem(ScrollToIndex);
			}else if (bCallScrollEndFlag)
			{
				ScrollToEndItem(ScrollIndexFlag);
			}

			SetItemCount(Count);

			if (ScrollToIndex != INVALID_SCROLL_INDEX)
			{
				bCallScrollFlag = false;
				ScrollIndexFlag = INVALID_SCROLL_INDEX;
				ScrollChange = 0;
			}
		}
	}
	else
	{
		FVector2D lastViewSize = ViewSize;
		FVector2D CurrentSize = GetViewSize();
		if (CurrentSize != lastViewSize)
		{
			//ViewSize变化，重新定位一次enditem
			if (bCallScrollEndFlag)
			{
				ScrollToEndItem(ScrollIndexFlag);
			}
			ReCalculateOffset();
		}
		if (TargetOffset > -1 )
		{
			float CurrentScrollOffset = GetScrollOffset();
			if (PerOffset == 0 )
			{
				PerOffset = (TargetOffset - CurrentScrollOffset) / 60 * MoveSpeed;
			}
			float TempOffset = PerOffset + CurrentScrollOffset;
			if (PerOffset > 0)
			{
				TempOffset = FMath::Min(TempOffset, TargetOffset);
			}
			else if (PerOffset < 0)
			{
				TempOffset = FMath::Max(TempOffset, TargetOffset);
			}
			else
			{
				// 当两次值一样的之后，下次不在进入
				TargetOffset = -1;
				MoveTargetIndex = -1;
			}
			SetScrollOffset(TempOffset);
			UserScrolled(TempOffset);
			if (PerOffset > 0 && TempOffset >= TargetOffset)
			{
				TargetOffset = -1;
				MoveTargetIndex = -1;
				PerOffset = 0;
				//移动完回调
				OnMoveEnd.Broadcast();
			}
			else if (PerOffset < 0 && TempOffset <= TargetOffset)
			{
				TargetOffset = -1;
				MoveTargetIndex = -1;
				PerOffset = 0;
				//移动完回调
				OnMoveEnd.Broadcast();
			}
		}
	}


	bool IsLoadFrame = false;
	
	if (ItemsToLoad.Num() > 1)
	{
		ItemsToLoad.Sort([](int32 idx1, int32 idx2)
		{
			return idx1 < idx2;
		});
		IsLoadFrame = true;
	}
	for (int32 Index : ItemsToLoad)
	{
		UWidget* Widget = CreateWidget();

		WidgetProxy* Proxy = CurrentItems.Find(Index);
		check(Proxy != nullptr);
		Proxy->SetWidget(Widget);
		Proxy->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		
		SetItemOffset(Index);

		OnItemCreated.Broadcast(Widget, Index);

		if (bDelayRefresh) {
			OnRefreshItemByStep.Broadcast(Widget, Index);
		}
		else {
			OnRefreshItem.Broadcast(Widget, Index);
		}
		SetLastContentSize();
		CacheCalculateItem(Index);
		ReCalculateOffset();
		
		ItemsToLoad.Remove(Index);
		break;
	}

	if (bDelayRefresh)
	{
		if (ItemsToRefreshByStep.Num() > 1)
		{
			ItemsToRefreshByStep.Sort([](int32 idx1, int32 idx2)
			{
				return idx1 < idx2;
			});
			IsLoadFrame = true;
		}
		for (int i = 0; i < StepRefreshCount; ++i)
		{
			for (int32 Index : ItemsToRefreshByStep)
			{
				ItemsToRefreshByStep.Remove(Index);
				WidgetProxy* WidgetPtr = CurrentItems.Find(Index);
				if (WidgetPtr == nullptr)
				{
					break;
				}

				UWidget* Widget = WidgetPtr->GetWidget();
				if (Widget == nullptr)
				{
					break;
				}
				OnRefreshItemByStep.Broadcast(Widget, Index);

				SetLastContentSize();
				//NEON_UE_LOG(this, LogNeonUI, Warning, TEXT("2"))
				CacheCalculateItem(Index);
				ReCalculateOffset();
				break;
			}
		}
	}

	if(!IsLoadFrame && bViewSizeInit)
	{
		//ItemStartIndex
		bool IsItemSizeChange = false;
		for (int32 Index = ItemStartIndex; Index <= ItemEndIndex; Index ++)
		{
			if (!BroadCastingIndex.Find(Index))
			{
				float* indexItemSize = CalItemSizes.Find(Index);
				if (indexItemSize != nullptr)
				{
					WidgetProxy* Proxy = CurrentItems.Find(Index);
					if (Proxy != nullptr)
					{
						UWidget* Widget = Proxy->GetWidget();
						if (Widget != nullptr)
						{
							TSharedRef<SWidget> switem = Widget->TakeWidget();
							FVector2D f2 = Widget->GetDesiredSize();
							if (GetOrientation() == EOrientation::Orient_Vertical)
							{
								if (*indexItemSize != f2.Y)
								{
									// FGeometry cacheGeo = switem->GetCachedGeometry();
									// NEON_UE_LOG(this, LogNeonUI, Warning, TEXT("IsItemSizeChange,GeometryScale:%f"), cacheGeo.Scale);
									//NEON_UE_LOG(this, LogNeonUI, Warning, TEXT("ULoopAutoSizeScrollBox::IsItemSizeChange--->%d old: %f new: %f|%f"), Index, *indexItemSize, f2.X, f2.Y);
									IsItemSizeChange = true;
									CalItemSizes[Index] = f2.Y;
								}
							}else
							{
								if (*indexItemSize != f2.X)
								{
									// NEON_UE_LOG(this, LogNeonUI, Warning, TEXT("ULoopAutoSizeScrollBox::IsItemSizeChange--->%d old: %f new: %f|%f"), Index, *indexItemSize, f2.X, f2.Y);
									IsItemSizeChange = true;
									CalItemSizes[Index] = f2.X;
								}
							}
						}
					}
				}
			}
		}
		if (IsItemSizeChange)
		{
			SetLastContentSize();
			RefreshItemSize();
			UpdateContentSize(ItemCount);
			UpdateAllItemPosition();
			ReCalculateOffset();
		}
		else
		{
			//NEON_UE_LOG(this, LogNeonUI, Warning, TEXT("--------------, %d, %d"), ItemStartIndex, ItemEndIndex);
			AnimIndexLock = true;
		}
		BroadCastingIndex.Reset();
	}
}

void ULoopAutoSizeScrollBox::SetLastContentSize()
{
	LastContentsize = GetContentSize(ItemCount);
}

void ULoopAutoSizeScrollBox::ReCalculateOffset(bool IsForce)
{
	//NEON_UE_LOG(this, LogNeonUI, Log, TEXT("ReCalculateOffset"));
	if (!IsItemAutoWrap || IsForce)
	{
		float currentContentsize = GetContentSize(ItemCount);
		float change = currentContentsize - LastContentsize;
		float CurrentScrollOffset = GetScrollOffset();
		
		
		// NEON_UE_LOG(this, LogNeonUI, Error, TEXT("ReCalculateOffset last: %f, current: %f, change: %f"), LastContentsize, currentContentsize, change);
		
		float ActualScrollOffset = GetScrollOffset();
		//玩家滚动
		if (!bCallScrollFlag && !bCallScrollEndFlag)
		{
			if (ScrollOrientation >= 0)
			{
				//offset不变
				ActualScrollOffset = std::min(CurrentScrollOffset, GetMaxScroll());
			}
			else
			{
				//offset+change
				float newScrollOffset = FMath::Max(CurrentScrollOffset + change, 0.0f);
				ActualScrollOffset = std::min(newScrollOffset, GetMaxScroll());
			}
		}
		else if(bCallScrollEndFlag)
		{
			//保持EndItem可见，内容只往前挤
			if (change >= 0)
			{
				//变长，往后移
				ActualScrollOffset = ActualScrollOffset + change;
			}else
			{
				//变短，往后移
				ActualScrollOffset = ActualScrollOffset - change;
			}
			// NEON_UE_LOG(this, LogNeonUI, Error, TEXT("ULoopAutoSizeScrollBox::ReCalculateOffset %f"), change);
			//不能超过最大长度
			ActualScrollOffset = std::min(ActualScrollOffset, GetMaxScroll());
		}
		else
		{
			if (ScrollIndexFlag + 1 < ItemCount)
			{
				//定位的目标非最后一个item
				if (change >= 0)
				{
					//变长，offset不变
					//原本ViewSize能全部展示，后续长度超过一ViewSize，判断是否移动
					//更新viewsize
					FVector2D CurrentViewSize = GetViewSize();
					float ViewOffset = 0.0f;
					if (GetOrientation() == EOrientation::Orient_Vertical)
					{
						ViewOffset = CurrentViewSize.Y;
					}
					else
					{
						ViewOffset = CurrentViewSize.X;
					}

					
					if (currentContentsize > ViewOffset)
					{
						ActualScrollOffset = ScrollIndexFlag == 0 ? 0 : GetItemOffset(ScrollIndexFlag);
						ActualScrollOffset = FMath::Clamp(ActualScrollOffset, 0.0f, std::max(currentContentsize - ViewOffset, 0.0f));
					}
				}else
				{
					//变短
					float newScrollOffset = FMath::Max(CurrentScrollOffset + change, 0.0f);
					FVector2D CurrentViewSize = GetViewSize();
					float ViewOffset = 0.0f;
					if (GetOrientation() == EOrientation::Orient_Vertical)
					{
						ViewOffset = CurrentViewSize.Y;
					}
					else
					{
						ViewOffset = CurrentViewSize.X;
					}
					//后续的足够填充，offset不变
					if (newScrollOffset + ViewOffset <= currentContentsize)
					{
					}else
					{
						if (currentContentsize <= ViewOffset)
						{
							// 一屏足够显示全部
							ActualScrollOffset = 0;
						}else
						{
							ActualScrollOffset = currentContentsize - ViewOffset;
						}
					}
				}
			}
			else
			{
				//更新viewsize
				FVector2D CurrentViewSize = GetViewSize();
				float ViewOffset = 0.0f;
				if (GetOrientation() == EOrientation::Orient_Vertical)
				{
					ViewOffset = CurrentViewSize.Y;
				}
				else
				{
					ViewOffset = CurrentViewSize.X;
				}

				// 如果定位最后一个item，先判断自身长度是否大于viewsize
				bool bBigger = false;
				if (ItemCount > 0)
				{
					int32 LastIndex = ItemCount - 1;
					if (LastIndex >= 0 && MutableItemSizes.Num() > LastIndex)
					{
						FMutableItemSize FlastItemSize = MutableItemSizes[LastIndex];
						float LastItemSize = FlastItemSize.Size;
						if (LastItemSize > ViewOffset)
						{
							ActualScrollOffset = GetItemOffset(LastIndex);
							bBigger = true;
						}
					}
				}

				if (!bBigger)
				{
					ActualScrollOffset = GetMaxScroll();
				}
				//NEON_UE_LOG(this, LogNeonUI, Log, TEXT("ActualScrollOffset %f"), ActualScrollOffset);
			}
		}

		// NEON_UE_LOG(this, LogNeonUI, Warning, TEXT("ReCalculateOffset ActualScrollOffset: %f"), ActualScrollOffset);
		
		SetScrollOffset(ActualScrollOffset);
		UserScrolled(ActualScrollOffset);
		
		//动画修正
		if(MoveTargetIndex > 0)
		{
			TargetOffset = GetMoveTargetOffsetValue(MoveTargetIndex);
			TargetOffset = FMath::Min(TargetOffset, GetMaxScroll());
		}
	}
}

void ULoopAutoSizeScrollBox::SetMoveToIndex(int32 Index, int Speed)
{
	{
		TargetOffset = GetItemOffset(Index);
		float ContantSize = GetContentSize(ItemCount);
		FVector2D CurrentViewSize = GetViewSize();
		float CalViewOffset = 0.0f;
		if (GetOrientation() == EOrientation::Orient_Vertical)
		{
			CalViewOffset = CurrentViewSize.Y;
		}
		else
		{
			CalViewOffset = CurrentViewSize.X;
		}
		TargetOffset = FMath::Clamp(TargetOffset, 0.0f, std::max(ContantSize - CalViewOffset, 0.0f));
	}

	MoveTargetIndex = Index;
	PerOffset = 0;
	MoveSpeed = Speed;

	//应用动画时，取消滑动标记
	bCallScrollFlag = false;
	ScrollIndexFlag = INVALID_SCROLL_INDEX;
	ScrollChange = 0;

	bCallScrollEndFlag = false;
}

bool ULoopAutoSizeScrollBox::RequireOneWidget(int32 Index)
{
	bool bIsNewWidget = false;

	WidgetProxy Proxy;
	if (CurrentItems.Contains(Index))
	{
		Proxy = CurrentItems.FindRef(Index);
	}
	else
	{
		if (UnusedItems.Num() > 0)
		{
			Proxy = UnusedItems.Pop();

			if (!Proxy.GetWidget())
			{
				ItemsToLoad.Add(Index);
			}
		}
		else
		{
			if (!bDelayLoad)
			{
				UWidget* Widget = CreateWidget();
				Proxy.SetWidget(Widget);

				OnItemCreated.Broadcast(Widget, Index);
			}
			else
			{
				ItemsToLoad.Add(Index);
			}
			bIsNewWidget = true;
		}

		CurrentItems.Add(Index, Proxy);
	}

	Proxy.SetVisibility(ESlateVisibility::SelfHitTestInvisible);

	SetItemOffset(Index);

	UWidget* Widget = Proxy.GetWidget();
	if (Widget && !bDelayRefresh)
	{
		OnRefreshItem.Broadcast(Widget, Index);
		SetLastContentSize();
		CacheCalculateItem(Index);
		ReCalculateOffset();
		
		BroadCastingIndex.Add(Index);
	}
	else if (Widget && bDelayRefresh)
	{
		//兼容
		//OnRefreshItem.Broadcast(Widget, Index);
		OnRefreshItemByStep.Broadcast(Widget, Index);
		SetLastContentSize();
		CacheCalculateItem(Index);
		ReCalculateOffset();
		BroadCastingIndex.Add(Index);
	}
	// else if(bDelayRefresh)
	// {
	// 	ItemsToRefreshByStep.Add(Index);
	// }

	return bIsNewWidget;
}

bool ULoopAutoSizeScrollBox::SetItemCount(int32 Count)
{
	GetCurScrollIndex();
	//重置数据
	//bCallScrollFlag = false;
	//ScrollIndexFlag = INVALID_SCROLL_INDEX;
	ScrollOrientation = 0;
	ItemCount = Count;
	CalItemSizes.Empty();
	RefreshItemSize();

	if (!UpdateContentSize(Count))
	{
		return false;
	}
	
	// 回收Item
	// 逆序回收，重新setdata，如果一致能减少抖动
	TArray<int> IndexArray;
	for (auto Iter = CurrentItems.CreateConstIterator(); Iter; ++Iter)
	{
		int32 Index = Iter.Key();
		IndexArray.Insert(Index, 0);
		//ReleaseItem(Index);
	}
	for (int i = 0; i < IndexArray.Num(); i++)
	{
		ReleaseItem(IndexArray[i]);
	}
	ItemsToRefreshByStep.Empty();
	ItemsToLoad.Empty();

	float Offset = GetScrollOffset();
	bool IsSetItemScroll = false;
	if (bCallScrollFlag)
	{
		// ScrollToItem(ScrollIndexFlag);
		if (ScrollIndexFlag > Count || ScrollIndexFlag < 0) {
			Offset = 0;
		}
		else {
			Offset = ScrollIndexFlag == 0 ? 0 : GetItemOffset(ScrollIndexFlag);
		}
		FVector2D CurrentViewSize = GetViewSize();

		float ViewOffset = 0.0f;
		if (GetOrientation() == EOrientation::Orient_Vertical)
		{
			ViewOffset = CurrentViewSize.Y;
		}
		else
		{
			ViewOffset = CurrentViewSize.X;
		}

		float ContantSize = GetContentSize(ItemCount);
		IsSetItemScroll = ScrollChange > 0;
		if (IsSetItemScroll)
		{
			CalItemSizes.Emplace(ScrollIndexFlag, ItemSize + ScrollChange);
			RefreshItemSize();
			
			Offset = FMath::Clamp(Offset + ScrollChange, 0.0f, std::max(ContantSize - ViewOffset, 0.0f));
			ScrollChange = 0;
			// NEON_UE_LOG(this, LogNeonUI, Warning, TEXT("ULoopAutoSizeScrollBox::SetScrollOffset,--->%f"), Offset);
		}else
		{
			Offset = FMath::Clamp(Offset, 0.0f, std::max(ContantSize - ViewOffset, 0.0f));
		}
		SetScrollOffset(Offset);
	}
	GetBeginEndIndex(Offset, ItemStartIndex, ItemEndIndex);
	//刷新Item
	if (Count > 0)
	{
		for (int i = ItemStartIndex; i <= ItemEndIndex; ++i)
		{
			RequireOneWidget(i);
		}
	}

	if (IsSetItemScroll)
	{
		ReCacheCalculateItem(ScrollIndexFlag);
	}

	//防止ScrollOffset过大
	PreventScrollOutOfSize(true);

	// if(bCallScrollFlag)
	// {
	// 	ScrollToItem(ScrollIndexFlag);
	// }

	return true;
}

void ULoopAutoSizeScrollBox::RefreshItemSize()
{
	//ViewPortEndIndex = 0;
	IsMutableItemSize = true;
	MutableMaxItemSize = 0;
	MutableTotaleSize = 0;
	MutableItemSizes.Empty();
	for (int32 i = 0; i< ItemCount; i++)
	{
		float size = ItemSize;
		float* calsize = CalItemSizes.Find(i);
		if (calsize != nullptr)
		{
			size = *calsize;
		}
		
		FMutableItemSize mItemSize;
		mItemSize.Index = i;
		mItemSize.Size = size;
		mItemSize.Up2TopSize = MutableTotaleSize;
		//NEON_UE_LOG(this, LogNeonUI, Warning, TEXT("ULoopAutoSizeScrollBox::Up2TopSize %d"), mItemSize.Up2TopSize);
		MutableItemSizes.Add(mItemSize);
		MutableTotaleSize += mItemSize.Size;
		if (mItemSize.Size > MutableMaxItemSize)
			MutableMaxItemSize = mItemSize.Size;
	}
	//NEON_UE_LOG(this, LogNeonUI, Warning, TEXT("ULoopAutoSizeScrollBox::ItemSize %f"), ItemSize);
	//NEON_UE_LOG(this, LogNeonUI, Warning, TEXT("ULoopAutoSizeScrollBox::RefreshItemSize %f"), MutableTotaleSize);
}

void ULoopAutoSizeScrollBox::UpdateAllItemPosition()
{
	TArray<int32> ItemKeys;
	CurrentItems.GetKeys(ItemKeys);
	for (int i = 0; i < ItemKeys.Num(); i ++)
	{
		SetItemOffset(ItemKeys[i]);
	}
}

void ULoopAutoSizeScrollBox::ReCacheCalculateItem(int32 Index, bool bIgnoreFlag)
{
	CalItemSizes.Remove(Index);
	SetLastContentSize();
	CacheCalculateItem(Index);
	//重设某个item的大小，offset更新逻辑和scrolltoitem（not end）一致
	//手动设置标志位，走该模式逻辑
	if (!bIgnoreFlag)
	{
		bCallScrollFlag = true;
		ScrollIndexFlag = Index; //ItemCount - 1;
	}
	ReCalculateOffset(IsItemAutoWrap);
}

void ULoopAutoSizeScrollBox::SetScrollFlag(int32 Index)
{
	//重设某个item的大小，offset更新逻辑和scrolltoitem（not end）一致
	//手动设置标志位，走该模式逻辑
	bCallScrollFlag = true;
	ScrollIndexFlag = Index; //ItemCount - 1;
}

void ULoopAutoSizeScrollBox::CacheCalculateItem(int32 Index)
{
	float* indexItemSize = CalItemSizes.Find(Index);
	if (indexItemSize != nullptr)
	{
		return;
	}
	if (!IsItemAutoWrap)
	{
		//not depend on desired size so that can calculate right now
		WidgetProxy* Proxy = CurrentItems.Find(Index);
		bool isSuc = false;
		if (Proxy != nullptr)
		{
			isSuc = CalculateItemSize(Proxy->GetWidget(), Index);
		}
		if (!isSuc)
		{
			//fail, handle in tick
			ItemsToCalculates.Add(Index);
		}
		else
		{
			UpdateContentSize(ItemCount);
			UpdateAllItemPosition();
		}
	}else
	{
		ItemsToCalculates.Add(Index);
	}
}

bool ULoopAutoSizeScrollBox::CalculateItemSize(UWidget* item, int32 Index)
{
	//NEON_UE_LOG(this, LogNeonUI, Warning, TEXT("A::CalculateItemSize %s--->%d"), *(item->TakeWidget()->WidgetName), Index);
	float* indexItemSize = CalItemSizes.Find(Index);
	if (indexItemSize == nullptr)
	{
		if (item == nullptr)
		{
			//NEON_UE_LOG(this, LogNeonUI, Warning, TEXT("ULoopAutoSizeScrollBox::item not exist %d"), Index);
			return false;
		}
		//item->TakeWidget()->SlatePrepass();
		TSharedRef<SWidget> switem = item->TakeWidget();
		FGeometry cacheGeo = switem->GetCachedGeometry();
		//NEON_UE_LOG(this, LogNeonUI, Warning, TEXT("GeometryScale:%f"), cacheGeo.Scale);
		//传入正确的scale，才能计算出正确的desiredSize
		switem->SlatePrepass(cacheGeo.Scale);
		FVector2D f2 = switem->GetDesiredSize();
		//NEON_UE_LOG(this, LogNeonUI, Warning, TEXT("ULoopAutoSizeScrollBox::CalculateItemSize --->%d,%d"), item->TakeWidget()->WidgetLayerId, item->TakeWidget()->WidgetNewLayerId);
		// NEON_UE_LOG(this, LogNeonUI, Warning, TEXT("ULoopAutoSizeScrollBox::CalculateItemSize--->%d : %f|%f"), Index, cacheGeo.Size.X, cacheGeo.Size.Y);
		//NEON_UE_LOG(this, LogNeonUI, Warning, TEXT("ULoopAutoSizeScrollBox::CalculateItemSize new--->%d : %f|%f"), Index, f2.X, f2.Y);
		if (GetOrientation() == EOrientation::Orient_Vertical)
		{
			CalItemSizes.Add(Index, f2.Y);
		}
		else
		{
			CalItemSizes.Add(Index, f2.X);
		}
		//更新content
		
		RefreshItemSize();
		//更新startindex，更新endindex
		return true;
		// return false;
	}
	else {
		//已经计算过了，就不需要再计算了
		return true;
	}
}

void ULoopAutoSizeScrollBox::GetCurScrollIndex()
{
	if (MutableItemSizes.Num() <= 0)
	{
		bCallScrollFlag = false;
		ScrollIndexFlag = INVALID_SCROLL_INDEX;
		ScrollChange = 0;
		LastContentsize = 0;
	}else
	{
		float curOffset = GetScrollOffset();
		int32 beginIndex =  GetBeginIndex(curOffset);
		float indexOffset = GetItemOffset(beginIndex);
		float change = curOffset - indexOffset;
		// NEON_UE_LOG(this, LogNeonUI, Warning, TEXT("ULoopAutoSizeScrollBox::GetCurScrollIndex --->%f,%d, %f, %f"),
		// 	curOffset,
		// 	beginIndex,
		// 	indexOffset,
		// 	change);

		if (!bCallScrollFlag && !bCallScrollEndFlag)
		{
			bCallScrollFlag = true;
			ScrollIndexFlag = beginIndex;
			ScrollChange = change;
		}
	}
}

TSharedRef<SWidget> ULoopAutoSizeScrollBox::RebuildWidget()
{
	if (!CanvasPanel)
	{
		auto ScrollBoxPanel = (UCanvasPanel*)NewObject<UWidget>(this, UCanvasPanel::StaticClass(), CanvasPanelBGName, EObjectFlags::RF_Transactional);
		AddChild(ScrollBoxPanel);

		CanvasPanel = (UCanvasPanel*)NewObject<UWidget>(this, UCanvasPanel::StaticClass(), CanvasPanelName, EObjectFlags::RF_Transactional);
		ScrollBoxPanel->AddChild(CanvasPanel);
		
		OnUserScrolled.Clear();
		OnUserScrolled.AddDynamic(this, &ULoopAutoSizeScrollBox::OnlyUserScrolled);

#if WITH_EDITORONLY_DATA
		if (IsDesignTime() && ItemType != nullptr && DesignItemCount != 0)
		{
			ItemCount = DesignItemCount;
		}
#endif
		
	}

	return UScrollBox::RebuildWidget();
}

void ULoopAutoSizeScrollBox::OnlyUserScrolled(float offset)
{
	bCallScrollFlag = false;
	ScrollIndexFlag = INVALID_SCROLL_INDEX;
	ScrollOrientation = offset - DesiredScrollOffset;
	ScrollChange = 0;

	bCallScrollEndFlag = false;

	//清除动画
	TargetOffset = -1;
	MoveTargetIndex = -1;
	PerOffset = 0;
	
	UserScrolled(offset);
}

void ULoopAutoSizeScrollBox::SetOnUserScrolled()
{
	OnUserScrolled.AddUniqueDynamic(this, &ULoopAutoSizeScrollBox::OnlyUserScrolled);
}

void ULoopAutoSizeScrollBox::ScrollToItem(int32 Index)
{
	//取消EndFlag
	bCallScrollEndFlag = false;
	
	bCallScrollFlag = true;
	ScrollIndexFlag = Index;
	if (!bViewSizeInit)
	{
		ScrollToIndex = Index;
		return;
	}

	float Offset = Index == 0 ? 0 : GetItemOffset(Index);
	float ContantSize = GetContentSize(ItemCount);
	FVector2D CurrentViewSize = GetViewSize();

	float ViewOffset = 0.0f;
	if (GetOrientation() == EOrientation::Orient_Vertical)
	{
		ViewOffset = CurrentViewSize.Y;
	}
	else
	{
		ViewOffset = CurrentViewSize.X;
	}

	// NEON_UE_LOG(this, LogNeonUI, Error, TEXT("ULoopAutoSizeScrollBox::ScrollToItem %f, %f"), GetContentSize(ItemCount), ViewSize.Y);
	Offset = FMath::Clamp(Offset, 0.0f, std::max(ContantSize - ViewOffset, 0.0f));
	SetScrollOffset(Offset);
	UserScrolled(Offset);
}

void ULoopAutoSizeScrollBox::ScrollToEndItem(int32 Index)
{
	//取消ScrollFlag
	bCallScrollFlag = false;
	
	bCallScrollEndFlag = true;
	ScrollIndexFlag = Index;
	if (!bViewSizeInit)
	{
		return;
	}
	
	Index = FMath::Clamp(Index, 0, MutableItemSizes.Num() - 1);
	if (MutableItemSizes.Num() <= 0) { return; }
	float StartOffset = Index == 0 ? 0 : GetItemOffset(Index);
	float EndOffset = StartOffset + (IsMutableItemSize ? MutableItemSizes[Index].Size : ItemSize);

	float ContantSize = GetContentSize(ItemCount);
	FVector2D CurrentViewSize = GetViewSize();

	float ViewOffset = 0.0f;
	if (GetOrientation() == EOrientation::Orient_Vertical)
	{
		ViewOffset = CurrentViewSize.Y;
	}
	else
	{
		ViewOffset = CurrentViewSize.X;
	}

	float Offset = EndOffset - ViewOffset;
	// NEON_UE_LOG(this, LogNeonUI, Error, TEXT("ULoopAutoSizeScrollBox::ScrollToEndItem1 %f"), Offset);
	Offset = FMath::Clamp(Offset, 0.0f, std::max(ContantSize - ViewOffset, 0.0f));
	// NEON_UE_LOG(this, LogNeonUI, Error, TEXT("ULoopAutoSizeScrollBox::ScrollToEndItem2 %f"), Offset);
	SetScrollOffset(Offset);
	UserScrolled(Offset);
}