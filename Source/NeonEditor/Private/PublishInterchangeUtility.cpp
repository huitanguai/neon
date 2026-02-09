// Fill out your copyright notice in the Description page of Project Settings.


#include "PublishInterchangeUtility.h"

#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/Paths.h"
#include "Misc/PackageName.h"
#include "InterchangeManager.h"
#include "InterchangeProjectSettings.h"
#include "InterchangeSourceData.h"
#include "InterchangePipelineBase.h"
#include "UObject/SoftObjectPath.h"
#include "Animation/Skeleton.h"
#include "CoreMinimal.h"
#include "Nodes/InterchangeBaseNodeContainer.h"
#include "Nodes/InterchangeFactoryBaseNode.h"
#include "InterchangeAnimSequenceFactoryNode.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "InterchangeGenericAssetsPipeline.h"
#include "InterchangeGenericAnimationPipeline.h"
#include "UObject/SavePackage.h"
#include "InterchangeBlueprintPipelineBase.h"    
#include "NiagaraDataInterfaceEmitterBinding.h"
#if WITH_EDITOR
#include "UObject/Package.h"
#include "UObject/UnrealType.h"
#include "UObject/UObjectIterator.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Engine/Blueprint.h"
#endif

#if WITH_EDITOR
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "UObject/UObjectIterator.h"
#endif

static bool EnsureContentFolderExists(const FString& ContentPath)
{
	// 仅处理 /Game 开头的路径（/Game、/Game/Sub/Path）
	if (!ContentPath.StartsWith(TEXT("/Game")))
	{
		return false;
	}
	// 去掉 "/Game"
	const FString RelPath = ContentPath.Len() > 5 ? ContentPath.RightChop(5) : FString();
	// 物理路径在 Content 下
	const FString TargetDir = FPaths::ProjectContentDir() / RelPath;
	return IFileManager::Get().MakeDirectory(*TargetDir, /*Tree*/true);
}

FInterchangeImportResult UPublishInterchangeUtility::ImportFBXWithPipelines(
	const FString& FbxFilePath,
	const FString& DestinationContentPath,
	const TArray<FSoftObjectPath>& PipelineStack,
	bool bAutomated,
	bool bReplaceExisting,
	bool bRunSynchronous
)
{
	FInterchangeImportResult Result;

	// 1) 基本检查
	if (!IFileManager::Get().FileExists(*FbxFilePath))
	{
		UE_LOG(LogTemp, Warning, TEXT("[ImportFBXWithPipelines] FBX not found: %s"), *FbxFilePath);
		return Result;
	}

	FString ContentPath = DestinationContentPath;
	if (!ContentPath.StartsWith(TEXT("/")))
	{
		ContentPath = TEXT("/") + ContentPath;
	}
	if (!ContentPath.StartsWith(TEXT("/Game")))
	{
		UE_LOG(LogTemp, Warning, TEXT("[ImportFBXWithPipelines] Destination must be under /Game: %s"), *ContentPath);
		return Result;
	}

	// 2) 确保内容目录存在（把 /Game/xxx 转到 Content\xxx 创建物理目录）
	if (!EnsureContentFolderExists(ContentPath))
	{
		UE_LOG(LogTemp, Warning, TEXT("[ImportFBXWithPipelines] Failed to ensure content folder: %s"), *ContentPath);
		// 不中断，ImportAsset 通常也能创建 Package；只是尽可能帮一把
	}

	// 3)（可选）开启 FBX Interchange 特性开关（UE 文档建议）
	if (IConsoleVariable* CVarFbx = IConsoleManager::Get().FindConsoleVariable(TEXT("Interchange.FeatureFlags.Import.FBX")))
	{
		CVarFbx->Set(1);
	}

	// 4) 取 Interchange 管理器 + SourceData
	UInterchangeManager* Manager = UInterchangeManager::GetInterchangeManagerScripted();
	if (!Manager)
	{
		UE_LOG(LogTemp, Error, TEXT("[ImportFBXWithPipelines] InterchangeManager is null"));
		return Result;
	}

	UInterchangeSourceData* SourceData = Manager->CreateSourceData(FbxFilePath);
	if (!SourceData)
	{
		UE_LOG(LogTemp, Error, TEXT("[ImportFBXWithPipelines] CreateSourceData failed: %s"), *FbxFilePath);
		return Result;
	}

	// 5) 可选：确认有对应的 Translator
	if (!Manager->CanTranslateSourceData(SourceData, /*bSceneImportOnly*/false))
	{
		UE_LOG(LogTemp, Warning, TEXT("[ImportFBXWithPipelines] No translator for: %s"), *FbxFilePath);
		// 继续尝试导入，某些格式可能仍可被管线处理
	}

	// 6) 组织导入参数（关键：OverridePipelines）
	FImportAssetParameters Params;
	Params.bIsAutomated    = bAutomated;
	Params.bReplaceExisting = bReplaceExisting;
	Params.bRunSynchronous = bRunSynchronous;
	Params.OverridePipelines = PipelineStack; // 多条管线按顺序执行

	// 7) 执行导入（同步），拿到导入对象数组
	TArray<UObject*> ImportedObjects;
	const bool bOk = Manager->ImportAsset(ContentPath, SourceData, Params, ImportedObjects);

	Result.bSuccess = bOk && ImportedObjects.Num() > 0;
	Result.ImportedObjects = MoveTemp(ImportedObjects);
	return Result;
}

FInterchangeImportResult UPublishInterchangeUtility::ImportFBXWithPipelinePathsAsString(
	const FString& FbxFilePath,
	const FString& DestinationContentPath,
	const TArray<FString>& PipelinePathStrings,
	bool bAutomated,
	bool bReplaceExisting,
	bool bRunSynchronous
)
{
	TArray<FSoftObjectPath> SoftPaths;
	SoftPaths.Reserve(PipelinePathStrings.Num());
	for (const FString& S : PipelinePathStrings)
	{
		SoftPaths.Add(FSoftObjectPath(S));
	}

	return ImportFBXWithPipelines(
		FbxFilePath,
		DestinationContentPath,
		SoftPaths,
		bAutomated,
		bReplaceExisting,
		bRunSynchronous
	);
}

// 传入的 StackName 就是项目设置里左侧条目的名字（比如 "Animations"）
FInterchangeImportResult UPublishInterchangeUtility::ImportFBX_UseProjectStack(
	const FString& FbxFilePath,
	const FString& DestinationContentPath,
	FName StackName,
	bool bAutomated /*=true*/,
	bool bReplaceExisting /*=false*/,
	bool bRunSynchronous /*=true*/
)
{
	// 1) 从项目设置里拿到该“管线栈”的 Pipelines（SoftObjectPath 集合）
	const UInterchangeProjectSettings* Settings = GetDefault<UInterchangeProjectSettings>();
	if (!Settings)
	{
		UE_LOG(LogTemp, Error, TEXT("[ImportFBX_UseProjectStack] InterchangeProjectSettings is null"));
		return FInterchangeImportResult();
	}

	const FInterchangePipelineStack* Stack =
		Settings->ContentImportSettings.PipelineStacks.Find(StackName); // <- 栈名索引
	if (!Stack)
	{
		UE_LOG(LogTemp, Error, TEXT("[ImportFBX_UseProjectStack] PipelineStack '%s' not found in Project Settings"),
			*StackName.ToString());
		return FInterchangeImportResult();
	}

	// 2) 直接把项目设置里的 Pipelines 作为 OverridePipelines
	const TArray<FSoftObjectPath>& PipelinesFromSettings = Stack->Pipelines; // 就是你截图里那两条
	if (PipelinesFromSettings.Num() == 0)
	{
		UE_LOG(LogTemp, Error, TEXT("[ImportFBX_UseProjectStack] PipelineStack '%s' has no pipelines"), *StackName.ToString());
		return FInterchangeImportResult();
	}

	// 3) 走你现有的 ImportFBXWithPipelines（维持一处导入逻辑）
	return ImportFBXWithPipelines(
		FbxFilePath,
		DestinationContentPath,
		PipelinesFromSettings,   // 关键：用项目设置里的那组管线
		bAutomated,
		bReplaceExisting,
		bRunSynchronous
	);
}





// 2) 导入函数里拼 OverridePipelines（把临时管线放最前）
FInterchangeImportResult UPublishInterchangeUtility::ImportFBX_UseProjectStack_WithSkeleton(
	const FString& FbxFilePath,
	const FString& DestinationContentPath,
	FName StackName,
	TSoftObjectPtr<UInterchangeBlueprintPipelineBase> Pipeline,
	TSoftObjectPtr<USkeleton> NewSkeleton,
	bool bAutomated /*= true*/,
	bool bReplaceExisting /*= false*/,
	bool bRunSynchronous /*= true*/
)
{
	// 先注入 Skeleton 到 Pipeline 的 SharedSettings
	const bool bInjected =
		UPublishInterchangeUtility::ReplaceSharedSettingsSkeleton(Pipeline, NewSkeleton);

	if (!bInjected)
	{
		UE_LOG(LogTemp, Error,
			TEXT("[ImportFBX_UseProjectStack_WithSkeletonPrepipe] 无法把 Skeleton(%s) 注入到管线蓝图(%s)的 SharedSettings。将继续执行导入。"),
			*NewSkeleton.ToSoftObjectPath().ToString(),
			*Pipeline.ToSoftObjectPath().ToString());

		// 如果你希望注入失败就直接终止导入，可以在这里直接返回一个空结果或失败结果：
		// FInterchangeImportResult Failed{};
		// return Failed;
	}
	else
	{
		UE_LOG(LogTemp, Display,
			TEXT("[ImportFBX_UseProjectStack_WithSkeletonPrepipe] 已注入 Skeleton 到管线蓝图，开始导入……"));
	}

	// 执行原有的基于 Project Stack 的导入
	FInterchangeImportResult Result = ImportFBX_UseProjectStack(
		FbxFilePath,
		DestinationContentPath,
		StackName,
		bAutomated,
		bReplaceExisting,
		bRunSynchronous);

	return Result;
}





bool UPublishInterchangeUtility::ReplaceSharedSettingsSkeleton(
	TSoftObjectPtr<UInterchangeBlueprintPipelineBase> Pipeline,
	TSoftObjectPtr<USkeleton> NewSkeleton)
{
#if !WITH_EDITOR
	return false;
#else
	UInterchangeBlueprintPipelineBase* PipelineBP = Pipeline.LoadSynchronous();
	USkeleton* SkeletonObj = NewSkeleton.LoadSynchronous();

	if (!PipelineBP || !SkeletonObj || !PipelineBP->GeneratedClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("ReplaceSharedSettingsSkeleton: 输入无效或 GeneratedClass 为空。"));
		return false;
	}

	// 确认类型
	UClass* GenClass = PipelineBP->GeneratedClass;
	if (!GenClass->IsChildOf(UInterchangeGenericAssetsPipeline::StaticClass()))
	{
		UE_LOG(LogTemp, Warning, TEXT("ReplaceSharedSettingsSkeleton: Pipeline 不是 UInterchangeGenericAssetsPipeline 的子类。"));
		return false;
	}

	// 编译一次，避免 CDO 不一致
	FKismetEditorUtilities::CompileBlueprint(PipelineBP);

	// 拿到 CDO
	UInterchangeGenericAssetsPipeline* CDO =
		Cast<UInterchangeGenericAssetsPipeline>(GenClass->GetDefaultObject());
	if (!CDO)
	{
		UE_LOG(LogTemp, Warning, TEXT("ReplaceSharedSettingsSkeleton: 无法获取 Pipeline CDO。"));
		return false;
	}

	// 目标：CDO->CommonSkeletalMeshesAndAnimationsProperties->Skeleton
	UInterchangeGenericCommonSkeletalMeshesAndAnimationsProperties* Shared =
	CDO->CommonSkeletalMeshesAndAnimationsProperties.Get(); // ← 用 Get() 取裸指针
	if (!Shared)
	{
		UE_LOG(LogTemp, Warning, TEXT("ReplaceSharedSettingsSkeleton: CommonSkeletalMeshesAndAnimationsProperties 为空。"));
		return false;
	}

	// 设置并标脏
	const USkeleton* Old = Shared->Skeleton.Get();
	if (Old == SkeletonObj)
	{
		UE_LOG(LogTemp, Display, TEXT("ReplaceSharedSettingsSkeleton: Skeleton 无变化（仍为 %s）。"), *SkeletonObj->GetName());
		return true;
	}

	CDO->Modify();
	Shared->Modify();

	Shared->Skeleton = SkeletonObj;  // 这是 InterchangeGenericAssetsPipelineSharedSettings.h 中的 TWeakObjectPtr<USkeleton>

	// （可选）如果你项目里使用了 CDO 的 ContentPathExistingSkeleton 来回显路径，可以同步一份：
	// CDO->ContentPathExistingSkeleton = FSoftObjectPath(SkeletonObj);

	PipelineBP->Modify();
	FBlueprintEditorUtils::MarkBlueprintAsModified(PipelineBP);
	PipelineBP->MarkPackageDirty();

	UE_LOG(LogTemp, Display, TEXT("ReplaceSharedSettingsSkeleton: 已将 %s 的 SharedSettings.Skeleton -> %s"),
		*PipelineBP->GetName(),
		*SkeletonObj->GetPathName());

	return true;
#endif
}





