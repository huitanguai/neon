// #pragma once
//
// #include "CoreMinimal.h"
// #include "Widgets/SCompoundWidget.h"
// #include "MontageBlendEditorViewport.h"
// #include "ITimeSlider.h"
//
// class UAnimMontage;
// class FMontageBlendEditorViewportClient;
// class FSimpleMontageTimeSliderController;
//
// class SMontageBlendEditorTool : public SCompoundWidget
// {
// public:
// 	SLATE_BEGIN_ARGS(SMontageBlendEditorTool) {}
// 	SLATE_END_ARGS()
//
// 	void Construct(const FArguments& InArgs);
// 	virtual void Tick(const FGeometry&, double, float) override;
//
//
// 	// 允许拖拽蒙太奇资产
// 	// virtual FReply OnDrop(const FGeometry& MyGeometry, const FDragDropEvent& DragDropEvent) override;
// 	// virtual void OnDragEnter(const FGeometry& MyGeometry, const FDragDropEvent& DragDropEvent) override;
// 	// virtual void OnDragLeave(const FDragDropEvent& DragDropEvent) override;
//
// 	
// private:
// 	TSharedPtr<SMontageBlendEditorViewport> EditorViewport;
// 	TWeakPtr<FMontageBlendEditorViewportClient> WeakViewportClient;
//
// 	TSharedPtr<ITimeSlider> TimeSliderWidget;
// 	TSharedPtr<FSimpleMontageTimeSliderController> TimeSliderController;
//
// 	// --- 我们自己的时间轴（核心） ---
// 	double CurrentTimeSeconds = 0.0;
// 	double MontageLengthSeconds = 1.0;
// 	bool   bPlaying = false;
//
// 	FFrameRate DisplayRate = FFrameRate(30, 1);
//
// 	// 按钮回调
// 	FReply OnPlayPauseClicked();
//
// 	// 当前选中的蒙太奇
// 	TWeakObjectPtr<UAnimMontage> CurrentMontage;
// 	
// 	// ✅ 拖拽相关
// 	FReply OnMontageDrop(const FGeometry& MyGeometry, const FDragDropEvent& DragDropEvent);
// 	void   OnMontageAssetsDropped(const TArray<UObject*>& DroppedObjects);
// 	void ApplyMontage(UAnimMontage* NewMontage);
// };




// MontageBlendEditorTool.h
#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "ITimeSlider.h"
#include "Widgets/Layout/SBorder.h"
#include "MontageBlendEditorViewport.h"
#include "SMontageClipsPanel.h"

#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SSplitter.h"
#include "Widgets/Input/SSpinBox.h"

class FMontageBlendEditorViewportClient;
class FSimpleMontageTimeSliderController;
class UAnimMontage;

class SMontageBlendEditorTool : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SMontageBlendEditorTool) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	// 驱动自动播放
	virtual void Tick(const FGeometry& AllottedGeometry, double InCurrentTime, float InDeltaTime) override;

	// 整个窗口作为拖拽目标
	virtual FReply OnDrop(const FGeometry& MyGeometry, const FDragDropEvent& DragDropEvent) override;
	virtual void OnDragEnter(const FGeometry& MyGeometry, const FDragDropEvent& DragDropEvent) override;
	virtual void OnDragLeave(const FDragDropEvent& DragDropEvent) override;

	/** 处理骨骼网格体选择 */
	void OnSkeletalMeshSelected(const FAssetData& AssetData);
	
private:
	// --- UI build helpers ---
	void InitTimeSlider();
	TSharedRef<SWidget> BuildLeftPanel();
	TSharedRef<SWidget> BuildDetailsPanel();
	TSharedRef<SWidget> BuildTransportBar();


	// 在 SMontageBlendEditorTool.h 的类定义中添加
private:
	TArray<TSharedPtr<FString>> BlendModeOptions;
    
	// 添加预览网格体选择相关
	void OpenSkeletalMeshSelector();
	TSharedPtr<FString> GetInitiallySelectedBlendMode() const;
	// 在视口客户端中添加获取和设置预览网格体的方法
	// 需要在 MontageBlendEditorViewportClient.h 中添加：
	// USkeletalMesh* GetPreviewMesh() const;
	// void SetPreviewMesh(USkeletalMesh* NewMesh);
	// --- callbacks ---
	FReply OnPlayPauseClicked();
	void OnClipSelected(TSharedPtr<FPreviewMontageClip> InClip);
	void SetPreviewTimeSeconds(double InSeconds);
	void RecalculateTotalRange();
private:
	// 视口
	TSharedPtr<SMontageBlendEditorViewport> EditorViewport;
	TWeakPtr<FMontageBlendEditorViewportClient> WeakViewportClient;

	// 时间轴
	TSharedPtr<ITimeSlider> TimeSliderWidget;
	TSharedPtr<FSimpleMontageTimeSliderController> TimeSliderController;

	// 片段轨道面板
	TSharedPtr<SMontageClipsPanel> ClipsPanel;
	// Montage Asset Detail
	// TSharedPtr<SMontageAssetsDetailsTab> MontageAssetsDetailsTab;
	// 拖入的所有蒙太奇片段
	TArray<TSharedPtr<FPreviewMontageClip>> Clips;

	
	TSharedPtr<SBorder> DetailsWidget;

	//选中的片段	
	TSharedPtr<FPreviewMontageClip> SelectedClip;
private:


	// 处理拖入的资源
	void HandleDroppedAssets(const TArray<class UObject*>& DroppedObjects);

	TSharedPtr<SSpinBox<float>> StartTimeSpin;  // 可选：需要就保留
	
	// state
	FFrameRate DisplayRate = FFrameRate(30, 1);
	double CurrentTimeSeconds = 0.0;
	double TotalRangeSeconds  = 1.0;
	bool bPlaying = false;
	bool bIsDragOver = false;

	void SyncRuntimeClipsToViewport();

};

