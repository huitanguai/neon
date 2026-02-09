#include "AnimationExportYupTool.h"
#include "Animation/AnimSequence.h"
#include "Framework/Notifications/NotificationManager.h"
#include "Widgets/Notifications/SNotificationList.h"
#include "AssetExportTask.h"
#include "Exporters/Exporter.h"
#include "UnrealExporter.h"
#include "NeonEditor.h"
#include "Editor.h"
#include "TimerManager.h"
#include "HAL/PlatformFilemanager.h"
#include "ContentBrowserModule.h"
#include "IContentBrowserSingleton.h"
#include "ToolMenus.h"
#include "ToolMenuSection.h"
#include "AssetRegistry/AssetData.h"
#include "DesktopPlatformModule.h"
#include "IDesktopPlatform.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Animation/AnimData/AnimDataModel.h"
#include "Animation/AnimTypes.h"
#include "Library/VAT_Library.h"

FAnimationExportYupTool::FAnimationExportYupTool()
{
	bIsInitialized = false;
}

FAnimationExportYupTool::~FAnimationExportYupTool()
{
	Shutdown();
}

void FAnimationExportYupTool::Initialize()
{
	if (bIsInitialized)
	{
		return;
	}

	// 延迟注册菜单扩展，确保系统完全初始化
	if (GEditor)
	{
		GEditor->GetTimerManager()->SetTimerForNextTick([this]()
		{
			RegisterMenuExtensions();
		});
	}
	else
	{
		RegisterMenuExtensions();
	}

	bIsInitialized = true;
	UE_LOG(LogNeonEditor, Log, TEXT("[FAnimationExportYupTool] Initialized"));
}

void FAnimationExportYupTool::RegisterMenuExtensions()
{
	UToolMenus* ToolMenus = UToolMenus::Get();
	if (!ToolMenus)
	{
		UE_LOG(LogNeonEditor, Error, TEXT("[FAnimationExportYupTool] UToolMenus not available"));
		return;
	}

	// 扩展 Content Browser 资产右键菜单
	UToolMenu* Menu = ToolMenus->ExtendMenu("ContentBrowser.AssetContextMenu.AnimSequence");
	if (!Menu)
	{
		UE_LOG(LogNeonEditor, Warning, TEXT("[FAnimationExportYupTool] Failed to extend AnimSequence context menu"));
		return;
	}

	// 找到 GetAssetActions section（Export/Migrate 所在的 section）
	FToolMenuSection& Section = Menu->FindOrAddSection("GetAssetActions");

	// 添加菜单项，放在 Export 后面
	Section.AddMenuEntry(
		"ExportAnimationWithYupCorrection",
		FText::FromString(TEXT("导出动画 (Yup校正)")),
		FText::FromString(TEXT("导出动画并自动执行Zup到Yup的坐标轴校正")),
		FSlateIcon(FAppStyle::GetAppStyleSetName(), "ContentBrowser.AssetActions.Export"),
		FUIAction(FExecuteAction::CreateRaw(this, &FAnimationExportYupTool::ExecuteExportWithYupCorrection))
	);

	UE_LOG(LogNeonEditor, Log, TEXT("[FAnimationExportYupTool] Menu extensions registered"));
}

void FAnimationExportYupTool::UnregisterMenuExtensions()
{
	if (UToolMenus::Get())
	{
		UToolMenus::Get()->RemoveMenu("ContentBrowser.AssetContextMenu.AnimSequence");
	}
}

void FAnimationExportYupTool::Shutdown()
{
	if (!bIsInitialized)
	{
		return;
	}

	bIsInitialized = false;

	UnregisterMenuExtensions();

	UE_LOG(LogNeonEditor, Log, TEXT("[FAnimationExportYupTool] Shutdown completed"));
}

void FAnimationExportYupTool::ExecuteExportWithYupCorrection()
{
	// 获取 Content Browser 中选中的资产
	FContentBrowserModule& ContentBrowserModule = FModuleManager::LoadModuleChecked<FContentBrowserModule>("ContentBrowser");
	TArray<FAssetData> SelectedAssets;
	ContentBrowserModule.Get().GetSelectedAssets(SelectedAssets);

	if (SelectedAssets.Num() == 0)
	{
		return;
	}

	// 过滤出动画序列
	TArray<UAnimSequence*> AnimSequences;
	for (const FAssetData& AssetData : SelectedAssets)
	{
		if (UAnimSequence* AnimSeq = Cast<UAnimSequence>(AssetData.GetAsset()))
		{
			AnimSequences.Add(AnimSeq);
		}
	}

	if (AnimSequences.Num() == 0)
	{
		return;
	}

	// 弹出目录选择对话框
	IDesktopPlatform* DesktopPlatform = FDesktopPlatformModule::Get();
	if (!DesktopPlatform)
	{
		return;
	}

	FString DefaultPath = FPaths::ProjectSavedDir();
	FString SelectedDirectory;

	if (!DesktopPlatform->OpenDirectoryDialog(
		FSlateApplication::Get().FindBestParentWindowHandleForDialogs(nullptr),
		TEXT("选择动画导出目录"),
		DefaultPath,
		SelectedDirectory))
	{
		// 用户取消了对话框
		return;
	}

	// 导出选中的动画序列
	int32 SuccessCount = 0;
	int32 FailCount = 0;

	for (UAnimSequence* AnimSeq : AnimSequences)
	{
		FString ExportPath = FPaths::Combine(SelectedDirectory, AnimSeq->GetName() + TEXT(".fbx"));

		// 在导出前应用Yup校正并备份
		FBoneTrackBackup Backup;
		bool bCorrectionApplied = ApplyZupToYupTransform(AnimSeq, FName("root"), Backup);

		// 执行导出
		bool bExportSuccess = PerformExport(AnimSeq, ExportPath);

		// 导出后立即恢复原始数据
		if (bCorrectionApplied)
		{
			RestoreBoneTrackData(AnimSeq, Backup);
		}

		// 显示结果
		if (bExportSuccess)
		{
			SuccessCount++;
		}
		else
		{
			FailCount++;
		}
	}

	// 显示总结通知
	FString SummaryText = FString::Printf(TEXT("导出完成: 成功 %d, 失败 %d"), SuccessCount, FailCount);
	ShowExportNotification(TEXT("批量导出"), SummaryText, FailCount > 0);
}

bool FAnimationExportYupTool::PerformExport(UAnimSequence* AnimSequence, const FString& ExportPath)
{
	if (!AnimSequence)
	{
		return false;
	}

	// 创建导出任务
	UAssetExportTask* ExportTask = NewObject<UAssetExportTask>();
	ExportTask->Object = AnimSequence;
	ExportTask->Filename = ExportPath;
	ExportTask->bSelected = false;
	ExportTask->bReplaceIdentical = true;
	ExportTask->bPrompt = false;
	ExportTask->bAutomated = true;
	ExportTask->bUseFileArchive = false;

	// 执行导出
	bool bSuccess = UExporter::RunAssetExportTask(ExportTask);

	if (bSuccess)
	{
		UE_LOG(LogNeonEditor, Log, TEXT("[FAnimationExportYupTool] Exported: %s to %s"),
			*AnimSequence->GetName(), *ExportPath);
	}
	else
	{
		UE_LOG(LogNeonEditor, Error, TEXT("[FAnimationExportYupTool] Failed to export: %s"),
			*AnimSequence->GetName());
	}

	return bSuccess;
}


//这里的实现要抄VAT里面的  或者看一下
bool FAnimationExportYupTool::ApplyZupToYupTransform(UAnimSequence* AnimSequence, const FName& BoneName, FBoneTrackBackup& OutBackup)
{
	if (!AnimSequence)
	{
		return false;
	}

	// 获取骨骼轨道数据
	FRawAnimSequenceTrack BoneTrackData;
	if (!UVAT_Library::GetBoneTrackData(AnimSequence, BoneName, BoneTrackData, true))
	{
		UE_LOG(LogNeonEditor, Warning, TEXT("[FAnimationExportYupTool] Failed to get bone track data for: %s"), *BoneName.ToString());
		return false;
	}

	// 备份原始数据
	OutBackup.BoneName = BoneName;
	OutBackup.OriginalTrack = BoneTrackData;

	// 获取Yup校正旋转（-90度Roll）
	// 这边看一下是不是弄错了
	const FRotator YupCorrectionRotator(-90.0f, 0.0f, 0.0f);
	const FQuat YupCorrectionQuat = YupCorrectionRotator.Quaternion();

	// 获取动画帧数
	const int32 NumKeys = UVAT_Library::GetNumberOfKeys(AnimSequence);

	// 遍历所有帧，应用Yup校正旋转
	for (int32 KeyIndex = 0; KeyIndex < NumKeys; KeyIndex++)
	{
		// 检查键索引是否有效
		if (!BoneTrackData.PosKeys.IsValidIndex(KeyIndex) ||
			!BoneTrackData.RotKeys.IsValidIndex(KeyIndex) ||
			!BoneTrackData.ScaleKeys.IsValidIndex(KeyIndex))
		{
			continue;
		}

		// 获取当前帧的变换
		FVector CurrentPos(BoneTrackData.PosKeys[KeyIndex]);
		FQuat CurrentRot(BoneTrackData.RotKeys[KeyIndex]);
		FVector CurrentScale(BoneTrackData.ScaleKeys[KeyIndex]);

		// 应用Yup校正旋转
		// 根据蓝图逻辑：
		// 1. 旋转Position向量
		FVector CorrectedPos = YupCorrectionQuat.RotateVector(CurrentPos);

		// 2. 组合旋转（校正旋转 * 原始旋转）
		FQuat CorrectedRot = YupCorrectionQuat * CurrentRot;
		CorrectedRot.Normalize();

		// 3. Scale保持不变
		FVector CorrectedScale = CurrentScale;

		// 更新轨道数据
		BoneTrackData.PosKeys[KeyIndex] = FVector3f(CorrectedPos);
		BoneTrackData.RotKeys[KeyIndex] = FQuat4f(CorrectedRot);
		BoneTrackData.ScaleKeys[KeyIndex] = FVector3f(CorrectedScale);
	}

	// 将修改后的轨道数据写回动画序列
	UVAT_Library::ModifyFromAnimSequence(AnimSequence);
	bool bSuccess = UVAT_Library::SetBoneTrackData(AnimSequence, BoneName, &BoneTrackData, false);

	if (bSuccess)
	{
		// 更新压缩的动画数据
		UVAT_Library::UpdateCompressedAnimationDataAsSequence(AnimSequence);
	}

	return bSuccess;
}

bool FAnimationExportYupTool::RestoreBoneTrackData(UAnimSequence* AnimSequence, const FBoneTrackBackup& Backup)
{
	if (!AnimSequence)
	{
		return false;
	}

	// 将备份的原始数据写回动画序列
	UVAT_Library::ModifyFromAnimSequence(AnimSequence);

	// 创建可修改的副本
	FRawAnimSequenceTrack RestoreTrack = Backup.OriginalTrack;
	bool bSuccess = UVAT_Library::SetBoneTrackData(AnimSequence, Backup.BoneName, &RestoreTrack, false);

	if (bSuccess)
	{
		// 更新压缩的动画数据
		UVAT_Library::UpdateCompressedAnimationDataAsSequence(AnimSequence);
		UE_LOG(LogNeonEditor, Log, TEXT("[FAnimationExportYupTool] Successfully restored bone: %s"), *Backup.BoneName.ToString());
	}
	else
	{
		UE_LOG(LogNeonEditor, Error, TEXT("[FAnimationExportYupTool] Failed to restore bone: %s"), *Backup.BoneName.ToString());
	}

	return bSuccess;
}

void FAnimationExportYupTool::ShowExportNotification(const FString& AnimName, const FString& Status, bool bIsWarning)
{
	// 创建通知信息
	FText NotificationText;
	if (AnimName.IsEmpty())
	{
		NotificationText = FText::FromString(FString::Printf(TEXT("%s"), *Status));
	}
	else
	{
		NotificationText = FText::FromString(FString::Printf(
			TEXT("动画导出处理\n\n")
			TEXT("动画: %s\n")
			TEXT("状态: %s"),
			*AnimName,
			*Status
		));
	}

	FNotificationInfo Info(NotificationText);

	// 设置通知样式
	Info.bFireAndForget = true;  // 自动消失
	Info.bUseLargeFont = false;  // 使用普通字体
	Info.bUseThrobber = false;   // 不显示加载动画
	Info.bUseSuccessFailIcons = false; // 不使用成功/失败图标

	// 设置通知类型图标
	if (bIsWarning)
	{
		Info.Image = FAppStyle::GetBrush(TEXT("NotificationList.WarningIcon"));
	}
	else
	{
		Info.Image = FAppStyle::GetBrush(TEXT("NotificationList.SuccessIcon"));
	}

	// 设置通知持续时间
	Info.FadeInDuration = 0.3f;
	Info.FadeOutDuration = 0.5f;
	Info.ExpireDuration = 3.0f; // 3秒后自动消失

	// 显示通知
	FSlateNotificationManager::Get().AddNotification(Info);
}
