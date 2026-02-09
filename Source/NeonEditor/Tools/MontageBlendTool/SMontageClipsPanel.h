// SMontageClipsPanel.h
#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class UAnimMontage;

/**
 * 预览用的“蒙太奇片段”数据
 * 只用于编辑器 UI，不参与运行时逻辑
 */
struct FPreviewMontageClip
{
	TWeakObjectPtr<UAnimMontage> Montage;
	float StartTime = 0.f;   // 秒（全局时间轴起点）
	float Duration  = 0.f;   // 秒（片段长度）
	bool  bSelected = false;
};

DECLARE_DELEGATE_OneParam(FOnClipClicked, TSharedPtr<FPreviewMontageClip>);
DECLARE_DELEGATE(FOnClipsChanged);
/**
 * 简单多蒙太奇轨道面板：
 * - 一行一个蒙太奇，画一条彩色 Box
 * - 点击选中
 * - 按住拖动：修改 StartTime（像 AnimComposite 片段拖动）
 * - 画当前时间线
 */
class SMontageClipsPanel : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SMontageClipsPanel) {}
		SLATE_ARGUMENT(TArray<TSharedPtr<FPreviewMontageClip>>*, Clips)
		SLATE_ATTRIBUTE(double, ViewStart)
		SLATE_ATTRIBUTE(double, ViewEnd)
		SLATE_ATTRIBUTE(double, CurrentTime)
		SLATE_EVENT(FOnClipsChanged, OnClipsChanged)
		SLATE_EVENT(FOnClipClicked, OnClipClicked)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	
	FOnClipsChanged OnClipsChanged;
	
	// Paint
	virtual int32 OnPaint(
		const FPaintArgs& Args,
		const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements,
		int32 LayerId,
		const FWidgetStyle& InWidgetStyle,
		bool bParentEnabled) const override;

	// ✅ 必须在 .h 声明这些 override，否则你 cpp 里实现会报 C2509
	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual void   OnMouseLeave(const FPointerEvent& MouseEvent) override;

private:
	// hit test + time conversion helpers
	TSharedPtr<FPreviewMontageClip> HitTestClip(const FGeometry& MyGeometry, const FVector2D& LocalPos, int32& OutRowIndex) const;
	double XToTimeSeconds(const FVector2D& PanelSize, double LocalX) const;

private:
	TArray<TSharedPtr<FPreviewMontageClip>>* ClipsPtr = nullptr;

	TAttribute<double> ViewStart;
	TAttribute<double> ViewEnd;
	TAttribute<double> CurrentTime;

	// ✅ 类成员委托（不要写全局变量）
	FOnClipClicked OnClipClicked;

	// drag state
	bool bDraggingClip = false;
	TSharedPtr<FPreviewMontageClip> DraggingClip;
	float DragGrabOffsetSeconds = 0.f; // 鼠标按下点相对 ClipStart 的偏移（让拖动更稳定）
};
