// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/SoftObjectPath.h"
#include "AssetExportTask.h"
#include "Animation/AnimTypes.h"

class UAnimSequence;

/**
 * 动画导出Yup校正工具（通过右键菜单触发导出并自动进行Zup到Yup的校正）
 */
class NEONEDITOR_API FAnimationExportYupTool
{
public:
	FAnimationExportYupTool();
	~FAnimationExportYupTool();

	void Initialize();
	void Shutdown();

	bool IsInitialized() const { return bIsInitialized; }

private:
	bool bIsInitialized = false;

	/** 注册右键菜单扩展 */
	void RegisterMenuExtensions();

	/** 移除右键菜单扩展 */
	void UnregisterMenuExtensions();

	/** 右键菜单回调 - 执行导出 */
	void ExecuteExportWithYupCorrection();

	/** 执行实际的导出操作 */
	bool PerformExport(UAnimSequence* AnimSequence, const FString& ExportPath);

	/** 骨骼轨道备份结构 */
	struct FBoneTrackBackup
	{
		FName BoneName;
		FRawAnimSequenceTrack OriginalTrack;
	};

	/** 应用Zup到Yup的转换到指定骨骼（会备份原始数据） */
	bool ApplyZupToYupTransform(UAnimSequence* AnimSequence, const FName& BoneName, FBoneTrackBackup& OutBackup);

	/** 恢复骨骼的原始数据 */
	bool RestoreBoneTrackData(UAnimSequence* AnimSequence, const FBoneTrackBackup& Backup);

	/** 显示导出处理通知 */
	void ShowExportNotification(const FString& AnimName, const FString& Status, bool bIsWarning = false);
};
