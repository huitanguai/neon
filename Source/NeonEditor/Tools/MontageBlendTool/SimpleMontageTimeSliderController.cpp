#include "SimpleMontageTimeSliderController.h"

#include "Rendering/DrawElements.h"
#include "Styling/AppStyle.h"
#include "Framework/Application/SlateApplication.h"
#include "Fonts/FontMeasure.h"
// ---------------------------------------------
FSimpleMontageTimeSliderController::FSimpleMontageTimeSliderController(const FTimeSliderArgs& InArgs)
	: Args(InArgs)
	, DisplayRate(InArgs.DisplayRate.Get(FFrameRate(30, 1)))
	, TickResolution(InArgs.TickResolution.Get(FFrameRate(30, 1)))
	, ViewRange(InArgs.ViewRange.Get(FAnimatedRange(0.0, 1.0)))
	, ClampRange(InArgs.ClampRange.Get(FAnimatedRange(0.0, 1.0)))
	, PlayRange(InArgs.PlaybackRange.Get(TRange<FFrameNumber>(0, 1)))
	, TimeBounds(InArgs.TimeBounds.Get(TRange<FFrameNumber>(0, 1)))
	, SelectionRange(InArgs.SelectionRange.Get(TRange<FFrameNumber>(0, 1)))
	, ScrubPosition(InArgs.ScrubPosition.Get(FFrameTime(FFrameNumber(0))))
	, PlaybackStatus(ETimeSliderPlaybackStatus::Stopped)
	, bDragging(false)
{
}

// ---------------------------------------------
// int32 FSimpleMontageTimeSliderController::OnPaintTimeSlider(
// 	bool bMirror,
// 	const FGeometry& Geo,
// 	const FSlateRect& MyCulling,
// 	FSlateWindowElementList& OutDraw,
// 	int32 Layer,
// 	const FWidgetStyle& Style,
// 	bool bEnabled) const
// {
// 	const FVector2D Size = Geo.GetLocalSize();
// 	const FLinearColor LineColor = FLinearColor::Gray;
//
// 	// 底线
// 	FSlateDrawElement::MakeLines(
// 		OutDraw, Layer, Geo.ToPaintGeometry(),
// 		{ FVector2D(0, Size.Y * .5f), FVector2D(Size.X, Size.Y * .5f) },
// 		ESlateDrawEffect::None, LineColor, true, 1
// 	);
//
// 	// Scrub 线
// 	double CurrSeconds = ScrubPosition.AsDecimal() / DisplayRate.AsDecimal();
// 	double RangeMin = ViewRange.GetLowerBoundValue();
// 	double RangeMax = ViewRange.GetUpperBoundValue();
//
// 	if (RangeMax > RangeMin)
// 	{
// 		double Alpha = (CurrSeconds - RangeMin) / (RangeMax - RangeMin);
// 		float X = FMath::Clamp((float)(Alpha * Size.X), 0.f, Size.X);
//
// 		FSlateDrawElement::MakeLines(
// 			OutDraw, Layer + 1, Geo.ToPaintGeometry(),
// 			{ FVector2D(X, 0), FVector2D(X, Size.Y) },
// 			ESlateDrawEffect::None, FLinearColor::Red, true, 1.5f
// 		);
// 	}
//
// 	return Layer + 2;
// }




int32 FSimpleMontageTimeSliderController::OnPaintTimeSlider(
	bool bMirrorLabels,
	const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements,
	int32 LayerId,
	const FWidgetStyle& InWidgetStyle,
	bool bParentEnabled) const
{
	const FVector2D Size = AllottedGeometry.GetLocalSize();
	const float    Width = Size.X;
	const float    Height = Size.Y;

	// --- 1. 画底线 ---
	const FLinearColor LineColor = FLinearColor::Gray;

	FSlateDrawElement::MakeLines(
		OutDrawElements,
		LayerId,
		AllottedGeometry.ToPaintGeometry(),
		{ FVector2D(0.f, Height - 1.f), FVector2D(Width, Height - 1.f) },
		ESlateDrawEffect::None,
		LineColor,
		true,
		1.f
	);

	// --- 2. 画刻度（基于 ViewRange，单位：秒） ---
	const double RangeMinSec = ViewRange.GetLowerBoundValue();
	const double RangeMaxSec = ViewRange.GetUpperBoundValue();
	const double RangeSec    = FMath::Max(1e-6, RangeMaxSec - RangeMinSec);

	// 根据总时长粗略选一个刻度间隔（秒）
	double TickStep = 0.1; // 最小 0.1s
	if (RangeSec > 1.5)  TickStep = 0.2;
	if (RangeSec > 3.0)  TickStep = 0.5;
	if (RangeSec > 6.0)  TickStep = 1.0;
	if (RangeSec > 15.0) TickStep = 2.0;
	if (RangeSec > 30.0) TickStep = 5.0;

	// 从左侧起算第一个刻度位置（秒）
	double FirstTickSec = FMath::FloorToDouble(RangeMinSec / TickStep) * TickStep;

	FSlateFontInfo Font = FAppStyle::Get().GetFontStyle("NormalFont");

	for (double TickSec = FirstTickSec; TickSec <= RangeMaxSec + KINDA_SMALL_NUMBER; TickSec += TickStep)
	{
		// 换算到 0~1 范围
		const double Alpha = (TickSec - RangeMinSec) / RangeSec;
		const float  X     = FMath::Clamp((float)(Alpha * Width), 0.f, Width);

		// 主刻度线高度略大一点
		const bool  bMajor = FMath::IsNearlyZero(FMath::Fmod(TickSec, 1.0), 1e-3);
		const float TickTop = Height - (bMajor ? 10.f : 6.f);
		const float TickBottom = Height;

		// 刻度线
		FSlateDrawElement::MakeLines(
			OutDrawElements,
			LayerId + 1,
			AllottedGeometry.ToPaintGeometry(),
			{ FVector2D(X, TickTop), FVector2D(X, TickBottom) },
			ESlateDrawEffect::None,
			FLinearColor::White,
			true,
			bMajor ? 1.5f : 1.f
		);

		// 只给“整秒”的刻度写文本（0.0 / 0.5 之类的你可以按需调整）
		if (bMajor)
		{
			const FString Label = FString::Printf(TEXT("%.1f"), TickSec);
			FVector2D TextSize = FSlateApplication::Get().GetRenderer()->GetFontMeasureService()
				->Measure(Label, Font);

			const FVector2D TextPos(
				X - TextSize.X * 0.5f,
				Height - 18.f - TextSize.Y
			);

			FSlateDrawElement::MakeText(
				OutDrawElements,
				LayerId + 2,
				AllottedGeometry.ToPaintGeometry(TextPos, TextSize),
				Label,
				Font,
				ESlateDrawEffect::None,
				FLinearColor::White
			);
		}
	}

	// --- 3. 画红色 Scrub 线（当前时间） ---
	const double ScrubSeconds = ScrubPosition.AsDecimal() / DisplayRate.AsDecimal();
	const double AlphaScrub   = (ScrubSeconds - RangeMinSec) / RangeSec;
	const float  XScrub       = FMath::Clamp((float)(AlphaScrub * Width), 0.f, Width);

	FSlateDrawElement::MakeLines(
		OutDrawElements,
		LayerId + 3,
		AllottedGeometry.ToPaintGeometry(),
		{ FVector2D(XScrub, 0.f), FVector2D(XScrub, Height) },
		ESlateDrawEffect::None,
		FLinearColor::Red,
		true,
		1.5f
	);

	return LayerId + 4;
}




// ---------------------------------------------
int32 FSimpleMontageTimeSliderController::OnPaintViewArea(
	const FGeometry&, const FSlateRect&, FSlateWindowElementList&, int32 Layer, bool, const FPaintViewAreaArgs&) const
{
	return Layer;
}

// ---------------------------------------------
void FSimpleMontageTimeSliderController::SetScrubPosition(FFrameTime InTime, bool bEval)
{
	ScrubPosition = InTime;

	if (bEval && Args.OnScrubPositionChanged.IsBound())
	{
		Args.OnScrubPositionChanged.Execute(InTime, bDragging, true);
	}
}

// ---------------------------------------------
void FSimpleMontageTimeSliderController::SetViewRange(double NewMin, double NewMax, EViewRangeInterpolation)
{
	ViewRange = FAnimatedRange(NewMin, NewMax);
}

void FSimpleMontageTimeSliderController::SetClampRange(double NewMin, double NewMax)
{
	ClampRange = FAnimatedRange(NewMin, NewMax);
}

void FSimpleMontageTimeSliderController::SetPlayRange(FFrameNumber Start, int32 Duration)
{
	PlayRange = TRange<FFrameNumber>(Start, Start + Duration);
}

// ---------------------------------------------
double FSimpleMontageTimeSliderController::TimeToPixel(double Time, const FGeometry& Geo) const
{
	double Min = ViewRange.GetLowerBoundValue();
	double Max = ViewRange.GetUpperBoundValue();
	return (Time - Min) / (Max - Min) * Geo.GetLocalSize().X;
}

double FSimpleMontageTimeSliderController::PixelToTime(float Pixel, const FGeometry& Geo) const
{
	double Min = ViewRange.GetLowerBoundValue();
	double Max = ViewRange.GetUpperBoundValue();
	return Min + Pixel / Geo.GetLocalSize().X * (Max - Min);
}

// ---------------------------------------------
FReply FSimpleMontageTimeSliderController::OnMouseButtonDown(
	SWidget& Owner, const FGeometry& Geo, const FPointerEvent& Event)
{
	if (Event.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		bDragging = true;

		FVector2D Pos = Geo.AbsoluteToLocal(Event.GetScreenSpacePosition());
		double Time = PixelToTime(Pos.X, Geo);

		double Frame = Time * DisplayRate.AsDecimal();
		const int32 FrameInt = static_cast<int32>(Frame);
		SetScrubPosition(FFrameTime(FFrameNumber(FrameInt)), true);

		return FReply::Handled().CaptureMouse(Owner.AsShared());
	}
	return FReply::Unhandled();
}

FReply FSimpleMontageTimeSliderController::OnMouseButtonUp(
	SWidget& Owner, const FGeometry& Geo, const FPointerEvent& Event)
{
	if (bDragging && Event.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		bDragging = false;
		return FReply::Handled().ReleaseMouseCapture();
	}
	return FReply::Unhandled();
}

FReply FSimpleMontageTimeSliderController::OnMouseMove(
	SWidget& Owner, const FGeometry& Geo, const FPointerEvent& Event)
{
	if (bDragging)
	{
		FVector2D Pos = Geo.AbsoluteToLocal(Event.GetScreenSpacePosition());
		double Time = PixelToTime(Pos.X, Geo);

		double Frame = Time * DisplayRate.AsDecimal();
		const int32 FrameInt = static_cast<int32>(Frame);
		SetScrubPosition(FFrameTime(FFrameNumber(FrameInt)), true);


		return FReply::Handled();
	}
	return FReply::Unhandled();
}
FReply FSimpleMontageTimeSliderController::OnMouseWheel(
	SWidget& Owner,
	const FGeometry& MyGeometry,
	const FPointerEvent& MouseEvent)
{
	// 这里你可以做缩放 ViewRange 的逻辑，
	// 先简单返回 Handled 或 Unhandled 都行
	return FReply::Handled();
}
