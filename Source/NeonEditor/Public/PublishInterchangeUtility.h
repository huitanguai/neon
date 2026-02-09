// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "UObject/SoftObjectPath.h"
#include "CoreMinimal.h"
#include "InterchangePipelineBase.h"
#include "PublishInterchangeUtility.generated.h"
/** 导入结果 */
USTRUCT(BlueprintType)
struct FInterchangeImportResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category="Interchange")
	bool bSuccess = false;

	/** 用 TObjectPtr 包裹 UObject */
	UPROPERTY(BlueprintReadOnly, Category="Interchange")
	TArray<TObjectPtr<UObject>> ImportedObjects;
};

/**
 * 通过 Interchange 导入 FBX（可指定多个管线）
 */
UCLASS()
class NEONEDITOR_API UPublishInterchangeUtility : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * @param FbxFilePath              绝对文件路径（例如：C:/Project/xxx.fbx）
	 * @param DestinationContentPath   目标内容路径（例如：/Game/AAtest）
	 * @param PipelineStack            Interchange 管线资源路径数组（SoftObjectPath），顺序即执行顺序
	 * @param bAutomated               自动化导入（不弹窗）
	 * @param bReplaceExisting         是否覆盖已有资产
	 * @param bRunSynchronous          是否同步执行（通常建议 true，避免 BP 回调线程问题）
	 */
	UFUNCTION(BlueprintCallable, Category="Interchange")
	static FInterchangeImportResult ImportFBXWithPipelines(
		const FString& FbxFilePath,
		const FString& DestinationContentPath,
		const TArray<FSoftObjectPath>& PipelineStack,
		bool bAutomated /*= true*/,
		bool bReplaceExisting /*= false*/,
		bool bRunSynchronous /*= true*/
	);

	/** 便捷重载：用字符串数组传管线路径 */
	UFUNCTION(BlueprintCallable, Category="Interchange")
	static FInterchangeImportResult ImportFBXWithPipelinePathsAsString(
		const FString& FbxFilePath,
		const FString& DestinationContentPath,
		const TArray<FString>& PipelinePathStrings,
		bool bAutomated /*= true*/,
		bool bReplaceExisting /*= false*/,
		bool bRunSynchronous /*= true*/
	);
	UFUNCTION(BlueprintCallable, Category="Interchange")
	static FInterchangeImportResult ImportFBX_UseProjectStack(
	const FString& FbxFilePath,
	const FString& DestinationContentPath,
	FName StackName,
	bool bAutomated /*=true*/,
	bool bReplaceExisting /*=false*/,
	bool bRunSynchronous /*=true*/
);
	UFUNCTION(BlueprintCallable, Category="Interchange")
	static FInterchangeImportResult ImportFBX_UseProjectStack_WithSkeleton(
		const FString& FbxFilePath,
		const FString& DestinationContentPath,
		FName StackName,
		TSoftObjectPtr<UInterchangeBlueprintPipelineBase> Pipeline,
		TSoftObjectPtr<USkeleton> NewSkeleton,
		bool bAutomated = true,
		bool bReplaceExisting = false,
		bool bRunSynchronous = true
	);

	/** Pipeline 是 InterchangeBlueprintPipeline 软引用；NewSkeleton 是 Skeleton 软引用。返回是否替换成功。 */
	UFUNCTION(BlueprintCallable, CallInEditor, Category="Interchange|Pipeline")
	static bool ReplaceSharedSettingsSkeleton(
		TSoftObjectPtr<UInterchangeBlueprintPipelineBase> Pipeline,
		TSoftObjectPtr<USkeleton> NewSkeleton);

	
};


