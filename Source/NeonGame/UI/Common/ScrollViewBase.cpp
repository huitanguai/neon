// Copyright 1998-2017 Epic Games, Inc. All Rights Reserved.
#include "ScrollViewBase.h"
//#include "AClient.h"
#include "Components/CanvasPanel.h"
#include "Blueprint/UserWidget.h"
#include "Components/CanvasPanelSlot.h"
#include "Math/UnrealMathUtility.h"
#include <algorithm>
#include "Components/SizeBoxSlot.h"
#include "Framework/Application/SlateApplication.h"
#include "Tools/NeonLogSetting.h"

#define LOCTEXT_NAMESPACE "UMG"

/////////////////////////////////////////////////////
// UScrollViewBase

UScrollViewBase::UScrollViewBase(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
	, ItemStartIndex(0)
	, ItemEndIndex(0)
	, bViewSizeInit(false)
	, ItemCount(0)
	, ScrollToIndex(INVALID_SCROLL_INDEX)
	, TargetOffset(-2000.0f)
	, PerOffset(0.f)
	, MoveSpeed(0)
	, CanvasPanel(nullptr)
	, WidgetIndex(0)
{
	if (this->GetWorld())
	{
		TimerHandle = UKismetSystemLibrary::K2_SetTimer(this, "CallTick", 0.1f, true);
	}
	
}

void UScrollViewBase::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);

	for (auto Iter = CurrentItems.CreateConstIterator(); Iter; ++Iter)
	{
		int32 Index = Iter.Key();
		ReleaseItem(Index);
	}
	
	ItemStartIndex = 0;
	ItemEndIndex = 0;
	//ViewPortEndIndex = 0;

	bViewSizeInit = false;
	ViewSize = FVector2D::ZeroVector;
}

void UScrollViewBase::ReleaseAllItems()
{
	// for (auto Iter = CurrentItems.CreateConstIterator(); Iter; ++Iter)
	// {
	// 	int32 Index = Iter.Key();
	// 	ReleaseItem(Index);
	// }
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
	
	ItemStartIndex = 0;
	ItemEndIndex = 0;
	//ViewPortEndIndex = 0;

	bViewSizeInit = false;
	ViewSize = FVector2D::ZeroVector;

}

void UScrollViewBase::BeginDestroy()
{
	if (TimerHandle.IsValid())
	{
		if (this->GetWorld())
		{
			UKismetSystemLibrary::K2_ClearTimerHandle(this, TimerHandle);
		}
		
	}
	Super::BeginDestroy();

}

void UScrollViewBase::SetItemType(TSubclassOf<UWidget> _ItemType)
{
	if (ItemType != _ItemType)
	{
		for (auto Iter = CurrentItems.CreateConstIterator(); Iter; ++Iter)
		{
			WidgetProxy Proxy = Iter.Value();
			UWidget* Widget = Proxy.GetWidget();
			if (Widget)
			{
				Widget->ConditionalBeginDestroy();
			}
		}
		CurrentItems.Empty();

		for (auto Iter = UnusedItems.CreateConstIterator(); Iter; ++Iter)
		{
			WidgetProxy Proxy = *Iter;
			UWidget* Widget = Proxy.GetWidget();
			if (Widget)
			{
				Widget->ConditionalBeginDestroy();
			}
		}
		UnusedItems.Empty();

		ItemsToLoad.Empty();
		ItemsToRefreshByStep.Empty();

		ItemType = _ItemType;
	}
}

void UScrollViewBase::InitAllItems()
{
	if(!UnusedItems.IsEmpty())
	{
		for (auto Iter = UnusedItems.CreateConstIterator(); Iter; ++Iter)
		{
			WidgetProxy Proxy = *Iter;
			UWidget* Widget = Proxy.GetWidget();
			if (Widget)
			{
				OnItemCreated.Broadcast(Widget, Iter.GetIndex());
			}
		}
	}
}

bool UScrollViewBase::SetItemCount(int32 Count)
{
	int PreItemCount = ItemCount;
	ItemCount = Count;

	if (!UpdateContentSize(Count))
	{
		return false;
	}

	int32 preEndIndex = ItemEndIndex;

	GetBeginEndIndex(GetScrollOffset(), ItemStartIndex, ItemEndIndex);

	// 回收Item
	//TMap<int32, bool> IndexReuseMap;
	 //重复的不需要回收，直接利用
	 for (auto Iter = CurrentItems.CreateConstIterator(); Iter; ++Iter)
	 {
		int32 Index = Iter.Key();
	 	//如果在ItemStartIndex和ItemEndIndex之间，不需要releaseitem
	 	if (Count > 0 && Index >= ItemStartIndex && Index <= ItemEndIndex)
	 	{
			WidgetProxy Proxy = CurrentItems.FindRef(Index);
	 		if (!Proxy.GetWidget())
	 		{
	 			//ItemsToLoad.Add(Index);
	 			ReleaseItem(Index);
	 		}else
	 		{
	 			Proxy.SetVisibility(ESlateVisibility::Collapsed);
	 		}
	 		// IndexReuseMap.Add(Index, true);
	 	}else
	 	{
	 		ReleaseItem(Index);
	 	}
	 }

	ItemsToRefreshByStep.Empty();
	ItemsToLoad.Empty();

	//刷新Item
	if (Count > 0)
	{
		for (int i = ItemStartIndex; i <= ItemEndIndex; ++i)
		{
			RequireOneWidget(i);
		}
	}

	//防止ScrollOffset过大
	PreventScrollOutOfSize(true);


	return true;
}

int UScrollViewBase::GetItemCount()
{
	return ItemCount;
}

void UScrollViewBase::InsertItem(int32 Index)
{
	check(Index <= ItemCount);
	ItemCount++;
	if (!UpdateContentSize(ItemCount))
	{
		return;
	}

	int32 preEndIndex = ItemEndIndex;
	
	GetBeginEndIndex(GetScrollOffset(), ItemStartIndex, ItemEndIndex);

	if (ItemEndIndex == preEndIndex && Index <= ItemEndIndex)
	{
		ReleaseItem(ItemEndIndex);
	}

	int StartIndex = FMath::Max(Index, ItemStartIndex);
	for (int i = ItemEndIndex; i > StartIndex; --i)
	{
		if (CurrentItems.Contains(i - 1))
		{
			CurrentItems.Add(i, CurrentItems[i - 1]);
			SetItemOffset(i);
		}
		else
		{
			RequireOneWidget(i);
		}
	}

	if (CurrentItems.Contains(StartIndex))
	{
		CurrentItems.Remove(StartIndex);
	}

	if (ItemsToLoad.Contains(StartIndex))
	{
		ItemsToLoad.Remove(StartIndex);
	}

	if (ItemsToRefreshByStep.Contains(StartIndex))
	{
		ItemsToRefreshByStep.Remove(StartIndex);
	}

	if (!CurrentItems.Contains(StartIndex))
	{
		RequireOneWidget(StartIndex);
	}
}

void UScrollViewBase::RemoveItem(int32 Index)
{
	check(Index < ItemCount);
	ItemCount--;
	if (!UpdateContentSize(ItemCount))
	{
		return;
	}
	
	if (Index > ItemEndIndex)
	{
		return;
	}
	
	if (ItemStartIndex <= Index)
	{
		ReleaseItem(Index);
	}

	int PreItemStartIndex = FMath::Max(Index, ItemStartIndex - 1);
	for (int i = PreItemStartIndex; i < ItemEndIndex; ++i)
	{
		if (CurrentItems.Contains(i + 1))
		{
			CurrentItems.Add(i, CurrentItems[i + 1]);
			SetItemOffset(i);
		}
		else
		{
			RequireOneWidget(i);
		}
	}

	if (CurrentItems.Contains(ItemEndIndex))
	{
		CurrentItems.Remove(ItemEndIndex);
	}

	if (ItemsToLoad.Contains(ItemEndIndex))
	{
		ItemsToLoad.Remove(ItemEndIndex);
	}

	if (ItemsToRefreshByStep.Contains(ItemEndIndex))
	{
		ItemsToRefreshByStep.Remove(ItemEndIndex);
	}

	GetBeginEndIndex(GetScrollOffset(), ItemStartIndex, ItemEndIndex);

	for (int i = PreItemStartIndex; i < ItemStartIndex; ++i)
	{
		ReleaseItem(i);
	}
	
	if (!CurrentItems.Contains(ItemEndIndex) && ItemCount > 0)
	{
		RequireOneWidget(ItemEndIndex);
	}

	PreItemStartIndex = ItemStartIndex;
	// 防止Item remove后，ScrollOffset过大
	if (PreventScrollOutOfSize(false))
	{
		// Call GetBeginEndIndex to renew ItemStartIndex and ItemEndIndex
		GetBeginEndIndex(GetScrollOffset(), ItemStartIndex, ItemEndIndex);

		for (int i = ItemStartIndex; i < PreItemStartIndex; ++i)
		{
			if (!CurrentItems.Contains(i))
			{
				RequireOneWidget(i);
			}
		}
	}
}

bool UScrollViewBase::RefreshScrollItem(int32 Index)
{
	WidgetProxy* WidgetPtr = CurrentItems.Find(Index);
	if (WidgetPtr == nullptr)
	{
		return false;
	}

	UWidget* Widget = WidgetPtr->GetWidget();
	if (Widget == nullptr)
	{
		return true;
	}

	if (bDelayRefresh)
	{
		ItemsToRefreshByStep.Add(Index);
	}
	else {
		OnRefreshItem.Broadcast(Widget, Index);
	}

	return true;
}

//int32 UScrollViewBase::GetViewPortEndIndex(float Offset)
//{
//	return 0;
//}

void UScrollViewBase::RefreshItemEndIndex(int32 Index)
{
	NEON_UE_LOG(this, LogNeonUI, Log, TEXT("UScrollViewBase::RefreshItemEndIndex"));
	OnRefreshItemEndIndex.Broadcast(Index);
}

void UScrollViewBase::RefreshItemIndexChange(int32 StartIndex, int32 EndIndex)
{
	NEON_UE_LOG(this, LogNeonUI, Log, TEXT("UScrollViewBase::RefreshItemIndexChange"));
	OnRefreshItemIndexChange.Broadcast(StartIndex, EndIndex);
}

void UScrollViewBase::ScrollItemToEndChange()
{
	float ContentSize = GetContentSize(ItemCount);
	FVector2D CurrentViewSize = GetViewSize();
	float ViewOffset = 0.0f;
	float CurrOffset = GetScrollOffset();
	if (Orientation == EOrientation::Orient_Vertical)
	{
		ViewOffset = CurrentViewSize.Y;
	}
	else
	{
		ViewOffset = CurrentViewSize.X;
	}
	if (ContentSize - ViewOffset >= CurrOffset)
	{
		if (!bScrollToEnd)
		{
			bScrollToEnd = true;
			OnScrollItemEnd.Broadcast(bScrollToEnd);
		}
	}
	else
	{
		if (bScrollToEnd)
		{
			bScrollToEnd = false;
			OnScrollItemEnd.Broadcast(bScrollToEnd);
		}
	}
}

void UScrollViewBase::RefreshAllItems()
{
	TArray<int> SortedItems;
	for (auto Iter = CurrentItems.CreateConstIterator(); Iter; ++Iter)
	{
		UWidget* Widget = Iter.Value().GetWidget();
		if (Widget)
		{
			SortedItems.Add(Iter.Key());
			// if (bDelayRefresh) {
			// 	ItemsToRefreshByStep.Add(Iter.Key());
			// }
			// else {
			// 	OnRefreshItem.Broadcast(Widget, Iter.Key());
			// }
		}
	}

	SortedItems.Sort();
	
	for (int i = 0; i < SortedItems.Num(); i++)
	{
		int Index = SortedItems[i];
		if (CurrentItems.Contains(Index))
		{
			WidgetProxy Proxy = CurrentItems.FindRef(Index);
			UWidget* Widget = Proxy.GetWidget();
			if (Widget)
			{
				if (bDelayRefresh) {
					ItemsToRefreshByStep.Add(Index);
				}
				else {
						OnRefreshItem.Broadcast(Widget, Index);
				}
			}
		}
	}
}

void UScrollViewBase::InitItemCount(int32 Count)
{
	if (bViewSizeInit)
	{
		return;
	}
	
	for (int Index = 0; Index < Count; ++Index)
	{
		UWidget* Widget = CreateWidget();

		WidgetProxy Proxy;
		Proxy.SetWidget(Widget);
		Proxy.SetVisibility(ESlateVisibility::Collapsed);
		UnusedItems.Push(Proxy);
		OnItemCreated.Broadcast(Widget, Index);
	}
}

void UScrollViewBase::AutoSize(bool bAutoSize)
{
	UCanvasPanelSlot* PanelSlot = Cast<UCanvasPanelSlot>(CanvasPanel->Slot);

	if (PanelSlot)
	{
		PanelSlot->SetAutoSize(bAutoSize);
	}
}

void UScrollViewBase::AdaptiveView()
{
	bViewSizeInit = false;
}

FVector2D UScrollViewBase::GetViewSize()
{
	USizeBoxSlot* SizeSlot = Cast<USizeBoxSlot>(Slot);
	if (SizeSlot)
	{
		UPanelWidget* ParentPanel = GetParent();
		if (ParentPanel)
		{
			ViewSize = ParentPanel->GetCachedGeometry().GetLocalSize();
		}
	}
	else
	{
		ViewSize = GetCachedGeometry().GetLocalSize();
	}
	return ViewSize;
}


bool UScrollViewBase::UpdateContentSize(int32 Count)
{
	if (!bViewSizeInit)
	{
		return false;
	}

	UCanvasPanelSlot* PanelSlot = Cast<UCanvasPanelSlot>(CanvasPanel->Slot);
	check(PanelSlot != nullptr);
	
	float ContentSize = GetContentSize(Count);

	if (Orientation == EOrientation::Orient_Vertical)
	{
		PanelSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 0.0f));
		PanelSlot->SetOffsets(FMargin(0.0f, 0.0f, 0.0f, ContentSize));
	}
	else
	{
		PanelSlot->SetAnchors(FAnchors(0.0f, 0.0f, 0.0f, 1.0f));
		PanelSlot->SetOffsets(FMargin(0.0f, 0.0f, ContentSize, 0.0f));
	}

	CanvasPanel->InvalidateLayoutAndVolatility();

	return true;
}

bool UScrollViewBase::RequireOneWidget(int32 Index)
{
	// NEON_UE_LOG(this, LogNeonUI, Log, TEXT("UScrollViewBase::RequireOneWidget, %d"), Index);
	//Logic Index
	int32 LogicIndex = Index;
	if (IsClosingLoop) {
		//Logic Index
		LogicIndex = Index % ItemCount;
	}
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

				OnItemCreated.Broadcast(Widget, LogicIndex);
			}
			else
			{
				ItemsToLoad.Add(Index);
			}
			bIsNewWidget = true;
		}

		CurrentItems.Add(Index, Proxy);
	}
	
	SetItemOffset(Index);

	if(!bDelayShow)
	{
		Proxy.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}
	UWidget* Widget = Proxy.GetWidget();
	if (Widget && !bDelayRefresh)
	{
		OnRefreshItem.Broadcast(Widget, LogicIndex);
	}
	if (Widget && bDelayRefresh)
	{
		if (bDelayShow)
		{
			ItemsToRefreshByStep.Add(Index);
		}else
		{
			Proxy.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
			OnRefreshItemByStep.Broadcast(Widget, LogicIndex);
		}
	}

	return bIsNewWidget;
}


void UScrollViewBase::ReleaseItem(int32 Index)
{
	// NEON_UE_LOG(this, LogNeonUI, Log, TEXT("UScrollViewBase::ReleaseItem, %d"), Index);
	WidgetProxy* WidgetPtr = CurrentItems.Find(Index);
	if (!WidgetPtr)
	{
		return;
	}
	WidgetPtr->SetVisibility(ESlateVisibility::Collapsed);
	UnusedItems.Push(*WidgetPtr);

	CurrentItems.Remove(Index);

	if (ItemsToLoad.Contains(Index))
	{
		ItemsToLoad.Remove(Index);
	}

	if (ItemsToRefreshByStep.Contains(Index))
	{
		ItemsToRefreshByStep.Remove(Index);
	}

	int32 LogicIndex = Index;
	if (IsClosingLoop) {
		//Logic Index
		LogicIndex = Index % ItemCount;
	}
	UWidget* Widget = WidgetPtr->GetWidget();
	if(Widget && bReleaseNotify)
	{
		OnReleaseItem.Broadcast(Widget, LogicIndex);
	}
}

void UScrollViewBase::GetBeginEndIndex(float Offset, int32 &Begin, int32 &End)
{
	Begin = GetBeginIndex(Offset);
	End = GetEndIndex(Offset);
}

void UScrollViewBase::CallTick()
{
	Tick();
}
void UScrollViewBase::Tick()
{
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
			//SetItemCount(Count);
			//UpdateContentSize(Count);

			if (ScrollToIndex != INVALID_SCROLL_INDEX)
			{
				ScrollToItem(ScrollToIndex);
				ScrollToIndex = INVALID_SCROLL_INDEX;
			}

			SetItemCount(Count);
		}
	}
	else
	{
		FVector2D lastViewSize = ViewSize;
		FVector2D CurrentSize = GetViewSize();
		if (CurrentSize != lastViewSize)
		{
			ViewSize = CurrentSize;
			//UpdateContentSize(ItemCount);
			if (!PreventScrollOutOfSize(true))
			{
				//float CurrentScrollOffset = GetScrollOffset();
				//修复超过maxScroll的问题
				const float CurrentScrollOffset = std::min(GetScrollOffset(), GetMaxScroll());
				SetScrollOffset(CurrentScrollOffset);
				UserScrolled(CurrentScrollOffset);
			}
		}
		if (TargetOffset > -2000 )
		{
			bool NewTarget = false;
			
			float CurrentScrollOffset = GetScrollOffset();
			if (PerOffset == 0 )
			{
				PerOffset = (TargetOffset - CurrentScrollOffset) / 60 * MoveSpeed;
			}
			if (!IsFrameMove)
			{
				int32 OffsetSign = TargetOffset - CurrentScrollOffset > 0 ? 1 : -1;
				PerOffset = OffsetSign * FSlateApplication::Get().GetDeltaTime() * MoveSpeed;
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
				TargetOffset = -2000;
				MoveTargetIndex = 0;
			}
			// NEON_UE_LOG(this, LogNeonUI, Warning, TEXT("TempOffset, %f, %f, %f, %f, %d"), CurrentScrollOffset, PerOffset, TempOffset, TargetOffset, MoveTargetIndex);
			if (IsClosingLoop && CheckNeedLoop())
			{
				//如果会因循环滚动而跳转，则不需要在此处设置
				bool NeedSetFlag = true;
				float ScrollOrientation = TempOffset - DesiredScrollOffset;
				int32 TempStartIndex = ItemStartIndex;
				int32 TempEndIndex = ItemEndIndex;
				GetBeginEndIndex(TempOffset, TempStartIndex, TempEndIndex);
				if (ScrollOrientation > 0 && TempStartIndex >= ItemCount) {
					NeedSetFlag = false;
				}
				else if (ScrollOrientation <= 0 && TempStartIndex <= 0 && TempOffset <= 0) {
					float NewTempOffset = TempOffset + GetRealContentSize(ItemCount);
					float ContantSize = GetContentSize(ItemCount);
					float CurrentViewSize = GetViewSize().Y;
					//防止超过最底部
					if (NewTempOffset <= ContantSize - CurrentViewSize)
					{
						NeedSetFlag = false;
					}
				}

				UserScrolled(TempOffset);
				if (NeedSetFlag)
				{
					SetScrollOffset(TempOffset);
				}else
				{
					//新目标变了
					NewTarget = true;
				}
				TempOffset = DesiredScrollOffset;
			}else
			{
				SetScrollOffset(TempOffset);
				UserScrolled(TempOffset);
			}
			// NEON_UE_LOG(this, LogNeonUI, Warning, TEXT("TempOffset2, %f, %f, %f, %f, %d"), CurrentScrollOffset, PerOffset, TempOffset, TargetOffset, MoveTargetIndex);
			if (!NewTarget && PerOffset > 0 && TempOffset >= TargetOffset)
			{
				// NEON_UE_LOG(this, LogNeonUI, Warning, TEXT("STOP1, %d, %f, %f, %f"), NewTarget, PerOffset, TempOffset, TargetOffset);
				TargetOffset = -2000;
				MoveTargetIndex = 0;
				PerOffset = 0;
				//移动完回调
				OnMoveEnd.Broadcast();
			}
			else if (!NewTarget && PerOffset < 0 && TempOffset <= TargetOffset)
			{
				// NEON_UE_LOG(this, LogNeonUI, Warning, TEXT("STOP1, %d, %f, %f, %f"), NewTarget, PerOffset, TempOffset, TargetOffset);
				TargetOffset = -2000;
				MoveTargetIndex = 0;
				PerOffset = 0;
				//移动完回调
				OnMoveEnd.Broadcast();
			}
		}
	}
	
	if (ItemsToLoad.Num() > 1)
	{
		ItemsToLoad.Sort([](int32 idx1, int32 idx2)
		{
			return idx1 < idx2;
		});
	}
	for (int32 Index : ItemsToLoad)
	{
		int32 LogicIndex = Index;
		if (IsClosingLoop) {
			//Logic Index
			if (ItemCount != 0)
				LogicIndex = LogicIndex % ItemCount;
		}

		UWidget* Widget = CreateWidget();

		WidgetProxy* Proxy = CurrentItems.Find(Index);
		check(Proxy != nullptr);
		Proxy->SetWidget(Widget);
		//Proxy->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		
		SetItemOffset(Index);

		OnItemCreated.Broadcast(Widget, LogicIndex);

		//这部分逻辑按RequireOneWidget逻辑，保证时序的正确性（确保动画按序）
		if(!bDelayShow)
		{
			Proxy->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		}else if (bDelayRefresh && bDelayShow)
		{
			Proxy->SetVisibility(ESlateVisibility::Collapsed);
		}
		
		if (bDelayRefresh) {
			//OnRefreshItemByStep.Broadcast(Widget, LogicIndex);
			ItemsToRefreshByStep.Add(Index);
		}
		else {
			OnRefreshItem.Broadcast(Widget, LogicIndex);
		}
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
		}
		for (int i = 0; i < StepRefreshCount; ++i)
		{
			for (int32 Index : ItemsToRefreshByStep)
			{
				int32 LogicIndex = Index;
				if (IsClosingLoop) {
					//Logic Index
					if (ItemCount != 0)
						LogicIndex = LogicIndex % ItemCount;
				}
				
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
				if(bDelayShow)
				{
					WidgetPtr->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
				}
				OnRefreshItemByStep.Broadcast(Widget, LogicIndex);
				break;
			}
		}
	}
	if (bThrowScrollItemEndDelegate)
	{
		ScrollItemToEndChange();
	}

	AnimIndexLock = true;
}

UWidget* UScrollViewBase::CreateWidget()
{
	++WidgetIndex;
	UWidget* Widget = ConstructWidget<UWidget>(ItemType, ItemBaseName != NAME_None ? FName(ItemBaseName, WidgetIndex) : NAME_None);
	check(Widget);
	CanvasPanel->AddChild(Widget);

	UCanvasPanelSlot* PanelSlot = Cast<UCanvasPanelSlot>(Widget->Slot);
	check(PanelSlot != nullptr);
	if (Orientation == EOrientation::Orient_Vertical)
	{
		PanelSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 0.0f));
	}
	else
	{
		PanelSlot->SetAnchors(FAnchors(0.0f, 0.0f, 0.0f, 1.0f));
	}
	PanelSlot->SetAutoSize(true);

	return Widget;
}

void UScrollViewBase::SetOnUserScrolled()
{
	if(!OnUserScrolled.IsAlreadyBound(this, &UScrollViewBase::UserScrolled))
	{
		OnUserScrolled.AddDynamic(this, &UScrollViewBase::UserScrolled);
	}
}

void UScrollViewBase::ClearOnUserScrolled()
{
	OnUserScrolled.Clear();
}

void UScrollViewBase::UserScrolled(float CurrentOffset)
{
	int32 preStartIndex = ItemStartIndex;
	int32 preEndIndex = ItemEndIndex;
	GetBeginEndIndex(CurrentOffset, ItemStartIndex, ItemEndIndex);
	if (IsClosingLoop) {
		if (CheckNeedLoop())
		{
			float ScrollOrientation = CurrentOffset - DesiredScrollOffset;
			if (ScrollOrientation > 0 && ItemStartIndex >= ItemCount) {
				CurrentOffset = CurrentOffset - GetRealContentSize(ItemCount);
				SetScrollOffset(CurrentOffset);
				GetBeginEndIndex(CurrentOffset, ItemStartIndex, ItemEndIndex);
				//静默切到另一组时，也需要重新更新动画的目标
				if (TargetOffset != -2000)
				{
					MoveTargetIndex = MoveTargetIndex - ItemCount;
					TargetOffset = GetMoveTargetOffsetValue(MoveTargetIndex);
				}
			}
			else if (ScrollOrientation <= 0 && ItemStartIndex <= 0 && CurrentOffset <= 0) {
				float TempOffset = CurrentOffset + GetRealContentSize(ItemCount);
				float ContantSize = GetContentSize(ItemCount);
				float CurrentViewSize = GetViewSize().Y;
				//防止超过最底部
				if (TempOffset <= ContantSize - CurrentViewSize)
				{
					CurrentOffset = CurrentOffset + GetRealContentSize(ItemCount);
					SetScrollOffset(CurrentOffset);
					GetBeginEndIndex(CurrentOffset, ItemStartIndex, ItemEndIndex);
					//静默切到另一组时，也需要重新更新动画的目标
					if (TargetOffset != -2000)
					{
						MoveTargetIndex = MoveTargetIndex + ItemCount;
						TargetOffset = GetMoveTargetOffsetValue(MoveTargetIndex);
						//NEON_UE_LOG(this, LogNeonUI, Warning, TEXT("NewTargetOffset, %f"), TargetOffset);
					}
				}
			}
			if (preEndIndex != ItemEndIndex)
			{
				RefreshItemEndIndex(ItemEndIndex);
			}

			if (preEndIndex != ItemEndIndex || preStartIndex != ItemStartIndex)
			{
				RefreshItemIndexChange(ItemStartIndex, ItemEndIndex);
			}
			// 回收的时候需要判断是不是只是因为循环而换了index，这种情况下，重新require一次，保证用同一个item
			int32 realStartIndex = ItemStartIndex % ItemCount;
			int32 realEndIndex = ItemEndIndex % ItemCount;
			NEON_UE_LOG(this, LogNeonUI, Log, TEXT("UserScrolled IsClosingLoop , %d, %d, %d, %d"), ItemStartIndex, ItemEndIndex, realStartIndex, realEndIndex);
			// 回收头部Item
			for (int32 i = std::min(ItemStartIndex, preEndIndex + 1) - 1; i >= preStartIndex; i--)
			{
				ReleaseItem(i);

				//后续还会用这个item，直接继续使用
				int32 LogicIndex = i % ItemCount;
				// 0 [logicStart ... loigcEnd] ItemCount
				if (LogicIndex >= realStartIndex && LogicIndex <= realEndIndex)
				{
					int32 LoopNewItemIndex = (i + ItemCount) % (ItemCount * 2);
					//NEON_UE_LOG(this, LogNeonUI, Log, TEXT("LoopNewItemIndex1, %d, %d, %d"), i, LogicIndex, LoopNewItemIndex);
					RequireOneWidget(LoopNewItemIndex);
				}
				// [logicStart ... ItemCount] 0 ... loigcEnd
				else if ( LogicIndex >= realStartIndex && LogicIndex <= ItemCount)
				{
					int32 LoopNewItemIndex = (i + ItemCount) % (ItemCount * 2);
					//NEON_UE_LOG(this, LogNeonUI, Log, TEXT("LoopNewItemIndex2, %d, %d, %d"), i, LogicIndex, LoopNewItemIndex);
					RequireOneWidget(LoopNewItemIndex);
				}
				// logicStart ... ItemCount [0 ... loigcEnd]
				else if ( LogicIndex <= realEndIndex && LogicIndex >= 0){
					int32 LoopNewItemIndex = (i + ItemCount) % (ItemCount * 2);
					//NEON_UE_LOG(this, LogNeonUI, Log, TEXT("LoopNewItemIndex3, %d, %d, %d"), i, LogicIndex, LoopNewItemIndex);
					RequireOneWidget(LoopNewItemIndex);
				}
			}
			// 回收尾部Item
			for (int32 i = preEndIndex; i >= std::max(ItemEndIndex + 1, preStartIndex); i--)
			{
				ReleaseItem(i);
				
				//后续还会用这个item，直接继续使用
				int32 LogicIndex = i % ItemCount;
				// 0 [logicStart ... loigcEnd] ItemCount
				if (LogicIndex >= realStartIndex && LogicIndex <= realEndIndex)
				{
					int32 LoopNewItemIndex = (i + ItemCount) % (ItemCount * 2);
					//NEON_UE_LOG(this, LogNeonUI, Log, TEXT("LoopNewItemIndex1, %d, %d, %d"), i, LogicIndex, LoopNewItemIndex);
					RequireOneWidget(LoopNewItemIndex);
				}
				// [logicStart ... ItemCount] 0 ... loigcEnd
				else if ( LogicIndex >= realStartIndex && LogicIndex <= ItemCount)
				{
					int32 LoopNewItemIndex = (i + ItemCount) % (ItemCount * 2);
					//NEON_UE_LOG(this, LogNeonUI, Log, TEXT("LoopNewItemIndex2, %d, %d, %d"), i, LogicIndex, LoopNewItemIndex);
					RequireOneWidget(LoopNewItemIndex);
				}
				// logicStart ... ItemCount [0 ... loigcEnd]
				else if ( LogicIndex <= realEndIndex && LogicIndex >= 0){
					int32 LoopNewItemIndex = (i + ItemCount) % (ItemCount * 2);
					//NEON_UE_LOG(this, LogNeonUI, Log, TEXT("LoopNewItemIndex3, %d, %d, %d"), i, LogicIndex, LoopNewItemIndex);
					RequireOneWidget(LoopNewItemIndex);
				}
			}
			// 刷新头部Item
			for (int32 i = std::max(ItemStartIndex, 0); i < std::min(preStartIndex, ItemEndIndex + 1); i++)
			{
				RequireOneWidget(i);
			}
			// 刷新尾部Item
			int32 tailCount = ItemCount;
			if (IsClosingLoop) tailCount = ItemCount * 2;
			for (int32 i = std::max(preEndIndex + 1, ItemStartIndex); i < std::min(ItemEndIndex + 1, tailCount); i++)
			{
				RequireOneWidget(i);
			}
			//把位置信息同步到UMG
			DesiredScrollOffset = CurrentOffset;
			return;
		}
	}
	/*int preViewPortEndIndex = ViewPortEndIndex;
	ViewPortEndIndex = GetViewPortEndIndex(CurrentOffset);

	UE_LOG(LoopScrollBox, Log, TEXT(" ULoopScrollBox::UserScrolled CurrentOffset=%f, ItemStartIndex=%d, ItemEndIndex=%d, ViewPortEndIndex = %d"),
		CurrentOffset, ItemStartIndex, ItemEndIndex, ViewPortEndIndex);
	*/

	if (preEndIndex != ItemEndIndex)
	{
		RefreshItemEndIndex(ItemEndIndex);
	}

	if (preEndIndex != ItemEndIndex || preStartIndex != ItemStartIndex)
	{
		RefreshItemIndexChange(ItemStartIndex, ItemEndIndex);
	}
	// 回收头部Item
	// for (int32 i = preStartIndex; i < std::min(ItemStartIndex, preEndIndex + 1); i++)
	// {
	// 	ReleaseItem(i);
	// }
	
	
	// 回收头部Item
	for (int32 i = std::min(ItemStartIndex, preEndIndex + 1) - 1; i >= preStartIndex; i--)
	{
		ReleaseItem(i);
	}

	// 回收尾部Item
	// for (int32 i = std::max(ItemEndIndex + 1, preStartIndex); i <= preEndIndex; i++)
	// {
	// 	ReleaseItem(i);
	// }
	// 回收尾部Item
	for (int32 i = preEndIndex; i >= std::max(ItemEndIndex + 1, preStartIndex); i--)
	{
		ReleaseItem(i);
	}
	
	// 刷新头部Item
	for (int32 i = std::max(ItemStartIndex, 0); i < std::min(preStartIndex, ItemEndIndex + 1); i++)
	{
		RequireOneWidget(i);
	}

	// 刷新尾部Item
	int32 tailCount = ItemCount;
	for (int32 i = std::max(preEndIndex + 1, ItemStartIndex); i < std::min(ItemEndIndex + 1, tailCount); i++)
	{
		RequireOneWidget(i);
	}

	//把位置信息同步到UMG
	DesiredScrollOffset = CurrentOffset;
}

int32 UScrollViewBase::GetWidgetIndex(UWidget* Item)
{
	for (auto& Iter: CurrentItems)
	{
		auto& WidgetProxy = Iter.Value;
		if (WidgetProxy.GetWidget() == Item)
		{
			return Iter.Key;
		}
	}

	return -1; // Invalid Index
}

UWidget* UScrollViewBase::GetIndexOfWidget(int32 Index)
{
	auto* Item = CurrentItems.Find(Index);
	if (Item)
	{
		return Item->GetWidget();
	}

	return nullptr;
}

TSharedRef<SWidget> UScrollViewBase::RebuildWidget()
{
	if (!CanvasPanel)
	{
		auto ScrollBoxPanel = (UCanvasPanel*)NewObject<UWidget>(this, UCanvasPanel::StaticClass(), CanvasPanelBGName, EObjectFlags::RF_Transactional);
		AddChild(ScrollBoxPanel);

		CanvasPanel = (UCanvasPanel*)NewObject<UWidget>(this, UCanvasPanel::StaticClass(), CanvasPanelName, EObjectFlags::RF_Transactional);
		ScrollBoxPanel->AddChild(CanvasPanel);
		
		OnUserScrolled.Clear();
		OnUserScrolled.AddDynamic(this, &UScrollViewBase::UserScrolled);

#if WITH_EDITORONLY_DATA
		if (IsDesignTime() && ItemType != nullptr && DesignItemCount != 0)
		{
			ItemCount = DesignItemCount;
		}
#endif
		
	}

	return Super::RebuildWidget();
}

/////////////////////////////////////////////////////

#undef LOCTEXT_NAMESPACE
