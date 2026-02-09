// SMontageClipsPanel.cpp

#include "SMontageClipsPanel.h"

#include "Animation/AnimMontage.h"
#include "Input/Events.h"
#include "Input/Reply.h"
#include "Rendering/DrawElements.h"
#include "Styling/AppStyle.h"
#include "Framework/Application/SlateApplication.h"

void SMontageClipsPanel::Construct(const FArguments& InArgs)
{
	ClipsPtr     = InArgs._Clips;
	ViewStart    = InArgs._ViewStart;
	ViewEnd      = InArgs._ViewEnd;
	CurrentTime  = InArgs._CurrentTime;
	OnClipClicked = InArgs._OnClipClicked;
	OnClipsChanged = InArgs._OnClipsChanged;
	bDraggingClip = false;
	DraggingClip.Reset();
	DragGrabOffsetSeconds = 0.f;

	ChildSlot
	[
		SNullWidget::NullWidget
	];
}

double SMontageClipsPanel::XToTimeSeconds(const FVector2D& PanelSize, double LocalX) const
{
	const double Start = ViewStart.Get();
	const double End   = ViewEnd.Get();
	const double Range = FMath::Max(End - Start, 0.001);

	const double Alpha = FMath::Clamp(LocalX / FMath::Max(PanelSize.X, 1.0), 0.0, 1.0);
	return Start + Alpha * Range;
}

TSharedPtr<FPreviewMontageClip> SMontageClipsPanel::HitTestClip(
	const FGeometry& MyGeometry,
	const FVector2D& LocalPos,
	int32& OutRowIndex) const
{
	OutRowIndex = INDEX_NONE;

	if (!ClipsPtr) return nullptr;

	const FVector2D Size = MyGeometry.GetLocalSize();

	const double Start = ViewStart.Get();
	const double End   = ViewEnd.Get();
	const double Range = FMath::Max(End - Start, 0.001);

	int32 Index = 0;
	for (const TSharedPtr<FPreviewMontageClip>& Clip : *ClipsPtr)
	{
		if (!Clip.IsValid() || !Clip->Montage.IsValid())
		{
			++Index;
			continue;
		}

		const double ClipStart = Clip->StartTime;
		const double ClipEnd   = Clip->StartTime + Clip->Duration;

		const double LocalStartX = (ClipStart - Start) / Range * Size.X;
		const double LocalEndX   = (ClipEnd   - Start) / Range * Size.X;

		const float X0 = (float)FMath::Clamp(LocalStartX, 0.0, (double)Size.X);
		const float X1 = (float)FMath::Clamp(LocalEndX,   0.0, (double)Size.X);
		const float Y0 = 4.f + Index * 22.f;
		const float H  = 18.f;

		const FSlateRect Rect(X0, Y0, X1, Y0 + H);
		if (Rect.ContainsPoint(LocalPos))
		{
			OutRowIndex = Index;
			return Clip;
		}

		++Index;
	}

	return nullptr;
}

int32 SMontageClipsPanel::OnPaint(
	const FPaintArgs& Args,
	const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements,
	int32 LayerId,
	const FWidgetStyle& InWidgetStyle,
	bool bParentEnabled) const
{
	const bool bEnabled = ShouldBeEnabled(bParentEnabled);
	const ESlateDrawEffect DrawEffects = bEnabled ? ESlateDrawEffect::None : ESlateDrawEffect::DisabledEffect;

	const FVector2D Size = AllottedGeometry.GetLocalSize();
	const double Start = ViewStart.Get();
	const double End   = ViewEnd.Get();
	const double Range = FMath::Max(End - Start, 0.001);

	// 背景
	const FSlateBrush* BackgroundBrush = FAppStyle::GetBrush("Graph.Panel.SolidBackground");
	FSlateDrawElement::MakeBox(
		OutDrawElements,
		LayerId++,
		AllottedGeometry.ToPaintGeometry(),
		BackgroundBrush,
		DrawEffects,
		FLinearColor(0.03f, 0.03f, 0.03f, 1.f));

	// clips
	if (ClipsPtr && ClipsPtr->Num() > 0)
	{
		int32 Index = 0;
		for (const TSharedPtr<FPreviewMontageClip>& Clip : *ClipsPtr)
		{
			if (!Clip.IsValid() || !Clip->Montage.IsValid())
			{
				++Index;
				continue;
			}

			const double ClipStart = Clip->StartTime;
			const double ClipEnd   = Clip->StartTime + Clip->Duration;

			const double LocalStart = (ClipStart - Start) / Range * Size.X;
			const double LocalEnd   = (ClipEnd   - Start) / Range * Size.X;

			if (LocalEnd <= 0.0 || LocalStart >= Size.X)
			{
				++Index;
				continue;
			}

			const float X0 = (float)FMath::Clamp(LocalStart, 0.0, (double)Size.X);
			const float X1 = (float)FMath::Clamp(LocalEnd,   0.0, (double)Size.X);
			const float Y0 = 4.f + Index * 22.f;
			const float Height = 18.f;

			const FVector2D BarPos(X0, Y0);
			const FVector2D BarSize(FMath::Max(8.f, X1 - X0), Height);

			const FSlateBrush* SegmentBrush = FAppStyle::GetBrush("Sequencer.Section.BackgroundTint");

			const FLinearColor BaseColor(
				0.1f + 0.2f * (Index % 3),
				0.4f + 0.15f * (Index % 5),
				0.6f,
				1.f);

			const FLinearColor DrawColor = Clip->bSelected ? BaseColor * 1.25f : BaseColor;

			// main box
			FSlateDrawElement::MakeBox(
				OutDrawElements,
				LayerId,
				AllottedGeometry.ToPaintGeometry(BarSize, FSlateLayoutTransform(BarPos)),
				SegmentBrush,
				DrawEffects,
				DrawColor);

			// selected outline
			if (Clip->bSelected)
			{
				const FSlateBrush* WhiteBrush = FAppStyle::GetBrush("WhiteBrush");
				FSlateDrawElement::MakeBox(
					OutDrawElements,
					LayerId + 1,
					AllottedGeometry.ToPaintGeometry(BarSize, FSlateLayoutTransform(BarPos)),
					WhiteBrush,
					DrawEffects,
					FLinearColor(1.f, 1.f, 1.f, 0.6f));
			}

			// text
			const FSlateFontInfo Font = FAppStyle::GetFontStyle("NormalFont");
			const FString Label = Clip->Montage->GetName();

			FSlateDrawElement::MakeText(
				OutDrawElements,
				LayerId + 2,
				AllottedGeometry.ToPaintGeometry(
					BarSize,
					FSlateLayoutTransform(BarPos + FVector2D(2.f, 1.f))),
				Label,
				Font,
				DrawEffects,
				FLinearColor::White);

			++Index;
		}
	}

	// current time line
	const double CurTime = CurrentTime.Get();
	const double LocalX  = (CurTime - Start) / Range * Size.X;
	if (LocalX >= 0.0 && LocalX <= Size.X)
	{
		const FVector2D LineStart((float)LocalX, 0.f);
		const FVector2D LineEnd((float)LocalX, Size.Y);

		FSlateDrawElement::MakeLines(
			OutDrawElements,
			LayerId + 10,
			AllottedGeometry.ToPaintGeometry(),
			TArray<FVector2D>{ LineStart, LineEnd },
			DrawEffects,
			FLinearColor::Red,
			true,
			1.f);
	}

	return LayerId + 20;
}

FReply SMontageClipsPanel::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (MouseEvent.GetEffectingButton() != EKeys::LeftMouseButton)
	{
		return FReply::Unhandled();
	}

	const FVector2D LocalPos = MyGeometry.AbsoluteToLocal(MouseEvent.GetScreenSpacePosition());

	int32 RowIndex = INDEX_NONE;
	TSharedPtr<FPreviewMontageClip> HitClip = HitTestClip(MyGeometry, LocalPos, RowIndex);
	if (!HitClip.IsValid())
	{
		return FReply::Unhandled();
	}

	// 选中
	if (ClipsPtr)
	{
		for (auto& C : *ClipsPtr)
		{
			if (C.IsValid())
			{
				C->bSelected = (C == HitClip);
			}
		}
	}

	if (OnClipClicked.IsBound())
	{
		OnClipClicked.Execute(HitClip);
	}

	// 准备拖动：记录 grab offset（鼠标按下时刻 - ClipStart）
	const FVector2D Size = MyGeometry.GetLocalSize();
	const double TimeAtMouse = XToTimeSeconds(Size, LocalPos.X);

	DragGrabOffsetSeconds = (float)(TimeAtMouse - (double)HitClip->StartTime);
	DragGrabOffsetSeconds = FMath::Clamp(DragGrabOffsetSeconds, 0.f, HitClip->Duration);

	bDraggingClip = true;
	DraggingClip = HitClip;

	UE_LOG(LogTemp, Log, TEXT("[MBE_Clips] MouseDown: Clip=%s Start=%.3f GrabOffset=%.3f"),
		HitClip->Montage.IsValid() ? *HitClip->Montage->GetName() : TEXT("None"),
		HitClip->StartTime,
		DragGrabOffsetSeconds);

	return FReply::Handled().CaptureMouse(AsShared());
}

FReply SMontageClipsPanel::OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (!bDraggingClip || !DraggingClip.IsValid())
	{
		return FReply::Unhandled();
	}

	if (!HasMouseCapture())
	{
		return FReply::Unhandled();
	}

	const FVector2D LocalPos = MyGeometry.AbsoluteToLocal(MouseEvent.GetScreenSpacePosition());
	const FVector2D Size = MyGeometry.GetLocalSize();

	double TimeAtMouse = XToTimeSeconds(Size, LocalPos.X);

	// 新的 StartTime = 鼠标时间 - grab offset
	float NewStart = (float)TimeAtMouse - DragGrabOffsetSeconds;
	NewStart = FMath::Max(0.f, NewStart);

	// 可选：如果你想限制不能拖出 ViewEnd，可以在这里 clamp
	DraggingClip->StartTime = NewStart;

	UE_LOG(LogTemp, VeryVerbose, TEXT("[MBE_Clips] Drag: NewStart=%.3f"), NewStart);

	Invalidate(EInvalidateWidget::Paint);
	return FReply::Handled();
}

FReply SMontageClipsPanel::OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (MouseEvent.GetEffectingButton() != EKeys::LeftMouseButton)
	{
		return FReply::Unhandled();
	}

	if (bDraggingClip)
	{
		UE_LOG(LogTemp, Log, TEXT("[MBE_Clips] MouseUp: EndDrag Start=%.3f"),
			DraggingClip.IsValid() ? DraggingClip->StartTime : -1.f);
	}

	bDraggingClip = false;

	if (OnClipsChanged.IsBound())
	{
		OnClipsChanged.Execute();
	}

	DraggingClip.Reset();
	DragGrabOffsetSeconds = 0.f;

	if (HasMouseCapture())
	{
		return FReply::Handled().ReleaseMouseCapture();
	}
	return FReply::Handled();
}

void SMontageClipsPanel::OnMouseLeave(const FPointerEvent& MouseEvent)
{
	// 防止拖动过程中鼠标离开导致状态卡死
	if (bDraggingClip)
	{
		UE_LOG(LogTemp, Log, TEXT("[MBE_Clips] MouseLeave -> cancel drag"));
		bDraggingClip = false;
		DraggingClip.Reset();
		DragGrabOffsetSeconds = 0.f;
	}
	SCompoundWidget::OnMouseLeave(MouseEvent);
}
