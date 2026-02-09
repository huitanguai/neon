// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Engine/Blueprint.h"
#include "Engine/DataTable.h"
#include "NeonReplaceTagToolLibrary.generated.h"


/**
 * 
 */
UCLASS()
class NEONEDITOR_API UNeonReplaceTagToolLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
	 
public:
	/**
	 * 替换资产中包含指定GameplayTag的引用
	 * @param InAssetDataList 替换GameplayTag资产数据列表
	 * @param OldTag 旧的GameplayTag
	 * @param NewTag 新的GameplayTag
	 */
	UFUNCTION(BlueprintCallable)
	static void ReplaceTags(TArray<FAssetData> InAssetDataList, FGameplayTag OldTag, FGameplayTag NewTag);
	
	/**
	 * 获取资产中包含指定GameplayTag的引用
	 * @param FindTag 要查找的GameplayTag
	 * @return 资产数据列表
	 */
	UFUNCTION(BlueprintCallable)
	static TArray<FAssetData> GetTagReference(FGameplayTag FindTag);
	
	/**
	 * 查找资产中包含指定GameplayTag的引用路径
	 * @param OutTagReferences 输出的GameplayTag引用路径列表
	 * @param OutAssetDataList 输出的资产数据列表
	 * @param HandlePaths 处理的资产路径列表
	 * @param FindTag 要查找的GameplayTag
	 */
	UFUNCTION(BlueprintCallable)
	static void FindTagPaths(TArray<FString>& OutTagReferences, TArray<FAssetData> &OutAssetDataList, TArray<FName> HandlePaths, FGameplayTag FindTag);

	/**
	 * 替换资产中包含指定GameplayTag的引用
	 * @param AssetObject 资产对象
	 * @param OldTagName 旧的GameplayTag名称
	 * @param NewTag 新的GameplayTag
	 * @param bOnlyFind 是否仅查找不进行替换
	 * @return 是否成功替换
	 */
	static bool ReplaceTagAssetReferenceGameplayTag(
		UObject* AssetObject,
		const FName OldTagName, 
		FGameplayTag NewTag,
		bool bOnlyFind);
	
	/**
	 * 替换资产中包含指定GameplayTag的引用
	 * @param Object 要检查的对象
	 * @param OldTagTagName 旧的GameplayTag名称
	 * @param RootObject 根对象，用于避免循环引用
	 * @param VisitedObjects 已访问过的对象集合，用于避免重复检查
	 * @param NewTag 新的GameplayTag
	 * @param bOnlyFind 是否仅查找不进行替换
	 * @return 是否成功替换
	 */
	static bool ReplaceTagObjectContainGameplayTag(
		UObject* Object,
		const FName OldTagTagName, 
		UObject* RootObject, 
		TSet<const UObject*>& VisitedObjects, 
		FGameplayTag NewTag, 
		bool bOnlyFind);
	
	/**
	 * 替换资产中包含指定GameplayTag的引用
	 * @param Property 属性指针
	 * @param ValuePtr 属性值指针
	 * @param OldTagName 旧的GameplayTag名称
	 * @param RootObject 根对象，用于避免循环引用
	 * @param VisitedObjects 已访问过的对象集合，用于避免重复检查
	 * @param NewTag 新的GameplayTag
	 * @param bOnlyFind 是否仅查找不进行替换
	 * @return 是否成功替换
	 */
	static bool ReplaceTagPropertyValueContainGameplayTag(
		FProperty* Property,
		void* ValuePtr,
		const FName OldTagName,
		UObject* RootObject,
		TSet<const UObject*>& VisitedObjects,
		FGameplayTag NewTag, 
		bool bOnlyFind);
	
	/**
	 * 将文件进行迁出
	 * @param InAssetDataList 资产数据列表
	 * @param bShowConfirmation 是否显示确认弹窗
	 * @return 是否成功检查
	 */
	UFUNCTION(BlueprintCallable)
	static bool CheckoutFilesWithUE(const TArray<FAssetData>& InAssetDataList, bool bShowConfirmation = true);
	
	/**
	 * 加载指定多行包名中的资产
	 * @param PackageNameMultiline 多行包名，每个包名占一行
	 * @param OutAssets 输出的资产数据列表
	 */
	UFUNCTION(BlueprintCallable)
	static void LoadAssetsByPackageNamesIsMultiline(FString PackageNameMultiline, TArray<FAssetData>& OutAssets);
	
	/**
	 * 加载指定包名中的资产
	 * @param PackageNames 包名列表
	 * @param OutAssets 输出的资产数据列表
	 */
	UFUNCTION(BlueprintCallable)
	static void LoadAssetsByPackageNames(const TArray<FString>& PackageNames, TArray<FAssetData>& OutAssets);
	
	/**
	 * 获取资产的绝对文件名
	 * @param Asset 资产数据
	 * @return 资产的绝对文件名
	 */
	static FString GetAssetAbsoluteFilename(const FAssetData& Asset);
};
