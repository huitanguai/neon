// Fill out your copyright notice in the Description page of Project Settings.


#include "LoopScrollGrid.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include <algorithm>
#include "Tools/NeonLogSetting.h"

#define LOCTEXT_NAMESPACE "UMG"

ULoopScrollGrid::ULoopScrollGrid(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

void ULoopScrollGrid::AdaptItemSize(float WidgetWidth)
{
	if (this->bAdaptItemSize)
	{
		if (GridItemCount == 0)
		{
			GridItemCount = 1;
		}
		float const ItemSizeX = (WidgetWidth - this->Padding.X * (GridItemCount -1)) / GridItemCount;
		float const ItemSizeY = this->ItemSize.Y;
		this->ItemSize = FVector2D(ItemSizeX, ItemSizeY);
		NEON_UE_LOG(this, LogNeonUI, Verbose, TEXT("ULoopScrollGrid::AdaptItemSize %f, %f "), ItemSizeX, ItemSizeY);
	}
}

void ULoopScrollGrid::ScrollToItem(int32 Index)
{
	if (!bViewSizeInit)
	{
		ScrollToIndex = Index;
		return;
	}

	FVector2D ContantVector = GetGridContentSize(ItemCount);
	FVector2D CurrentViewSize = GetViewSize();
	float Offset = 0.0f;
	float ViewOffset = 0.0f;
	float ContantSize = 0.0f;

	FVector2D Offset2D = GetItemOffset(Index);
	if (Orientation == EOrientation::Orient_Vertical)
	{
		Offset = Index == 0 ? 0 : Offset2D.Y;
		ViewOffset = CurrentViewSize.Y;
		ContantSize = ContantVector.Y;
	}
	else
	{
		Offset = Index == 0 ? 0 : Offset2D.X;
		ViewOffset = CurrentViewSize.X;
		ContantSize = ContantVector.X;
	}

	Offset = FMath::Clamp(Offset, 0.0f, std::max(ContantSize - ViewOffset, 0.0f));
	SetScrollOffset(Offset);
	UserScrolled(Offset);
}

bool ULoopScrollGrid::UpdateContentSize(int32 Count)
{
	if (!bViewSizeInit)
	{
		return false;
	}

	UCanvasPanelSlot* PanelSlot = Cast<UCanvasPanelSlot>(CanvasPanel->Slot);
	check(PanelSlot != nullptr);

	FVector2D ContantSize = GetGridContentSize(Count);

	if (Orientation == EOrientation::Orient_Vertical)
	{
		PanelSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 0.0f));
	}
	else
	{
		PanelSlot->SetAnchors(FAnchors(0.0f, 0.0f, 0.0f, 1.0f));
	}
	PanelSlot->SetAnchors(FAnchors(0.0f, 0.0f, 0.0f, 0.0f));
	PanelSlot->SetOffsets(FMargin(0.0f, 0.0f, ContantSize.X, ContantSize.Y));
	return true;
}

void ULoopScrollGrid::SetScrollPosition(float Perc)
{
	Perc = FMath::Clamp(Perc, 0.0f, 1.0f);
	float maxScroll = GetMaxScroll();
	float curScroll = maxScroll * Perc;
	SetScrollOffset(curScroll);
	UserScrolled(curScroll);
}

float ULoopScrollGrid::GetMaxScroll()
{
	float MaxScroll = 0;
	UCanvasPanelSlot* PanelSlot = Cast<UCanvasPanelSlot>(CanvasPanel->Slot);
	if (PanelSlot)
	{
		if (Orientation == EOrientation::Orient_Vertical)
		{
			MaxScroll = GetGridContentSize(ItemCount).Y - ViewSize.Y;
		}
		else
		{
			MaxScroll = GetGridContentSize(ItemCount).X - ViewSize.X;
		}
	}
	return std::max(MaxScroll, 0.0f);
}

void ULoopScrollGrid::SetScrollDistance(float Distance)
{
	SetScrollOffset(Distance);
	UserScrolled(Distance);
}

FVector2D ULoopScrollGrid::GetGridContentSize(int32 Count)
{
	float TotalPadding = 2 * NavigationScrollPadding;
	float TempPadding = 0.0f;

	int32 OneLineCount = GetOneLineCount();
	int32 Line = FMath::CeilToInt(Count / (float)OneLineCount);
	Count = FMath::Min(Count, OneLineCount);
	if (Count > 0)
	{
		TotalPadding -= TempPadding;
	}

	FVector2D ContentSize;

	if (Orientation == EOrientation::Orient_Vertical)
	{
		ContentSize.X = ItemSize.X * Count + Padding.X * (Count - 1);
		ContentSize.Y = (ItemSize.Y * Line + Padding.Y * (Line - 1) ) + TotalPadding;
	}
	else
	{
		ContentSize.X = (ItemSize.X * Line + Padding.X * (Line - 1))  + TotalPadding;
		ContentSize.Y = ItemSize.Y * Count + Padding.Y * (Count - 1);
	}
	return ContentSize;
}

int32 ULoopScrollGrid::GetOneLineCount() const
{
	float LineWidth = 0.0f;
	float ItemWidth = 0.0f;
	float Width = 0.0f;

	if (Orientation == EOrientation::Orient_Vertical)
	{
		LineWidth = ViewSize.X;
		ItemWidth = ItemSize.X + Padding.X;
		Width = ItemSize.X;
	}
	else
	{
		LineWidth = ViewSize.Y;
		ItemWidth = ItemSize.Y + Padding.Y;
		Width = ItemSize.Y;
	}
	int32 LineCount = FMath::FloorToInt(LineWidth / ItemWidth);
	int32 TotalWidth = ItemWidth * LineCount + Width;
	if (LineWidth >= TotalWidth)
	{
		LineCount++;
	}

	//NEON_UE_LOG(this, LogNeonUI, Warning, TEXT("ULoopScrollGrid::GetOneLineCount, %f, %f, %d"), LineWidth, ItemWidth, LineCount);

	return std::max(LineCount, 1);
}

int32 ULoopScrollGrid::GetBeginIndex(float Offset)
{
	float ScrollOffset = Offset - NavigationScrollPadding;
	ScrollOffset = std::max(ScrollOffset, 0.0f);

	int32 Index = 0;
	float TempItemSize = 0.0f;
	float TempPadding = 0.0f;
	if (Orientation == EOrientation::Orient_Vertical)
	{
		TempItemSize = ItemSize.Y;
		TempPadding = Padding.Y;
	}
	else
	{
		TempItemSize = ItemSize.X;
		TempPadding = Padding.X;
	}

	Index = FMath::FloorToInt(ScrollOffset / (TempItemSize + TempPadding));

	Index *= GetOneLineCount();
	Index = std::min(Index, ItemCount - 1);

	return Index;
}

int32 ULoopScrollGrid::GetEndIndex(float Offset)
{
	float ScrollOffset = Offset - NavigationScrollPadding;

	int32 Index = 0;
	if (Orientation == EOrientation::Orient_Vertical)
	{
		float View = GetViewSize().Y;
		Index = FMath::CeilToInt((ScrollOffset + View) / (ItemSize.Y + Padding.Y));
	}
	else
	{
		float View = GetViewSize().X;
		Index = FMath::CeilToInt((ScrollOffset + View) / (ItemSize.X + Padding.X));
	}

	int32 LineCount = GetOneLineCount();
	Index = Index * GetOneLineCount() + LineCount - 1;
	Index = std::min(Index, ItemCount - 1);

	return Index;
}


void ULoopScrollGrid::SetItemOffset(int32 Index)
{
	auto Widget = CurrentItems[Index].GetWidget();
	if (!Widget)
	{
		return;
	}

	UCanvasPanelSlot* PanelSlot = Cast<UCanvasPanelSlot>(Widget->Slot);

	FVector2D ItemOffset = GetItemOffset(Index);
	PanelSlot->SetOffsets(FMargin(ItemOffset.X, ItemOffset.Y, ItemSize.X, ItemSize.Y));
}

FVector2D ULoopScrollGrid::GetItemOffset(int32 Index)
{
	int32 LineCount = GetOneLineCount();

	FVector2D Offset;
	int32 X = Index % LineCount;
	int32 Y = FMath::FloorToInt(Index / (float)LineCount);
	if (Orientation == EOrientation::Orient_Vertical)
	{
		Offset.X = (ItemSize.X + Padding.X) * X;
		Offset.Y = (ItemSize.Y + Padding.Y) * Y + NavigationScrollPadding;
	}
	else
	{
		Offset.X = (ItemSize.X + Padding.X) * Y + NavigationScrollPadding;
		Offset.Y = (ItemSize.Y + Padding.Y) * X;
	}

	return Offset;
}

bool ULoopScrollGrid::PreventScrollOutOfSize(bool bScroll)
{
	FVector2D ContantSize = GetGridContentSize(ItemCount);
	FVector2D CurrentViewSize = GetViewSize();
	float ViewOffset = 0.0f;
	float ItemHalfLength = 0.f;
	if (Orientation == EOrientation::Orient_Vertical)
	{
		ViewOffset = ContantSize.Y - CurrentViewSize.Y;
		ItemHalfLength = .5f * ItemSize.Y;
	}
	else
	{
		ViewOffset = ContantSize.X - CurrentViewSize.X;
		ItemHalfLength = .5f * ItemSize.X;
	}

	int32 BeginIndex, EndIndex;
	GetBeginEndIndex(GetScrollOffset(), BeginIndex, EndIndex);

	float CurrentScrollOffset = GetScrollOffset();
	if ((CurrentScrollOffset > ViewOffset + ItemHalfLength) || (ItemStartIndex != BeginIndex || ItemEndIndex != EndIndex))
	{
		CurrentScrollOffset = FMath::Clamp(CurrentScrollOffset, 0.0f, std::max(ViewOffset, 0.0f));
		SetScrollOffset(CurrentScrollOffset);

		if (bScroll)
		{
			ScrollToItem(BeginIndex);
		}
		return true;
	}

	return false;
}

UWidget* ULoopScrollGrid::CreateWidget()
{
	UWidget* Widget = ConstructWidget<UWidget>(ItemType);
	check(Widget);
	CanvasPanel->AddChild(Widget);

	UCanvasPanelSlot* PanelSlot = Cast<UCanvasPanelSlot>(Widget->Slot);
	check(PanelSlot != nullptr);
	PanelSlot->SetAnchors(FAnchors());

	return Widget;
}

void ULoopScrollGrid::Tick()
{
	int32 LastCount1 = GetOneLineCount();
	FVector2D lastViewSize = ViewSize;
	Super::Tick();

	if(bAdaptItemSize)
	{
		if (ViewSize != lastViewSize)
		{
			FVector2D GridSize = this->GetCachedGeometry().GetLocalSize();
			this->AdaptItemSize(GridSize.X);
			this->SetItemCount(ItemCount);
		}
	}
	
	//如果每一行列的数量发生变化
	int32 LastCount2 = GetOneLineCount();
	if (bViewSizeInit)
	{
		if (LastCount1 != LastCount2)
		{
			NEON_UE_LOG(this, LogNeonUI, Log, TEXT("ULoopScrollGrid::Tick, %d, %d"), LastCount1, LastCount2);
			for (auto Iter = CurrentItems.CreateConstIterator(); Iter; ++Iter)
			{
				int32 Index = Iter.Key();
				SetItemOffset(Index);
			}
		}
	}
	
	if (m_bGridAnimationIng)
	{
		if (MyScrollBox.IsValid())
		{
			if (m_bWaitScrollEnd)
			{
				//滑动方向和靠向一致的话
				//获取当前滚动视图的坐标偏移
				float curScrollOffset = GetScrollOffset();

				//没有滑动了，开始复位
				//计算当前看到的最近的格子
				int toindex = GetBeginIndex(curScrollOffset + (ItemSize.X + Padding.X) / 2);
				FVector2D ContantSize = GetGridContentSize(ItemCount);
				FVector2D CurrentViewSize = GetViewSize();

				float Offset = 0.0f;
				float ViewOffset = 0.0f;

				FVector2D Offset2D = GetItemOffset(toindex);
				if (Orientation == EOrientation::Orient_Vertical)
				{
					Offset = toindex == 0 ? 0 : Offset2D.Y;
					ViewOffset = CurrentViewSize.Y;
					Offset = FMath::Clamp(Offset, 0.0f, FMath::Max(ContantSize.Y - ViewOffset, 0.0f));
				}
				else
				{
					Offset = toindex == 0 ? 0 : Offset2D.X;
					ViewOffset = CurrentViewSize.X;
					Offset = FMath::Clamp(Offset, 0.0f, FMath::Max(ContantSize.X - ViewOffset, 0.0f));
				}
				
				float toScrollOffset = Offset;

				if ((curScrollOffset - m_preScrollOffset > 0 && toScrollOffset - curScrollOffset > 0)
					|| (curScrollOffset - m_preScrollOffset < 0 && toScrollOffset - curScrollOffset < 0)
					|| MyScrollBox->ComputeVolatility() == false)
				{
					//滑动停止了
					m_bWaitScrollEnd = false;

					//没有滑动了，开始复位
					//起始位置
					m_fromScrollOffset = curScrollOffset;
					m_toScrollOffset = Offset;
					m_curScrollOffset = curScrollOffset;

					MyScrollBox->EndInertialScrolling();
				}
			}
			else
			{
				//计算复位动画
				float offset = 0;
				if (m_curScrollOffset > m_toScrollOffset)
				{
					offset = m_curScrollOffset - 20;
					if (offset < m_toScrollOffset)
					{
						offset = m_toScrollOffset;
					}
				}
				else
				{
					offset = m_curScrollOffset + 20;
					if (offset > m_toScrollOffset)
					{
						offset = m_toScrollOffset;
					}
				}
				if (fabs(offset - m_curScrollOffset) < 1)
				{
					m_bGridAnimationIng = false;
					return;
				}
				m_curScrollOffset = offset;
				SetScrollOffset(offset);
				UserScrolled(offset);
			}
		}
	}
	//上一帧位移
	m_preScrollOffset = GetScrollOffset();
}
void ULoopScrollGrid::OnTouchStarted()
{
	if (bAlignGrid)
	{
		m_bGridAnimationIng = false;
	}
}
void ULoopScrollGrid::OnTouchEnded()
{
	if (bAlignGrid)
	{
		if (bAlignAnimation)
		{
			//有滚动动画，启动动画
			m_bGridAnimationIng = true;
			m_bWaitScrollEnd = true;
		}
		else
		{
			//获取当前滚动视图的坐标偏移
			float curScrollOffset = GetScrollOffset();
			//计算当前看到的最近的格子
			int toindex = GetBeginIndex(curScrollOffset + (ItemSize.X + Padding.X) / 2);

			//没有动画，直接设置位置
			MyScrollBox->EndInertialScrolling();
			ScrollToItem(toindex);
		}
	}
}

/////////////////////////////////////////////////////

#undef LOCTEXT_NAMESPACE