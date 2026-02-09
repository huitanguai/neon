// Copyright 2025-2026 xc . All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "BoolColumn.h"
#include "EnumColumn.h"
#include "MultiEnumColumn.h"
#include "Chooser.h"
#include "ObjectClassColumn.h"
#include "ChooserTableUtility.generated.h"

template<typename TStruct>
static FInstancedStruct MakeInstancedStruct_T(const TStruct& Value)
{
	FInstancedStruct S;
	S.InitializeAs<TStruct>();
	*S.GetMutable<TStruct>() = Value;   // 拷贝到实例存储
	return S;
}

// 如需“只按类型默认构造”，也给一个无参版本
template<typename TStruct>
static FInstancedStruct MakeInstancedStruct_Default()
{
	FInstancedStruct S;
	S.InitializeAs<TStruct>();
	return S;
}


// 结构体：FObjectChooserObject
/**
 * 
 */
UENUM(BlueprintType)
enum class EChooserEnumCellValueBP : uint8
{
	MatchEqual,     // 等于 指定枚举
	MatchNotEqual,  // 不等于 指定枚举
	MatchAny        // 忽略（任意）
};

USTRUCT(BlueprintType)
struct FChooserCellData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	FInstancedStruct RowResult;

	UPROPERTY(BlueprintReadOnly)
	FInstancedStruct ColumnCondition;
};

UCLASS()
class NEONEDITOR_API UChooserTableUtility : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

	/** 添加 Bool 列，自动根据 ParamName 从 Parameters 中解析绑定 */
	UFUNCTION(CallInEditor, BlueprintCallable, Category = "Chooser Utility")
	static void AddBoolColumnFromParameters(UChooserTable* ChooserTable, FName ParamName);

	/** 添加 GameplayTag 列，自动绑定到 FGameplayTagContainer 类型 */
	UFUNCTION(CallInEditor, BlueprintCallable, Category = "Chooser Utility")
	static void AddGameplayTagColumnFromParameters(UChooserTable* ChooserTable, FName ParamName);

	/** 添加 Enum 列，自动绑定到指定 EnumType */
	UFUNCTION(CallInEditor, BlueprintCallable, Category = "Chooser Utility")
	static void AddEnumColumnFromParameters(UChooserTable* ChooserTable, FName ParamName);
	/** 添加 MultiEnum 列，自动绑定到指定 EnumType */
	UFUNCTION(CallInEditor, BlueprintCallable, Category = "Chooser Utility")
	static void AddEnumOrColumnFromParameters(UChooserTable* ChooserTable, FName ParamName);
	/** 添加 Float 列，自动绑定到 float 属性 */
	UFUNCTION(CallInEditor, BlueprintCallable, Category = "Chooser Utility")
	static void AddFloatColumnFromParameters(UChooserTable* ChooserTable, FName ParamName);

	/** 添加 Name 列，自动绑定到 FName 属性 */
	UFUNCTION(CallInEditor, BlueprintCallable, Category = "Chooser Utility")
	static void AddNameColumnFromParameters(UChooserTable* ChooserTable, FName ParamName);

	UFUNCTION(CallInEditor,BlueprintCallable, Category = "Chooser Utility")
	static void AddOutputStructColumnFromParameters(UChooserTable* ChooserTable, FName ParamName);

	// /** 
	//  * 路径为空则不创建并返回 nullptr；
	//  * 路径非空则逐层创建/复用子表并返回最深层子表。
	//  * 仅在编辑器里真正创建/挂接；运行时调用将返回 nullptr。
	//  */
	// UFUNCTION(CallInEditor, BlueprintCallable, Category="Chooser|Nested", meta=(DisplayName="Ensure Nested Chooser By Path"))
	// static UChooserTable* EnsureNestedChooserByPath(UChooserTable* RootChooser, const FString& DottedName);

	/**
	 * 仅查找，不创建；找不到返回 nullptr。
	 * 编辑器优先在 NestedChoosers 里按层级查；运行时退化为按 Outer 名称查找。
	 */

	
	UFUNCTION(BlueprintCallable, Category="Chooser|Nested")
	static UChooserTable* CreateChildChooserAtThisLevel(    UChooserTable* ParentChooser,const FString& ChildName);

	UFUNCTION(BlueprintCallable, Category="Chooser|Nested")
	static void AddResult(UChooserTable* ChooserTable ,UObject* Asset);

	/** 添加 Result  并返回行*/
	UFUNCTION(BlueprintCallable, Category = "Chooser Utility")
	static FInstancedStruct AddResult_ReturnRow(
		UChooserTable* ChooserTable, UObject* Asset, int32& OutRowIndex);
	

	

	
	UFUNCTION(BlueprintCallable, Category = "Chooser Utility")
	static bool SetBoolCellByParam(
	UChooserTable* ChooserTable,
	int32 RowIndex,
	FName ParamName,
	EBoolColumnCellValue NewCellValue,
	bool bCreateColumnIfMissing /*= true*/);

	UFUNCTION(BlueprintCallable, Category = "Chooser Utility")
	static bool SetGameplayTagCellByParam(
	UChooserTable* ChooserTable,
	int32 RowIndex,
	FName ParamName,
	const FGameplayTagContainer& NewTags,
	bool bCreateColumnIfMissing /*= true*/);
	

	UFUNCTION(BlueprintCallable, Category = "Chooser Utility")
	static bool SetEnumCellByParam(
		UChooserTable* ChooserTable,
		int32 RowIndex,
		FName ParamName,
		uint8 EnumValue,                              // ⚠ 当 NewCellValue=MatchAny 时会被忽略
		EChooserEnumCellValueBP NewCellValue = EChooserEnumCellValueBP::MatchEqual,
		bool bCreateColumnIfMissing = true);

	// 传“枚举数值数组”，每个值代表一个bit位（0..31），内部会 OR 成掩码
	UFUNCTION(BlueprintCallable, Category = "Chooser Utility")
	static bool SetMultiEnumCellByParam(
		UChooserTable* ChooserTable,
		int32 RowIndex,
		FName ParamName,
		const TArray<uint8>& EnumValues,
		bool bCreateColumnIfMissing = true);

	UFUNCTION(BlueprintCallable, Category = "Chooser Utility")
	static bool SetNameCellByParam(
		UChooserTable* ChooserTable,
		int32 RowIndex,
		FName ParamName,
		FName NewCellValue,
		bool bMatchEqual = true,
		bool bCreateColumnIfMissing = true);

	UFUNCTION(BlueprintCallable, Category = "Chooser Utility")
	static bool SetStructColumnCellByParam(
		UChooserTable* ChooserTable,
		int32 RowIndex,
		FName ParamName,
		const FInstancedStruct& NewCellValue,  // 输入的结构体新值
		bool bCreateColumnIfMissing );



	// 蓝图里：任意结构体 => FInstancedStruct
	UFUNCTION(BlueprintCallable, CustomThunk, meta=(DisplayName="Make InstancedStruct (Wildcard Struct)", CustomStructureParam="Value"))
	static FInstancedStruct MakeInstancedStruct_Wildcard(const int32& Value); // 形参占位，实际由 CustomThunk 读取

	// CustomThunk 实现
	DECLARE_FUNCTION(execMakeInstancedStruct_Wildcard);



	
	UFUNCTION(BlueprintCallable, Category = "Chooser")
	static void AddEvaluateResult(UChooserTable* ChooserTable, UChooserTable* ReferencedChooser);
	
	UFUNCTION(BlueprintCallable, Category = "Chooser")
	static void ModifyEvaluateResult(UChooserTable* ChooserTable, int32 RowIndex, UChooserTable* NewReferencedChooser);

	UFUNCTION(BlueprintCallable, Category = "Chooser")
	static void AddOrModifyObjectResult(UChooserTable* ChooserTable, int32 RowIndex, UObject* NewAsset);

	UFUNCTION(BlueprintCallable, Category = "Chooser")
	static void ModifyNestedChooserResult(UChooserTable* ParentChooser, int32 ParentResultIndex, int32 NestedResultIndex, UObject* NewAsset);
	
	UFUNCTION(BlueprintCallable, Category = "Chooser")
	static TArray<FInstancedStruct> GetNamedEvaluateChoosers(UChooserTable* Table, const FString& NameFilter);

	// 遍历 UChooserTable 的嵌套表（包括 FEvaluateChooser 和 NestedChoosers）并收集所有表
	UFUNCTION(BlueprintCallable, Category = "Chooser")
	static TArray<UChooserTable*> GetAllNestedChoosersRecursive(UChooserTable* RootTable);
	/** 获取 Chooser 的某一格（行列）数据 */
	UFUNCTION(BlueprintCallable, Category = "Chooser")
	static FChooserCellData GetChooserCell(UChooserTable* Table, int RowIndex, int ColumnIndex);
	/** 获取 Chooser 的某一格（行列）数据  将此数据转化为string*/
	UFUNCTION(BlueprintCallable, Category = "Chooser")
	static FString GetStructTypeName(const FInstancedStruct& Struct);
	/** 获取 Chooser 的某一格（行列）数据  拿到数据的更多信息并转为json**/
	UFUNCTION(BlueprintCallable, Category = "Chooser")
	static FString DumpInstancedStructToJson_Extended(const FInstancedStruct& Struct);
	/** 直接copy chooser table的数据n**/
	UFUNCTION(BlueprintCallable, Category="Chooser Utility")
	static void CopyChooserTableDataWithRename(
		UChooserTable* SourceTable,
		UChooserTable* TargetTable,
		const FString& ReplaceFrom,
		const FString& ReplaceTo);
	// UFUNCTION(BlueprintCallable, Category="Chooser Utility")
	// static UObject* FindAssetByName(const FString& AssetName);

	static void ClearTargetChoosers(UChooserTable* SourceTable, UChooserTable* TargetTable);
	
	static void ReplaceAssetPathsInStruct(
	void* StructMemory,
	const UStruct* StructType,
	const FString& ReplaceFrom,
	const FString& ReplaceTo);

	UFUNCTION(BlueprintCallable, Category="Chooser Utility")
	static FAssetData FindAssetByPartialName(const FString& AssetPath);

	
	static void OnReplaceChooserParams(UChooserTable* InChooserTable, FString ReplaceFrom,FString RelaceTo);
	UFUNCTION(BlueprintCallable, Category="Chooser Utility")
	static void ReplaceChooserParams(UChooserTable* InChooserTable, FString ReplaceFrom, FString ReplaceTo);

	static void OnCopyChooserAllData(UChooserTable* SourceChooserTable, UChooserTable* TargetChooserTable);
	UFUNCTION(BlueprintCallable, Category="Chooser Utility")
	static void CopyChooserAllData(UChooserTable* SourceChooserTable, UChooserTable* TargetChooserTable);

	UFUNCTION(BlueprintCallable, Category="Chooser Utility")
	static void ClearChooserTableAllData(UChooserTable* Table);

	/** 将一个 Struct 作为参数写入 Chooser 的 Table ▸ Parameters（ContextData） */
	UFUNCTION(BlueprintCallable, Category="Chooser|Parameters")
	static int32 EnsureStructParameter(
		UChooserTable* Table,
		UScriptStruct* StructType,
		bool bAsOutput,                  // false=Input(Read), true=Output(Write)
		bool bUnique = true              // 已存在则不重复添加；会把方向更新为期望值
	);

public:
	/** 验证CHT表的所有绑定是否有效 */
	UFUNCTION(BlueprintCallable, Category="Chooser|Validation")
	static bool ValidateChooserBindings(UChooserTable* ChooserTable, bool bRecursive, UPARAM(ref) TArray<FString>& AllErrors);

	/** 验证单个CHT表的绑定（不递归） */
	UFUNCTION(BlueprintCallable, Category="Chooser|Validation")
	static bool ValidateSingleChooserBindings(UChooserTable* ChooserTable, TArray<FString>& OutErrors);
	// 递归校验并修正（可先清空 UI 数组）
	UFUNCTION(BlueprintCallable, Category="Chooser Utility")
	static void ValidateAndFixChooserNestedTreeRecursive(UChooserTable* AnyTable, bool bHardReset = true);

private:
	static void DFS_CollectReachable(UChooserTable* Node, UChooserTable* Root,
		TSet<UChooserTable*>& Visited, TSet<UChooserTable*>& Reachable);
public:
	/** 检查 ChooserTable 内所有列的 Binding / 行数 等一致性问题。
	 *  @param Table     要检查的 ChooserTable（编辑器里选中资产即可）
	 *  @param OutIssues 发现的问题条目（若为空表示未发现问题）
	 *  @return true=未发现问题；false=存在问题
	 */
	UFUNCTION(BlueprintCallable, CallInEditor, Category="Neon|Chooser")
	static bool CheckColumnBindings(const UChooserTable* Table, TArray<FString>& OutIssues);

	
};
