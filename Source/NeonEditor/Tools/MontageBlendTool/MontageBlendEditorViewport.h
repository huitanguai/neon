
// MontageBlendEditorViewport.h
#pragma once

#include "CoreMinimal.h"
#include "SEditorViewport.h"
#include "AdvancedPreviewScene.h"
class FPreviewScene;
class FMontageBlendEditorViewportClient;

/**
 * 蒙太奇混合编辑器的 Slate 视口控件
 * 只是个 SWidget 外壳，用来创建 ViewportClient 和 PreviewScene
 */
class SMontageBlendEditorViewport : public SEditorViewport
{
public:
	SLATE_BEGIN_ARGS(SMontageBlendEditorViewport) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** 给外面用的（如果以后要访问） */
	TSharedPtr<FMontageBlendEditorViewportClient> EditorViewportClient;
	TSharedPtr<FMontageBlendEditorViewportClient> GetEditorViewportClient() const
	{
		return EditorViewportClient;
	}
protected:
	// SEditorViewport 必须实现：创建真正干活的 ViewportClient
	virtual TSharedRef<FEditorViewportClient> MakeEditorViewportClient() override;



private:
	/** 预览场景，只给这个自定义视口用，不影响编辑器主关卡 */
	// TSharedPtr<FPreviewScene> PreviewScene;
	TSharedPtr<FAdvancedPreviewScene> PreviewScene;
};
