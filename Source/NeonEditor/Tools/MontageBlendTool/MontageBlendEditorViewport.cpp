// MontageBlendEditorViewport.cpp
#include "MontageBlendEditorViewport.h"
#include "MontageBlendEditorViewportClient.h"

#include "PreviewScene.h"
#include "Widgets/SNullWidget.h"
// class FPreviewScene;
// class FMontageBlendEditorViewportClient;

void SMontageBlendEditorViewport::Construct(const FArguments& InArgs)
{
	PreviewScene = MakeShareable(
		new FAdvancedPreviewScene(FPreviewScene::ConstructionValues())
	);

	SEditorViewport::Construct(SEditorViewport::FArguments());
}

TSharedRef<FEditorViewportClient> SMontageBlendEditorViewport::MakeEditorViewportClient()
{
	// 创建我们自己的 ViewportClient，传入 PreviewScene 和这个 SEditorViewport
	EditorViewportClient = MakeShareable(
		new FMontageBlendEditorViewportClient(
			PreviewScene.Get(),
			SharedThis(this)
		)
	);

	EditorViewportClient->SetViewMode(VMI_Lit);
	EditorViewportClient->SetRealtime(true);

	return EditorViewportClient.ToSharedRef();
}
