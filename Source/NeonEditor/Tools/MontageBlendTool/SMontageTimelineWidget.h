#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"       
#include "Widgets/DeclarativeSyntaxSupport.h" 
#include "Animation/AnimMontage.h"

/**
 * 自定义蒙太奇时间轴控件
 * 用于展示蒙太奇的播放轨道，控制时间轴滑动和播放
 */
class SMontageTimelineWidget : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SMontageTimelineWidget) {}
	// 这里声明一个 Slate 参数，用来传进来要预览的 Montage
	SLATE_ARGUMENT(UAnimMontage*, Montage)
	SLATE_END_ARGS()

void Construct(const FArguments& InArgs);

	/** 更新蒙太奇的当前播放进度（外部如果想手动驱动可以用） */
	void UpdateMontagePlayback(float NewTime);

	/** 简单的拖动接口，后面你可以换成真正的鼠标事件 */
	void OnTimeDelta(float DeltaTime);

protected:
	// 必须实现的绘制函数
	virtual int32 OnPaint(
		const FPaintArgs& Args,
		const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements,
		int32 LayerId,
		const FWidgetStyle& InWidgetStyle,
		bool bParentEnabled) const override;

	// 想要自定义大小可以重载（可选）
	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override
	{
		return FVector2D(400.f, 40.f);
	}

protected:
	/** 要预览的蒙太奇 */
	UAnimMontage* Montage = nullptr;

	/** 当前时间（秒） */
	float CurrentTime = 0.f;

	/** 播放范围 */
	float MinTime = 0.f;
	float MaxTime = 0.f;
};
