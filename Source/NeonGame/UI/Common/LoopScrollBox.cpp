#include "LoopScrollBox.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include <algorithm>
#include "Containers/Ticker.h"
#include "Components/SizeBoxSlot.h"
#include "Tools/NeonLogSetting.h"

DEFINE_LOG_CATEGORY_STATIC(LoopScrollBox, Log, All);

ULoopScrollBox::ULoopScrollBox(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

void ULoopScrollBox::ScrollToItem(int32 Index)
{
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

	Offset = FMath::Clamp(Offset, 0.0f, std::max(ContantSize - ViewOffset, 0.0f));
	SetScrollOffset(Offset);
	UserScrolled(Offset);
}

void ULoopScrollBox::ScrollToEndItem(int32 Index)
{
	if (!bViewSizeInit)
	{
		ScrollToIndex = Index;
		return; 
	}

	if (Index > ItemStartIndex && Index < ItemEndIndex - 1)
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
	if (Offset > 0)
	{
		Offset = FMath::Clamp(Offset, 0.0f, std::max(ContantSize - ViewOffset, 0.0f));
		SetScrollOffset(Offset);
		UserScrolled(Offset);
	}
}

void ULoopScrollBox::SetItemSizes(TArray<int32> itemSizes)
{
	//if (itemSizes.Num() != ItemCount)
	//	UE_LOG(LoopScrollBox, Error, TEXT("Error => ULoopScrollBox::SetItemSizes itemSizes.Num()=%f, ItemCount=%f"), itemSizes.Num(), ItemCount);

	//ViewPortEndIndex = 0;
	IsMutableItemSize = true;
	MutableTotaleSize = 0;
	MutableItemSizes.Empty();
	for (int32 i = 0; i< itemSizes.Num(); i++)
	{
		FMutableItemSize mItemSize;
		mItemSize.Index = i;
		mItemSize.Size = itemSizes[i];
		mItemSize.Up2TopSize = MutableTotaleSize;		
		MutableItemSizes.Add(mItemSize);
		MutableTotaleSize += mItemSize.Size;
		if (mItemSize.Size > MutableMaxItemSize)
			MutableMaxItemSize = mItemSize.Size;
	}
}

void ULoopScrollBox::SetMoveSpeed(float InMoveSpeed)
{
	PerOffset = InMoveSpeed;
}

void ULoopScrollBox::SetMoveToIndex(int32 Index, int Speed)
{
	if (IsClosingLoop && CheckNeedLoop())
	{
		//双倍Index对使用者是透明的，此处需要判断怎么更近
		if (FMath::Abs(Index - ItemStartIndex) >= FMath::Abs(Index + ItemCount - ItemStartIndex))
		{
			Index = Index + ItemCount ;
		}
		TargetOffset = GetItemOffset(Index);
		MoveTargetIndex = Index;
	}else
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

	PerOffset = 0;
	MoveSpeed = Speed;
}

void ULoopScrollBox::ResetMoveToAnim()
{
	TargetOffset = - 2000;
	PerOffset = 0;
	MoveSpeed = 0;
}

float ULoopScrollBox::GetContentSize(int32 Count) const
{
	float TotalPadding = 2 * GetNavigationScrollPadding();
	if (Count > 0)
	{
		TotalPadding -= Padding;
	}

	if (IsMutableItemSize)
	{
		return MutableTotaleSize + Padding * Count + TotalPadding;
	}
	else {
		float ContentSize = (ItemSize + Padding) * Count + TotalPadding;
		if (IsClosingLoop) {
			if (GetOrientation() == EOrientation::Orient_Vertical) {
				if (ContentSize >= ViewSize.Y) {
					ContentSize = (ItemSize + Padding) * Count * 2 + TotalPadding;
				}
			}
			else {
				if (ContentSize >= ViewSize.X) {
					ContentSize = (ItemSize + Padding) * Count * 2 + TotalPadding;
				}
			}
		}
		return ContentSize;
	}
}

float ULoopScrollBox::GetRealContentSize(int32 Count) const
{
	float TotalPadding = 2 * GetNavigationScrollPadding();
	if (Count > 0)
	{
		TotalPadding -= Padding;
	}

	//进行偏移的时候，移动到中间位置，是多一个padding的
	if (IsMutableItemSize)
	{
		return MutableTotaleSize + Padding * Count + TotalPadding + Padding;
	}
	else {
		float ContentSize = (ItemSize + Padding) * Count + TotalPadding + Padding;
		return ContentSize;
	}
}

bool ULoopScrollBox::CheckNeedLoop()
{
	if (IsClosingLoop) {
		float ContentSize = GetRealContentSize(ItemCount) - Padding;
		FVector2D CurViewSize = GetViewSize();
		if (GetOrientation() == EOrientation::Orient_Vertical) {
			if (ContentSize >= CurViewSize.Y) {
				return true;
			}
			return false;
		}
		else {
			if (ContentSize >= CurViewSize.X) {
				return true;
			}
			return false;
		}
	}else
	{
		return false;
	}
}

float ULoopScrollBox::GetMoveTargetOffsetValue(int32 Index)
{
	return GetItemOffset(Index);	
}

float ULoopScrollBox::GetMaxScroll()
{
	float MaxScroll = 0;
	UCanvasPanelSlot* PanelSlot = Cast<UCanvasPanelSlot>(CanvasPanel->Slot);
	if(PanelSlot)
	{
		if (GetOrientation() == EOrientation::Orient_Vertical)
		{
			MaxScroll = GetContentSize(ItemCount) - (bUseTempInitSize ? TempInitSize.Y : ViewSize.Y);
		}
		else
		{
			MaxScroll = GetContentSize(ItemCount) - (bUseTempInitSize ? TempInitSize.X : ViewSize.X);
		}
	}
	//NEON_UE_LOG(this, LogNeonUI, Log, TEXT("ULoopScrollBox::GetMaxScroll %f"), ViewSize.Y);
	return std::max(MaxScroll, 0.0f);
}

int32 ULoopScrollBox::GetBeginIndex(float Offset) 
{
	float ScrollOffset = Offset - GetNavigationScrollPadding();
	ScrollOffset = std::max(ScrollOffset, 0.0f);

	int32 Index = 0;

	if (IsMutableItemSize)
		Index = GetMutableIndex(ScrollOffset, true);
	else
		Index = FMath::FloorToInt(ScrollOffset / (ItemSize + Padding));		
	
	if (IsClosingLoop) {
		if (CheckNeedLoop())
		{
			Index = std::max(0, std::min(Index, ItemCount * 2 - 1));
		}else
		{
			Index = std::max(0, std::min(Index, ItemCount - 1));
		}
	}
	else {
		Index = std::max(0, std::min(Index, ItemCount - 1));
	}
	return Index;
}

int32 ULoopScrollBox::GetBeginIndexExtern()
{
	return GetBeginIndex(GetScrollOffset());
}

int32 ULoopScrollBox::GetEndIndexExtern()
{
	return GetEndIndex(GetScrollOffset());
}

int32 ULoopScrollBox::GetEndIndex(float Offset) 
{
	float ScrollOffset = Offset - GetNavigationScrollPadding();

	int32 Index = 0;
	float View = 0;
	if (GetOrientation() == EOrientation::Orient_Vertical)
	{
		View = GetViewSize().Y;
		if(bUseTempInitSize)
		{
			View = TempInitSize.Y;
		}
	}
	else
	{
		View = GetViewSize().X;
		if (bUseTempInitSize)
		{
			View = TempInitSize.X;
		}
	}

	if (IsMutableItemSize)
		Index = GetMutableIndex(ScrollOffset + View, false);
	else
		Index = FMath::CeilToInt((ScrollOffset + View) / (ItemSize + Padding)) - 1;

	if (AlwaysLoadItemNum > 0)
	{
		Index = std::max(Index, AlwaysLoadItemNum);
	}
	if (IsClosingLoop) {
		if (CheckNeedLoop())
		{
			Index = std::max(0, std::min(Index, ItemCount * 2 - 1));
		}else
		{
			Index = std::max(0, std::min(Index, ItemCount - 1));
		}
	}
	else {
		Index = std::max(0, std::min(Index, ItemCount - 1));
	}
	//Index = std::max(0, std::min(Index, ItemCount - 1));
	return Index;
}

int32 ULoopScrollBox::GetMutableIndex(float Offset, bool BeginOrEnd) const
{
	if (Offset <= 0 || ItemCount <= 0)
	{
		return 0;
	}

	const int32 LastIndex = ItemCount - 1;
	if (LastIndex >= MutableItemSizes.Num())
	{
		return 0;
	}

	const FMutableItemSize& LastMutableItemSize = MutableItemSizes[LastIndex];
	if (Offset >= LastMutableItemSize.Up2TopSize + Padding * (LastIndex - 1))
	{
		return LastIndex;	
	}

	int32 startIndex = FMath::FloorToInt(Offset / (MutableMaxItemSize + Padding));
	for (int32 i = startIndex; i< ItemCount; i++)
	{
		if (BeginOrEnd)
		{
			if (Offset < (MutableItemSizes[i].Up2TopSize + Padding * FMath::Max(0, i-1)))
			{
				return i - 1;
			}
		}
		else
		{
			if (Offset <= (MutableItemSizes[i].Up2TopSize + MutableItemSizes[i].Size + Padding * i))
			{
				return i;
			}
		}		
	}
	return 0;
}

/*int32 ULoopScrollBox::GetViewPortEndIndex(float Offset)
{
	float ScrollOffset = Offset - NavigationScrollPadding;

	int32 Index = 0;
	float View = 0;
	if (Orientation == EOrientation::Orient_Vertical)
	{
		View = GetViewSize().Y;
		if (bUseTempInitSize)
		{
			View = TempInitSize.Y;
		}
	}
	else
	{
		View = GetViewSize().X;
		if (bUseTempInitSize)
		{
			View = TempInitSize.X;
		}
	}

	if (IsMutableItemSize)
		Index = GetMutableViewPortIndex(ScrollOffset + View, false);
	else
		Index = FMath::CeilToInt((ScrollOffset + View) / (ItemSize + Padding)) - 1;

	Index = std::min(Index, ItemCount - 1);
	return Index;
}

int32 ULoopScrollBox::GetMutableViewPortIndex(float Offset, bool BeginOrEnd) const
{
	if (Offset <= 0 || ItemCount <= 0)
		return 0;
	else if (Offset >= MutableItemSizes[ItemCount - 1].Up2TopSize + Padding * (ItemCount - 1))
		return ItemCount - 1;

	int32 startIndex = FMath::FloorToInt(Offset / (MutableMaxItemSize + Padding));
	for (int32 i = startIndex; i < ItemCount; i++)
	{
		if (Offset < (MutableItemSizes[i].Up2TopSize + MutableItemSizes[i].Size + Padding * i))
		{
			return BeginOrEnd ? (i - 1) : i;
		}
	}
	return 0;
}
*/

void ULoopScrollBox::SetItemOffset(int32 Index)
{
	WidgetProxy* WidgetPtr = CurrentItems.Find(Index);
	if (!WidgetPtr)
	{
		return;
	}
	auto Widget = CurrentItems[Index].GetWidget();;
	if (!Widget)
	{
		return;
	}

	UCanvasPanelSlot* PanelSlot = Cast<UCanvasPanelSlot>(Widget->Slot);

	FMargin Margin;
	if (GetOrientation() == EOrientation::Orient_Vertical)
	{
		Margin.Left = 0.0f;
		Margin.Top = GetItemOffset(Index);
		Margin.Right = 0.0f;
		Margin.Bottom = ItemSize;
		if (IsMutableItemSize)
		{
			if (Index < MutableItemSizes.Num())
			{
				Margin.Bottom = MutableItemSizes[Index].Size;
			}
		}
	}
	else
	{
		Margin.Left = GetItemOffset(Index);
		Margin.Top = 0.0f;
		Margin.Right = ItemSize;
		Margin.Bottom = 0.0f;
		if (IsMutableItemSize)
		{
			if (Index < MutableItemSizes.Num())
			{
				Margin.Right = MutableItemSizes[Index].Size;
			}
		}
	}
	if (PanelSlot) {
		PanelSlot->SetOffsets(Margin);
	}
	if (IsDebugLog)
	{
		if (IsMutableItemSize)
		{
			//if (Index < MutableItemSizes.Num())
				//UE_LOG(LoopScrollBox, Warning, TEXT(" ULoopScrollBox::SetItemOffset Index=%d, Left=%f, Right=%f (%d, %f)  %s"), 
			//Index, Margin.Left, Margin.Right, MutableItemSizes[Index].Size, (MutableItemSizes[Index].Up2TopSize + Padding * Index), IsMutableItemSize?TEXT("True"):TEXT("False"));
		}else
		{
			//UE_LOG(LoopScrollBox, Warning, TEXT(" ULoopScrollBox::SetItemOffset Index=%d, Left=%f, Top=%f, Right=%f, Bottom=%f"), 
			//Index, Margin.Left, Margin.Top, Margin.Right, Margin.Bottom);
		}
		
	}
}


float ULoopScrollBox::GetItemOffset(int32 Index)
{
	if (IsMutableItemSize)
	{
		Index = FMath::Clamp(Index, 0, MutableItemSizes.Num() - 1);
		if (MutableItemSizes.Num() <= 0) { return 0; }
		return MutableItemSizes[Index].Up2TopSize + Padding * Index + GetNavigationScrollPadding();
	}
	else
	{
		return (ItemSize + Padding) * Index + GetNavigationScrollPadding();
	}
}

bool ULoopScrollBox::GetIsMutableItemSize()
{
	return IsMutableItemSize;
}

void ULoopScrollBox::SetInitSize(FVector2D size)
{
	ViewSize = size;
	UCanvasPanelSlot* ScrollSlot = Cast<UCanvasPanelSlot>(this->Slot);
	if (ScrollSlot)
	{
		ScrollSlot->SetSize(size);
	}
}

void ULoopScrollBox::SetTempInitSize(FVector2D InTempInitSize, bool bInUseTempInitSize)
{
	TempInitSize = InTempInitSize;
	bUseTempInitSize = bInUseTempInitSize;
}

void ULoopScrollBox::SetViewPortSize(FVector2D size, bool bAutoSize)
{
	if (bAutoSize)
	{
		size = GetViewSize();
	}
	
	SetTempInitSize(size, true);

	float CurrentScrollOffset = std::min(GetScrollOffset(), GetMaxScroll());
	UserScrolled(CurrentScrollOffset);
}

bool ULoopScrollBox::SetItemCount(int32 Count)
{
	const bool ret = Super::SetItemCount(Count);

	if(bViewSizeInit)
	{
		const float ScrollOffset = std::min(GetScrollOffset(), GetMaxScroll());
		//if (IsMutableItemSize) { SetScrollOffset(ScrollOffset); }
		SetScrollOffset(ScrollOffset);
		UserScrolled(ScrollOffset);	
	}
	return ret;
}

bool ULoopScrollBox::UpdateScrollSize(int32 Count)
{
	return UpdateContentSize(Count);
}

bool ULoopScrollBox::GetTouchPanningCapture()
{
	return false;//MyScrollBox->GetTouchPanningCapture();
}

void ULoopScrollBox::SetScrollPosition(float Perc)
{
	Perc = FMath::Clamp(Perc, 0.0f, 1.0f);
	float maxScroll = GetMaxScroll();
	float curScroll = maxScroll * Perc;
	SetScrollOffset(curScroll);
	UserScrolled(curScroll);
}

void ULoopScrollBox::SetScrollDistance(float distance)
{
	SetScrollOffset(distance);
	UserScrolled(distance);
}

void ULoopScrollBox::UpdateAllItemPosition()
{
	for (int i = 0; i < CurrentItems.Num(); i++)
	{
		SetItemOffset(i);
	}

	
}


TSharedRef<SWidget> ULoopScrollBox::RebuildWidget()
{
	if (!CanvasPanel)
	{
#if WITH_EDITORONLY_DATA
		/*if (IsDesignTime() && ItemType != nullptr&&IsMutableItemSize && DesignMutableItemSize.Num() > 0)
		{
			SetItemSizes(DesignMutableItemSize);
		}*/
#endif

	}
	return Super::RebuildWidget();	
}

bool ULoopScrollBox::CheckItemInViewPort(int32 Index)
{
	int32 beginIndex = GetBeginIndexExtern();
	int32 endIndex = GetEndIndexExtern();
	if(Index >= beginIndex && Index <= endIndex)
	{
		return true;
	}
	else
	{
		return false;
	}
}