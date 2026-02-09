#pragma once

#include "CoreMinimal.h"
#include "ITimeSlider.h"
#include "TimeSliderArgs.h"

class FSimpleMontageTimeSliderController
	: public ITimeSliderController
	, public TSharedFromThis<FSimpleMontageTimeSliderController>
{
public:
	FSimpleMontageTimeSliderController(const FTimeSliderArgs& InArgs);

	virtual int32 OnPaintTimeSlider(
		bool bMirrorLabels,
		const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements,
		int32 LayerId,
		const FWidgetStyle& InWidgetStyle,
		bool bParentEnabled) const override;

	virtual int32 OnPaintViewArea(
		const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements,
		int32 LayerId,
		bool bEnabled,
		const FPaintViewAreaArgs& Args) const override;

	// 必须实现的接口
	virtual FFrameRate GetDisplayRate() const override { return DisplayRate; }
	virtual FFrameRate GetTickResolution() const override { return TickResolution; }

	virtual FAnimatedRange GetViewRange() const override { return ViewRange; }
	virtual FAnimatedRange GetClampRange() const override { return ClampRange; }
	virtual TRange<FFrameNumber> GetPlayRange() const override { return PlayRange; }
	virtual TRange<FFrameNumber> GetTimeBounds() const override { return TimeBounds; }
	virtual TRange<FFrameNumber> GetSelectionRange() const override { return SelectionRange; }

	virtual FFrameTime GetScrubPosition() const override { return ScrubPosition; }
	virtual void SetScrubPosition(FFrameTime InTime, bool bEvaluate) override;

	virtual void SetPlaybackStatus(ETimeSliderPlaybackStatus InStatus) override { PlaybackStatus = InStatus; }
	virtual ETimeSliderPlaybackStatus GetPlaybackStatus() const override { return PlaybackStatus; }

	virtual void SetViewRange(double NewMin, double NewMax, EViewRangeInterpolation) override;
	virtual void SetClampRange(double NewMin, double NewMax) override;
	virtual void SetPlayRange(FFrameNumber Start, int32 Duration) override;
	// 🔵 之前漏掉了这个（一定要 override）
	virtual void SetSelectionRange(const TRange<FFrameNumber>& Range) override
	{
		SelectionRange = Range;
	}
	virtual FReply OnMouseButtonDown(SWidget& Owner, const FGeometry&, const FPointerEvent&) override;
	virtual FReply OnMouseButtonUp(SWidget& Owner, const FGeometry&, const FPointerEvent&) override;
	virtual FReply OnMouseMove(SWidget& Owner, const FGeometry&, const FPointerEvent&) override;
    // 🔵 之前也漏了这个（大概率是纯虚）
    virtual FReply OnMouseWheel(SWidget& Owner, const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;

private:
	double TimeToPixel(double Time, const FGeometry& Geo) const;
	double PixelToTime(float Pixel, const FGeometry& Geo) const;

private:
	FTimeSliderArgs Args;

	FFrameRate DisplayRate;
	FFrameRate TickResolution;

	FAnimatedRange ViewRange;
	FAnimatedRange ClampRange;
	TRange<FFrameNumber> PlayRange;
	TRange<FFrameNumber> TimeBounds;
	TRange<FFrameNumber> SelectionRange;

	FFrameTime ScrubPosition;
	ETimeSliderPlaybackStatus PlaybackStatus;

	bool bDragging = false;
};
