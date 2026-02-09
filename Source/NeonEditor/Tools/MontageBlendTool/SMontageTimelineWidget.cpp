#include "SMontageTimelineWidget.h"
#include "Rendering/DrawElements.h" // FSlateDrawElement

void SMontageTimelineWidget::Construct(const FArguments& InArgs)
{
    Montage = InArgs._Montage;

    if (Montage)
    {
        MinTime   = 0.f;
        MaxTime   = Montage->GetPlayLength();
        CurrentTime = 0.f;
    }
    else
    {
        MinTime = MaxTime = CurrentTime = 0.f;
    }
}

void SMontageTimelineWidget::UpdateMontagePlayback(float NewTime)
{
    if (!Montage)
    {
        return;
    }

    CurrentTime = FMath::Clamp(NewTime, MinTime, MaxTime);

    // 这里先只存时间，真正驱动骨骼播放你可以在 ViewportClient 那边用这个时间去做 Preview
    // 比如 UAnimSingleNodeInstance::SetPosition(CurrentTime, false);
}

void SMontageTimelineWidget::OnTimeDelta(float DeltaTime)
{
    UpdateMontagePlayback(CurrentTime + DeltaTime);
}

int32 SMontageTimelineWidget::OnPaint(
    const FPaintArgs& Args,
    const FGeometry& AllottedGeometry,
    const FSlateRect& MyCullingRect,
    FSlateWindowElementList& OutDrawElements,
    int32 LayerId,
    const FWidgetStyle& InWidgetStyle,
    bool bParentEnabled) const
{
    const FVector2D Size = AllottedGeometry.GetLocalSize();

    const float LineY = Size.Y * 0.5f;

    // 背景线（时间轴基线）
    {
        TArray<FVector2D> Points;
        Points.Add(FVector2D(0.f, LineY));
        Points.Add(FVector2D(Size.X, LineY));

        FSlateDrawElement::MakeLines(
            OutDrawElements,
            LayerId,
            AllottedGeometry.ToPaintGeometry(),
            Points,
            ESlateDrawEffect::None,
            FLinearColor::Gray,
            true,
            1.0f
        );
    }

    // 当前时间游标
    if (MaxTime > MinTime)
    {
        const float Alpha = (CurrentTime - MinTime) / (MaxTime - MinTime);
        const float X = FMath::Clamp(Alpha, 0.f, 1.f) * Size.X;

        TArray<FVector2D> CursorLine;
        CursorLine.Add(FVector2D(X, 0.f));
        CursorLine.Add(FVector2D(X, Size.Y));

        FSlateDrawElement::MakeLines(
            OutDrawElements,
            LayerId + 1,
            AllottedGeometry.ToPaintGeometry(),
            CursorLine,
            ESlateDrawEffect::None,
            FLinearColor::Green,
            true,
            2.0f
        );
    }

    return LayerId + 1;
}
