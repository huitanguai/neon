// Copyright 2025-2026 xc . All Rights Reserved.

#include <functional>

#include "ChooserTableUtility.h"
// #include "ChooserBlueprintFunctionLibrary.h"
#include "Rootmotion/VMM_Types.h"
#include "UObject/Field.h"
#include "InstancedStruct.h"
#include "MultiEnumColumn.h"
#include "BoolColumn.h"
#include "UObject/Class.h"
#include "OutputStructColumn.h"
#include "ObjectChooser_Asset.h"
#include "UObject/UnrealType.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/Blueprint.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/AssetData.h"
#include "Animation/AnimSequence.h"  // 引入UAnimSequence类
#include "Chooser.h"
#include "StructUtils/InstancedStruct.h"
#include "Misc/ScopedSlowTask.h"
#include "ScopedTransaction.h"
#include "CoreMinimal.h"
// Filter 类型列
#include "GameplayTagColumn.h"
#include "GameplayTagQueryColumn.h"
#include "EnumColumn.h"
#include "FloatRangeColumn.h"
#include "Int32RangeColumn.h"
#include "NameColumn.h"
#include "ObjectColumn.h"
#include "ObjectClassColumn.h"
#include "UObject/Stack.h"
// Scoring 类型列
#include "FloatDistanceColumn.h"
// Output 类型列
#include "OutputBoolColumn.h"
#include "OutputEnumColumn.h"
#include "OutputFloatColumn.h"
#include "OutputGameplayTagQueryColumn.h"
#include "OutputObjectColumn.h"
// Random 类型列
#include "RandomizeColumn.h"
// 绑定支持
#include "ChooserPropertyAccess.h"
#include "IChooserParameterRandomize.h"


DEFINE_LOG_CATEGORY_STATIC(LogChooserDbg, Log, All);

static FORCEINLINE EEnumColumnCellValueComparison ToNative(EChooserEnumCellValueBP In)
{
	switch (In)
	{
	case EChooserEnumCellValueBP::MatchNotEqual: return EEnumColumnCellValueComparison::MatchNotEqual;
	case EChooserEnumCellValueBP::MatchAny:      return EEnumColumnCellValueComparison::MatchAny;
	default:                                     return EEnumColumnCellValueComparison::MatchEqual;
	}
}
struct FContextObjectTypeClass;
struct FContextObjectTypeStruct;

#pragma region 列操作 通用函数
// ====================== 公共辅助模板 ======================

// 泛型递归查找属性链
template<typename PropertyType>
static bool FindPropertyChainRecursive(UStruct* Root, FName Name, TArray<FName>& OutChain, int32 DepthLimit = 4)
{
    if (!Root || DepthLimit <= 0) return false;

    for (TFieldIterator<FProperty> It(Root, EFieldIteratorFlags::IncludeSuper); It; ++It)
    {
        FProperty* P = *It;
        if (P->GetFName() == Name && P->IsA<PropertyType>())
        {
            OutChain.Add(Name);
            return true;
        }
    }
    for (TFieldIterator<FProperty> It(Root, EFieldIteratorFlags::IncludeSuper); It; ++It)
    {
        if (FStructProperty* SP = CastField<FStructProperty>(*It))
        {
            TArray<FName> Sub;
            if (FindPropertyChainRecursive<PropertyType>(SP->Struct, Name, Sub, DepthLimit - 1))
            {
                OutChain.Add(SP->GetFName());
                OutChain.Append(Sub);
                return true;
            }
        }
    }
    return false;
}

// 泛型 Context + 属性链解析
template<typename PropertyType>
static bool ResolveContextAndChainForType(UChooserTable* Table, FName ParamName, int32& OutContextIndex, TArray<FName>& OutChain)
{
    if (!Table) return false;
    const auto Contexts = Table->GetContextData();

    for (int32 i = 0; i < Contexts.Num(); ++i)
    {
        if (const FContextObjectTypeClass* C = Contexts[i].GetPtr<FContextObjectTypeClass>())
        {
            if (UClass* Cls = const_cast<FContextObjectTypeClass*>(C)->Class)
            {
                if (FindPropertyChainRecursive<PropertyType>(Cls, ParamName, OutChain))
                {
                    OutContextIndex = i;
                    return true;
                }
            }
        }
        if (const FContextObjectTypeStruct* S = Contexts[i].GetPtr<FContextObjectTypeStruct>())
        {
            if (UScriptStruct* SS = const_cast<FContextObjectTypeStruct*>(S)->Struct)
            {
                if (FindPropertyChainRecursive<PropertyType>(SS, ParamName, OutChain))
                {
                    OutContextIndex = i;
                    return true;
                }
            }
        }
    }
    return false;
}

// ====================== AddBoolColumnFromParameters ======================
void UChooserTableUtility::AddBoolColumnFromParameters(UChooserTable* ChooserTable, FName ParamName)
{
    if (!ChooserTable) return;

    int32 ContextIndex = INDEX_NONE;
    TArray<FName> Chain;
    if (!ResolveContextAndChainForType<FBoolProperty>(ChooserTable, ParamName, ContextIndex, Chain))
    {
        UE_LOG(LogTemp, Warning, TEXT("Bool param '%s' not found"), *ParamName.ToString());
        return;
    }

    const int32 NumRows = FMath::Max(1, ChooserTable->ResultsStructs.Num());

    // 1) 先查有没有同绑定（ContextIndex + PropertyBindingChain）的 Bool 列
    for (FInstancedStruct& ColIS : ChooserTable->ColumnsStructs)
    {
        if (FBoolColumn* ExistingCol = ColIS.GetMutablePtr<FBoolColumn>())
        {
            if (const FBoolContextProperty* ExistingParam = ExistingCol->InputValue.GetPtr<FBoolContextProperty>())
            {
                if (ExistingParam->Binding.ContextIndex == ContextIndex
                    && ExistingParam->Binding.PropertyBindingChain == Chain)
                {
                    // 已存在：把行值长度对齐一下，然后退出
                    const int32 OldNum = ExistingCol->RowValuesWithAny.Num();
                    if (OldNum != NumRows)
                    {
                        ExistingCol->RowValuesWithAny.SetNum(NumRows, EAllowShrinking::No);
#if WITH_EDITOR
                        ChooserTable->Modify();
                        ChooserTable->MarkPackageDirty();
                        ChooserTable->Compile(true);
                        ChooserTable->PostEditChange();
#endif
                    }

                    UE_LOG(LogTemp, Log, TEXT("Bool column for '%s' already exists. Skipped creating."), *ParamName.ToString());
                    return;
                }
            }
        }
    }

    // 2) 没找到则创建
    FInstancedStruct NewColumn;
    NewColumn.InitializeAs<FBoolColumn>();
    FBoolColumn& Column = NewColumn.GetMutable<FBoolColumn>();

    Column.InputValue.InitializeAs<FBoolContextProperty>();
    FBoolContextProperty& Param = Column.InputValue.GetMutable<FBoolContextProperty>();
    Param.Binding.ContextIndex = ContextIndex;
    Param.Binding.PropertyBindingChain = Chain;
    Param.Binding.DisplayName = ParamName.ToString(); // 如需去掉 b 前缀可改用 FName::NameToDisplayString

    Column.RowValuesWithAny.Init(EBoolColumnCellValue::MatchAny, NumRows);

    ChooserTable->ColumnsStructs.Add(MoveTemp(NewColumn));
#if WITH_EDITOR
    ChooserTable->Modify();
    ChooserTable->MarkPackageDirty();
    ChooserTable->Compile(true);
    ChooserTable->PostEditChange();
#endif
}


void UChooserTableUtility::AddGameplayTagColumnFromParameters(UChooserTable* ChooserTable, FName ParamName)
{
    if (!ChooserTable) return;

    int32 ContextIndex = INDEX_NONE;
    TArray<FName> Chain;
    if (!ResolveContextAndChainForType<FStructProperty>(ChooserTable, ParamName, ContextIndex, Chain))
    {
        UE_LOG(LogTemp, Warning, TEXT("Tag param '%s' not found"), *ParamName.ToString());
        return;
    }

    const int32 NumRows = FMath::Max(1, ChooserTable->ResultsStructs.Num());

    // 1) 查找是否已有同绑定（ContextIndex + PropertyBindingChain）的 GameplayTag 列
    for (FInstancedStruct& ColIS : ChooserTable->ColumnsStructs)
    {
        if (FGameplayTagColumn* ExistingCol = ColIS.GetMutablePtr<FGameplayTagColumn>())
        {
            // InputValue 里应是 FGameplayTagContextProperty（或派生自 FChooserParameterGameplayTagBase）
            if (const FGameplayTagContextProperty* ExistingParam = ExistingCol->InputValue.GetPtr<FGameplayTagContextProperty>())
            {
                if (ExistingParam->Binding.ContextIndex == ContextIndex
                    && ExistingParam->Binding.PropertyBindingChain == Chain)
                {
                    // 已存在：只做行数对齐，然后退出
                    if (ExistingCol->RowValues.Num() != NumRows)
                    {
                        ExistingCol->RowValues.SetNum(NumRows, EAllowShrinking::No);  
#if WITH_EDITOR
                        ChooserTable->Modify();
                        ChooserTable->MarkPackageDirty();
                        ChooserTable->Compile(true);
                        ChooserTable->PostEditChange();
#endif
                    }

                    UE_LOG(LogTemp, Log, TEXT("GameplayTag column for '%s' already exists. Skipped creating."), *ParamName.ToString());
                    return;
                }
            }
        }
    }

    // 2) 不存在则创建新列
    FInstancedStruct NewColumn;
    NewColumn.InitializeAs<FGameplayTagColumn>();
    FGameplayTagColumn& Column = NewColumn.GetMutable<FGameplayTagColumn>();

    Column.InputValue.InitializeAs<FGameplayTagContextProperty>();
    FGameplayTagContextProperty& Param = Column.InputValue.GetMutable<FGameplayTagContextProperty>();
    Param.Binding.ContextIndex = ContextIndex;
    Param.Binding.PropertyBindingChain = Chain;
    Param.Binding.DisplayName = ParamName.ToString();

    // 给每行预留一个默认值（空 tag / 默认容器）
    Column.RowValues.SetNum(NumRows, EAllowShrinking::No);  

    ChooserTable->ColumnsStructs.Add(MoveTemp(NewColumn));
#if WITH_EDITOR
    ChooserTable->Modify();
    ChooserTable->MarkPackageDirty();
    ChooserTable->Compile(true);
    ChooserTable->PostEditChange();
#endif
}


static bool FindEnumPropertyChainAndType(UStruct* Root, FName Name, TArray<FName>& OutChain, const UEnum*& OutEnum, int32 DepthLimit = 6)
{
    if (!Root || DepthLimit <= 0) return false;

    // 1) 先在当前层找完全同名字段
    for (TFieldIterator<FProperty> It(Root, EFieldIteratorFlags::IncludeSuper); It; ++It)
    {
        FProperty* P = *It;
        if (P->GetFName() != Name) continue;

        if (const FEnumProperty* EnumProp = CastField<FEnumProperty>(P))
        {
            OutEnum = EnumProp->GetEnum();
            if (OutEnum)
            {
                OutChain.Add(Name);
                return true;
            }
        }
        else if (const FByteProperty* ByteProp = CastField<FByteProperty>(P))
        {
            // byte 也可能携带枚举
            if (ByteProp->Enum)
            {
                OutEnum = ByteProp->Enum;
                OutChain.Add(Name);
                return true;
            }
        }
        // 同名但不是枚举：直接失败（避免误绑）
        return false;
    }

    // 2) 否则向下递归所有 struct 字段
    for (TFieldIterator<FProperty> It(Root, EFieldIteratorFlags::IncludeSuper); It; ++It)
    {
        if (FStructProperty* SP = CastField<FStructProperty>(*It))
        {
            TArray<FName> SubChain;
            const UEnum* FoundEnum = nullptr;
            if (FindEnumPropertyChainAndType(SP->Struct, Name, SubChain, FoundEnum, DepthLimit - 1))
            {
                OutChain.Add(SP->GetFName());
                OutChain.Append(SubChain);
                OutEnum = FoundEnum;
                return true;
            }
        }
    }
    return false;
}

// ====== 辅助：在 Chooser 的 ContextData 中解析：ContextIndex + 属性链 + UEnum* ======
static bool ResolveEnumContextChainAndType(
    UChooserTable* Table, FName ParamName,
    int32& OutContextIndex, TArray<FName>& OutChain, const UEnum*& OutEnum)
{
    if (!Table) return false;
    const auto Contexts = Table->GetContextData();

    for (int32 i = 0; i < Contexts.Num(); ++i)
    {
        if (const FContextObjectTypeClass* C = Contexts[i].GetPtr<FContextObjectTypeClass>())
        {
            if (UClass* Cls = const_cast<FContextObjectTypeClass*>(C)->Class)
            {
                TArray<FName> Chain;
                const UEnum* EnumType = nullptr;
                if (FindEnumPropertyChainAndType(Cls, ParamName, Chain, EnumType))
                {
                    OutContextIndex = i;
                    OutChain = MoveTemp(Chain);
                    OutEnum = EnumType;
                    return true;
                }
            }
        }
        else if (const FContextObjectTypeStruct* S = Contexts[i].GetPtr<FContextObjectTypeStruct>())
        {
            if (UScriptStruct* SS = const_cast<FContextObjectTypeStruct*>(S)->Struct)
            {
                TArray<FName> Chain;
                const UEnum* EnumType = nullptr;
                if (FindEnumPropertyChainAndType(SS, ParamName, Chain, EnumType))
                {
                    OutContextIndex = i;
                    OutChain = MoveTemp(Chain);
                    OutEnum = EnumType;
                    return true;
                }
            }
        }
    }
    return false;
}

void UChooserTableUtility::AddEnumColumnFromParameters(UChooserTable* ChooserTable, FName ParamName)
{
    if (!ChooserTable) return;

    int32 ContextIndex = INDEX_NONE;
    TArray<FName> Chain;
    const UEnum* EnumType = nullptr;

    if (!ResolveEnumContextChainAndType(ChooserTable, ParamName, ContextIndex, Chain, EnumType) || !EnumType)
    {
        UE_LOG(LogTemp, Warning, TEXT("AddEnumColumnFromParameters: 未在 Context 中解析到枚举字段 '%s' 或其 UEnum 无效。"), *ParamName.ToString());
        return;
    }

    // 计算当前应有的行数（编辑器使用 ResultsStructs，运行库使用 CookedResults）
    const int32 NumRows =
    #if WITH_EDITORONLY_DATA
        FMath::Max(1, ChooserTable->ResultsStructs.Num()); // 结果行数据存在 ResultsStructs
    #else
        FMath::Max(1, ChooserTable->CookedResults.Num());
    #endif

    // 1) 查找是否已有同绑定（ContextIndex + PropertyBindingChain）的 Enum 列
    for (FInstancedStruct& ColIS : ChooserTable->ColumnsStructs) // 列容器 ColumnsStructs
    {
        if (FEnumColumn* ExistingCol = ColIS.GetMutablePtr<FEnumColumn>())
        {
            if (const FEnumContextProperty* ExistingParam = ExistingCol->InputValue.GetPtr<FEnumContextProperty>())
            {
                const bool bBindingMatch =
                    (ExistingParam->Binding.ContextIndex == ContextIndex) &&
                    (ExistingParam->Binding.PropertyBindingChain == Chain);

                if (bBindingMatch)
                {
                    // 可选：校验枚举类型一致性
                    const UEnum* ExistingEnum = ExistingParam->Binding.Enum;
                    if (ExistingEnum && ExistingEnum != EnumType)
                    {
                        UE_LOG(LogTemp, Warning,
                               TEXT("AddEnumColumnFromParameters: 绑定相同但 UEnum 不一致（已有=%s，新建=%s），保持原值不改。"),
                               *ExistingEnum->GetName(), *EnumType->GetName());
                    }

                    // 行数对齐
                    if (ExistingCol->RowValues.Num() != NumRows)
                    {
                        ExistingCol->RowValues.SetNum(NumRows, EAllowShrinking::No);
                    }

#if WITH_EDITOR
                    ChooserTable->Modify();
                    ChooserTable->MarkPackageDirty();
                    ChooserTable->Compile(true);
                    ChooserTable->PostEditChange();
#endif
                    UE_LOG(LogTemp, Log, TEXT("Enum column for '%s' already exists. Skipped creating."), *ParamName.ToString());
                    return;
                }
            }
        }
    }

    // 2) 不存在则创建新列
    FInstancedStruct NewColumn;
    NewColumn.InitializeAs<FEnumColumn>();
    FEnumColumn& Column = NewColumn.GetMutable<FEnumColumn>();

    Column.InputValue.InitializeAs<FEnumContextProperty>();
    FEnumContextProperty& InParam = Column.InputValue.GetMutable<FEnumContextProperty>();
    InParam.Binding.ContextIndex = ContextIndex;
    InParam.Binding.PropertyBindingChain = Chain;
    InParam.Binding.Enum = EnumType;   // 把推断到的枚举类型写入 Binding

    // 行数对齐（每行一个 FChooserEnumRowData）
    Column.RowValues.SetNum(NumRows, EAllowShrinking::No);  

    ChooserTable->ColumnsStructs.Add(MoveTemp(NewColumn));
#if WITH_EDITOR
    ChooserTable->Modify();
    ChooserTable->MarkPackageDirty();
    ChooserTable->Compile(true);
    ChooserTable->PostEditChange();
#endif
}

void UChooserTableUtility::AddEnumOrColumnFromParameters(UChooserTable* ChooserTable, FName ParamName)
{
    if (!ChooserTable) return;

    int32 ContextIndex = INDEX_NONE;
    TArray<FName> Chain;
    const UEnum* EnumType = nullptr;

    // 从 Context 里推断出枚举字段和 UEnum
    if (!ResolveEnumContextChainAndType(ChooserTable, ParamName, ContextIndex, Chain, EnumType) || !EnumType)
    {
        UE_LOG(LogTemp, Warning, TEXT("AddEnumOrColumnFromParameters: 未在 Context 中解析到枚举字段 '%s' 或其 UEnum 无效。"), *ParamName.ToString());
        return;
    }

    // 当前应有的行数（编辑器/运行库）
    const int32 NumRows =
    #if WITH_EDITORONLY_DATA
        FMath::Max(1, ChooserTable->ResultsStructs.Num());
    #else
        FMath::Max(1, ChooserTable->CookedResults.Num());
    #endif
    // 以上数组分别是表的“行集合”和“列集合”，列的 RowValues 需要与结果行数对齐 :contentReference[oaicite:2]{index=2} :contentReference[oaicite:3]{index=3}

    // 1) 查找是否已有同绑定（ContextIndex + PropertyBindingChain）的 Enum(Or) 列
    for (FInstancedStruct& ColIS : ChooserTable->ColumnsStructs)
    {
        if (FMultiEnumColumn* ExistingCol = ColIS.GetMutablePtr<FMultiEnumColumn>())
        {
            if (const FEnumContextProperty* ExistingParam = ExistingCol->InputValue.GetPtr<FEnumContextProperty>())
            {
                const bool bBindingMatch =
                    (ExistingParam->Binding.ContextIndex == ContextIndex) &&
                    (ExistingParam->Binding.PropertyBindingChain == Chain);

                if (bBindingMatch)
                {
#if WITH_EDITORONLY_DATA
                    // 可选：校验枚举类型一致（FEnumContextProperty::Binding.Enum 仅编辑器可见） :contentReference[oaicite:4]{index=4}
                    const UEnum* ExistingEnum = ExistingParam->Binding.Enum;
                    if (ExistingEnum && ExistingEnum != EnumType)
                    {
                        UE_LOG(LogTemp, Warning,
                               TEXT("AddEnumOrColumnFromParameters: 绑定相同但 UEnum 不一致（已有=%s，新建=%s），保持原列不改。"),
                               *ExistingEnum->GetName(), *EnumType->GetName());
                    }
#endif
                    // 行数对齐
                    if (ExistingCol->RowValues.Num() != NumRows)
                    {
                        ExistingCol->RowValues.SetNum(NumRows, EAllowShrinking::No);  
                    }

#if WITH_EDITOR
                    ChooserTable->Modify();
                    ChooserTable->MarkPackageDirty();
                    ChooserTable->Compile(true);
                    ChooserTable->PostEditChange();
#endif
                    UE_LOG(LogTemp, Log, TEXT("Enum(Or) column for '%s' already exists. Skipped creating."), *ParamName.ToString());
                    return;
                }
            }
        }
    }

    // 2) 不存在则创建新列：FMultiEnumColumn（Enum (Or)）
    FInstancedStruct NewColumn;
    NewColumn.InitializeAs<FMultiEnumColumn>();
    FMultiEnumColumn& Column = NewColumn.GetMutable<FMultiEnumColumn>();

    // 绑定到 Context 的枚举属性（用 FEnumContextProperty 写入 Binding + EnumType）
    Column.InputValue.InitializeAs<FEnumContextProperty>();
    FEnumContextProperty& InParam = Column.InputValue.GetMutable<FEnumContextProperty>();
    InParam.Binding.ContextIndex = ContextIndex;
    InParam.Binding.PropertyBindingChain = Chain;
#if WITH_EDITORONLY_DATA
    InParam.Binding.Enum = EnumType; // 供编辑器获取枚举元信息显示/校验 :contentReference[oaicite:5]{index=5}
#endif

    // 行值对齐（每行一个 FChooserMultiEnumRowData；Value=0 表示 ANY） :contentReference[oaicite:6]{index=6} :contentReference[oaicite:7]{index=7}
    Column.RowValues.SetNum(NumRows, EAllowShrinking::No);  

    // 入表
    ChooserTable->ColumnsStructs.Add(MoveTemp(NewColumn));
#if WITH_EDITOR
    ChooserTable->Modify();
    ChooserTable->MarkPackageDirty();
    ChooserTable->Compile(true);
    ChooserTable->PostEditChange();
#endif
}
// ====================== AddFloatColumnFromParameters ======================
void UChooserTableUtility::AddFloatColumnFromParameters(UChooserTable* ChooserTable, FName ParamName)
{
    if (!ChooserTable) return;
    int32 ContextIndex = INDEX_NONE;
    TArray<FName> Chain;
    if (!ResolveContextAndChainForType<FFloatProperty>(ChooserTable, ParamName, ContextIndex, Chain))
    {
        UE_LOG(LogTemp, Warning, TEXT("Float param '%s' not found"), *ParamName.ToString());
        return;
    }

    FInstancedStruct NewColumn;
    NewColumn.InitializeAs<FFloatRangeColumn>();
    FFloatRangeColumn& Column = NewColumn.GetMutable<FFloatRangeColumn>();
    Column.InputValue.InitializeAs<FFloatContextProperty>();
    auto& Param = Column.InputValue.GetMutable<FFloatContextProperty>();
    Param.Binding.ContextIndex = ContextIndex;
    Param.Binding.PropertyBindingChain = Chain;
    Param.Binding.DisplayName = ParamName.ToString();

    int32 NumRows = FMath::Max(1, ChooserTable->ResultsStructs.Num());
    Column.RowValues.SetNum(NumRows);

    ChooserTable->ColumnsStructs.Add(MoveTemp(NewColumn));
#if WITH_EDITOR
    ChooserTable->Modify(); ChooserTable->MarkPackageDirty(); ChooserTable->Compile(true); ChooserTable->PostEditChange();
#endif
}

void UChooserTableUtility::AddNameColumnFromParameters(UChooserTable* ChooserTable, FName ParamName)
{
    if (!ChooserTable) return;

    int32 ContextIndex = INDEX_NONE;
    TArray<FName> Chain;
    if (!ResolveContextAndChainForType<FNameProperty>(ChooserTable, ParamName, ContextIndex, Chain))
    {
        UE_LOG(LogTemp, Warning, TEXT("Name param '%s' not found"), *ParamName.ToString());
        return;
    }

    const int32 NumRows = FMath::Max(1, ChooserTable->ResultsStructs.Num());

    // 1) 查找是否已有同绑定的 Name 列
    for (FInstancedStruct& ColIS : ChooserTable->ColumnsStructs)
    {
        if (FChooserNameColumn* ExistingCol = ColIS.GetMutablePtr<FChooserNameColumn>())
        {
            if (const FNameContextProperty* ExistingParam = ExistingCol->InputValue.GetPtr<FNameContextProperty>())
            {
                if (ExistingParam->Binding.ContextIndex == ContextIndex
                    && ExistingParam->Binding.PropertyBindingChain == Chain)
                {
                    const int32 OldNum = ExistingCol->RowValues.Num();
                    if (OldNum != NumRows)
                    {
                        ExistingCol->RowValues.SetNum(NumRows, EAllowShrinking::No);
#if WITH_EDITOR
                        ChooserTable->Modify();
                        ChooserTable->MarkPackageDirty();
                        ChooserTable->Compile(true);
                        ChooserTable->PostEditChange();
#endif
                    }

                    UE_LOG(LogTemp, Log, TEXT("Name column for '%s' already exists. Skipped creating."), *ParamName.ToString());
                    return;
                }
            }
        }
    }

    // 2) 没找到则创建
    FInstancedStruct NewColumn;
    NewColumn.InitializeAs<FChooserNameColumn>();
    FChooserNameColumn& Column = NewColumn.GetMutable<FChooserNameColumn>();

    Column.InputValue.InitializeAs<FNameContextProperty>();
    FNameContextProperty& Param = Column.InputValue.GetMutable<FNameContextProperty>();
    Param.Binding.ContextIndex = ContextIndex;
    Param.Binding.PropertyBindingChain = Chain;
    Param.Binding.DisplayName = ParamName.ToString();

    Column.RowValues.Init(FChooserNameRowData(), NumRows);

    ChooserTable->ColumnsStructs.Add(MoveTemp(NewColumn));
#if WITH_EDITOR
    ChooserTable->Modify();
    ChooserTable->MarkPackageDirty();
    ChooserTable->Compile(true);
    ChooserTable->PostEditChange();
#endif
}


static void InitStructArrayWithType(TArray<FInstancedStruct>& Arr, int32 NewNum, UScriptStruct* StructType)
{
	Arr.SetNum(NewNum, EAllowShrinking::No);
	for (int32 i = 0; i < Arr.Num(); ++i)
	{
		if (!Arr[i].IsValid() || Arr[i].GetScriptStruct() != StructType)
		{
			Arr[i].InitializeAs(StructType);
		}
	}
}

// 1) 从 Context 下标拿到根 UStruct（可能是 UClass 或 UScriptStruct）
static const UStruct* GetRootStructFromContext(const UChooserTable* Table, int32 ContextIndex)
{
    if (!Table)
    {
        UE_LOG(LogTemp, Warning, TEXT("[GetRootStructFromContext] Table is null."));
        return nullptr;
    }

    TConstArrayView<FInstancedStruct> Contexts = Table->GetContextData();
    UE_LOG(LogTemp, Warning, TEXT("[GetRootStructFromContext] Contexts.Num=%d, RequestIndex=%d"),
        Contexts.Num(), ContextIndex);

    if (!Contexts.IsValidIndex(ContextIndex))
    {
        UE_LOG(LogTemp, Warning, TEXT("[GetRootStructFromContext] Invalid ContextIndex=%d."), ContextIndex);
        return nullptr;
    }

    if (const FContextObjectTypeClass* C = Contexts[ContextIndex].GetPtr<FContextObjectTypeClass>())
    {
        const UClass* Cls = C->Class.Get();
        UE_LOG(LogTemp, Warning, TEXT("[GetRootStructFromContext] Use Class context: %s (%p)"),
            Cls ? *Cls->GetName() : TEXT("nullptr"), Cls);
        return Cls;          // UClass*
    }
    if (const FContextObjectTypeStruct* S = Contexts[ContextIndex].GetPtr<FContextObjectTypeStruct>())
    {
        const UScriptStruct* SS = S->Struct.Get();
        UE_LOG(LogTemp, Warning, TEXT("[GetRootStructFromContext] Use Struct context: %s (%p)"),
            SS ? *SS->GetName() : TEXT("nullptr"), SS);
        return SS;           // UScriptStruct*
    }

    UE_LOG(LogTemp, Warning, TEXT("[GetRootStructFromContext] Context[%d] is neither Class nor Struct."), ContextIndex);
    return nullptr;
}

// 2) 按链从 Root 逐层找到最终 FProperty*
//    仅支持中间层为 struct/object；需要数组/字典/InstancedStruct时可在此扩展
static FProperty* FollowPropertyChain(const UStruct* Root, const TArray<FName>& Chain)
{
    if (!Root)
    {
        UE_LOG(LogTemp, Warning, TEXT("[FollowPropertyChain] Root is null."));
        return nullptr;
    }

    FString ChainStr;
    for (int32 i = 0; i < Chain.Num(); ++i)
    {
        ChainStr += Chain[i].ToString();
        if (i + 1 < Chain.Num()) ChainStr += TEXT(".");
    }

    UE_LOG(LogTemp, Warning, TEXT("[FollowPropertyChain] Root=%s (%p), Chain=[%s]"),
        *Root->GetName(), Root, *ChainStr);

    const UStruct* Cursor = Root;
    FProperty* Curr = nullptr;

    for (int32 i = 0; i < Chain.Num(); ++i)
    {
        const FName Segment = Chain[i];
        UE_LOG(LogTemp, Warning, TEXT("  [FollowPropertyChain] Step %d/%d: Find '%s' in '%s'"),
            i + 1, Chain.Num(), *Segment.ToString(), *Cursor->GetName());

        Curr = Cursor->FindPropertyByName(Segment);
        if (!Curr)
        {
            UE_LOG(LogTemp, Warning, TEXT("  [FollowPropertyChain]   ! Property '%s' NOT found in '%s'"),
                *Segment.ToString(), *Cursor->GetName());
            return nullptr;
        }

        UE_LOG(LogTemp, Warning, TEXT("  [FollowPropertyChain]   + Found prop: %s (%s)"),
            *Curr->GetName(), Curr->GetClass() ? *Curr->GetClass()->GetName() : TEXT("NoClass"));

        if (i + 1 < Chain.Num())
        {
            if (const FStructProperty* SP = CastField<FStructProperty>(Curr))
            {
                const UScriptStruct* Next = SP->Struct;
                UE_LOG(LogTemp, Warning, TEXT("  [FollowPropertyChain]   > Dive into struct: %s (%p)"),
                    Next ? *Next->GetName() : TEXT("nullptr"), Next);
                Cursor = Next;
            }
            else if (const FObjectProperty* OP = CastField<FObjectProperty>(Curr))
            {
                const UClass* Next = OP->PropertyClass;
                UE_LOG(LogTemp, Warning, TEXT("  [FollowPropertyChain]   > Dive into object class: %s (%p)"),
                    Next ? *Next->GetName() : TEXT("nullptr"), Next);
                Cursor = Next;
            }
            else
            {
                UE_LOG(LogTemp, Warning, TEXT("  [FollowPropertyChain]   ! Middle segment '%s' is unsupported type: %s"),
                    *Segment.ToString(),
                    Curr->GetClass() ? *Curr->GetClass()->GetName() : TEXT("NoClass"));
                return nullptr;
            }
        }
    }

    UE_LOG(LogTemp, Warning, TEXT("[FollowPropertyChain] Reached tail property: %s (%s)"),
        Curr ? *Curr->GetName() : TEXT("nullptr"),
        (Curr && Curr->GetClass()) ? *Curr->GetClass()->GetName() : TEXT("NoClass"));
    return Curr;
}

// 3) 解析 ContextIndex + Chain，并返回尾端 TProperty*
template<typename TProperty>
inline bool ResolveContextAndChainForTypeEx(
    UChooserTable* ChooserTable,
    FName ParamName,
    int32& OutContextIndex,
    TArray<FName>& OutChain,
    TProperty*& OutFoundProp)
{
    OutFoundProp = nullptr;

    UE_LOG(LogTemp, Warning, TEXT("[ResolveEx] ParamName='%s'"), *ParamName.ToString());

    // 先走你原来的解析
    if (!ResolveContextAndChainForType<TProperty>(ChooserTable, ParamName, OutContextIndex, OutChain))
    {
        UE_LOG(LogTemp, Warning, TEXT("[ResolveEx] ResolveContextAndChainForType FAILED for '%s'."), *ParamName.ToString());

        // ===== 仅在失败时做排查日志：把所有 Context 根类型与其【顶层】属性列出来 =====
        TConstArrayView<FInstancedStruct> Contexts = ChooserTable ? ChooserTable->GetContextData() : TConstArrayView<FInstancedStruct>();
        UE_LOG(LogTemp, Warning, TEXT("[ResolveEx][Debug] Contexts.Num=%d"), Contexts.Num());

        for (int32 i = 0; i < Contexts.Num(); ++i)
        {
            const UStruct* Root = nullptr;
            const TCHAR* Kind = TEXT("Unknown");

            if (const FContextObjectTypeClass* C = Contexts[i].GetPtr<FContextObjectTypeClass>())
            {
                Root = C->Class.Get();
                Kind = TEXT("Class");
            }
            else if (const FContextObjectTypeStruct* S = Contexts[i].GetPtr<FContextObjectTypeStruct>())
            {
                Root = S->Struct.Get();
                Kind = TEXT("Struct");
            }

            UE_LOG(LogTemp, Warning, TEXT("[ResolveEx][Debug]  - Ctx[%d]: Kind=%s, Root=%s (%p)"),
                i, Kind, Root ? *Root->GetName() : TEXT("nullptr"), Root);

            if (!Root) continue;

            int32 NameMatchTopLevel = 0;

            // 顶层属性枚举（含父类/父结构）
            for (TFieldIterator<FProperty> It(Root, EFieldIteratorFlags::IncludeSuper); It; ++It)
            {
                FProperty* P = *It;
                const bool bNameMatch = (P->GetFName() == ParamName);
                if (bNameMatch) ++NameMatchTopLevel;

                UE_LOG(LogTemp, Warning, TEXT("    [Top] %s : %s%s"),
                    *P->GetName(),
                    P->GetClass() ? *P->GetClass()->GetName() : TEXT("NoClass"),
                    bNameMatch ? TEXT("   <-- name MATCH") : TEXT(""));
            }

            UE_LOG(LogTemp, Warning, TEXT("    [Summary] Top-level name matches for '%s' in Ctx[%d] = %d"),
                *ParamName.ToString(), i, NameMatchTopLevel);
        }

        UE_LOG(LogTemp, Warning, TEXT("[ResolveEx][Hint] 如果上面所有 Context 的顶层都没有 '%s'：")
            TEXT("1) 确认 Chooser 的 Context 里真的 UPROPERTY 声明了该字段；")
            TEXT("2) 若字段在内层结构，请确保你的 FindPropertyChainRecursive 能按【叶子名】递归匹配，或传入完整链名；")
            TEXT("3) 字段类型需与模板 TProperty 匹配（此处是 %s）。"),
            *ParamName.ToString(), *TProperty::StaticClass()->GetName());

        return false;
    }

    // 走到这里说明拿到了 ContextIndex + Chain，继续原有流程
    FString ChainStr;
    for (int32 i = 0; i < OutChain.Num(); ++i)
    {
        ChainStr += OutChain[i].ToString();
        if (i + 1 < OutChain.Num()) ChainStr += TEXT(".");
    }
    UE_LOG(LogTemp, Warning, TEXT("[ResolveEx] Parsed ContextIndex=%d, Chain=[%s]"),
        OutContextIndex, *ChainStr);

    const UStruct* Root = GetRootStructFromContext(ChooserTable, OutContextIndex);
    UE_LOG(LogTemp, Warning, TEXT("[ResolveEx] Root=%s (%p)"),
        Root ? *Root->GetName() : TEXT("nullptr"), Root);

    if (!Root)
    {
        UE_LOG(LogTemp, Warning, TEXT("[ResolveEx] GetRootStructFromContext returned nullptr."));
        return false;
    }

    if (FProperty* Tail = FollowPropertyChain(Root, OutChain))
    {
        OutFoundProp = CastField<TProperty>(Tail);
        UE_LOG(LogTemp, Warning, TEXT("[ResolveEx] Tail prop: %s (%s), Cast to %s: %s"),
            Tail ? *Tail->GetName() : TEXT("nullptr"),
            (Tail && Tail->GetClass()) ? *Tail->GetClass()->GetName() : TEXT("NoClass"),
            *TProperty::StaticClass()->GetName(),
            OutFoundProp ? TEXT("SUCCESS") : TEXT("FAIL"));
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("[ResolveEx] FollowPropertyChain FAILED."));
    }

    return OutFoundProp != nullptr;
}

static bool ResolveStructContextChainAndType(
	UChooserTable* Table, FName ParamName,
	int32& OutContextIndex, TArray<FName>& OutChain,
	UScriptStruct*& OutStructType)
{
	OutStructType = nullptr;

	// 先按“字段”解析
	FStructProperty* StructProp = nullptr;
	if (ResolveContextAndChainForTypeEx<FStructProperty>(Table, ParamName, OutContextIndex, OutChain, StructProp))
	{
		if (StructProp && StructProp->Struct)
		{
			OutStructType = StructProp->Struct;
			UE_LOG(LogTemp, Warning, TEXT("[ResolveStruct] Field OK: Ctx=%d Chain=%d TailProp=%s StructType=%s"),
				OutContextIndex, OutChain.Num(),
				StructProp ? *StructProp->GetName() : TEXT("null"),
				*GetNameSafe(OutStructType));
			return true;
		}
	}

	// ---- 兜底：把 ParamName 视为“Context 根结构名”（例如 LocomotionParams）----
	const FString Target = ParamName.ToString();
	TConstArrayView<FInstancedStruct> Contexts = Table ? Table->GetContextData() : TConstArrayView<FInstancedStruct>();
	UE_LOG(LogTemp, Warning, TEXT("[ResolveStruct][Fallback] Try match ParamName='%s' to Context root struct. CtxNum=%d"),
		*Target, Contexts.Num());

	for (int32 i = 0; i < Contexts.Num(); ++i)
	{
		if (const FContextObjectTypeStruct* CtxS = Contexts[i].GetPtr<FContextObjectTypeStruct>())
		{
			UScriptStruct* SS = CtxS->Struct.Get();
			const FString RootName = GetNameSafe(SS);

			// 精确匹配 或 忽略前缀 'F' 的匹配（FLocomotionParams vs LocomotionParams）
			const bool bMatch = (RootName == Target) || (RootName.Len() > 1 && RootName[0] == 'F' && RootName.Mid(1) == Target);

			UE_LOG(LogTemp, Warning, TEXT("  [Fallback] Ctx[%d] Root=%s (%p) match=%s"),
				i, *RootName, SS, bMatch ? TEXT("YES") : TEXT("no"));

			if (bMatch && SS)
			{
				OutContextIndex = i;
				OutChain.Reset();               // 根结构本身，无字段链
				OutStructType = SS;

				UE_LOG(LogTemp, Warning, TEXT("[ResolveStruct][Fallback] Match root struct: Ctx=%d StructType=%s"),
					OutContextIndex, *GetNameSafe(OutStructType));
				return true;
			}
		}
	}

	UE_LOG(LogTemp, Warning, TEXT("[ResolveStruct] FAILED for ParamName='%s' (no field, no root match)"), *Target);
	return false;
}

void UChooserTableUtility::AddOutputStructColumnFromParameters(UChooserTable* ChooserTable, FName ParamName)
{
	if (!ChooserTable) return;

	int32 ContextIndex = INDEX_NONE;
	TArray<FName> Chain;
	UScriptStruct* StructType = nullptr;

	// 自动解析：找到 Struct 属性的绑定与结构体类型（支持你已有的“根即目标”的回退）
	if (!ResolveStructContextChainAndType(ChooserTable, ParamName, ContextIndex, Chain, StructType) || !StructType)
	{
		UE_LOG(LogTemp, Warning, TEXT("Struct param '%s' not found or type unresolved."), *ParamName.ToString());
		return;
	}

	const bool bBindToRoot = (Chain.Num() == 0); // 关键：若链为空，表示“绑定到根结构体本身”
	const int32 NumRows = FMath::Max(1, ChooserTable->ResultsStructs.Num());

	UE_LOG(LogTemp, Warning, TEXT("[OutputStruct] Param='%s' Ctx=%d ChainLen=%d StructType=%s BindToRoot=%s"),
		*ParamName.ToString(), ContextIndex, Chain.Num(), *GetNameSafe(StructType), bBindToRoot ? TEXT("TRUE") : TEXT("FALSE"));

	// 1) 先查是否已有同绑定（ContextIndex + PropertyBindingChain）的 OutputStruct 列
	for (FInstancedStruct& ColIS : ChooserTable->ColumnsStructs)
	{
		if (FOutputStructColumn* ExistingCol = ColIS.GetMutablePtr<FOutputStructColumn>())
		{
			if (const FStructContextProperty* ExistingParam = ExistingCol->InputValue.GetPtr<FStructContextProperty>())
			{
				const bool bSameBinding =
					(ExistingParam->Binding.ContextIndex == ContextIndex) &&
					(ExistingParam->Binding.PropertyBindingChain == Chain);

				if (bSameBinding)
				{
					// 若绑定一致但“根绑定标志”不同，修正
					if (ExistingParam->Binding.IsBoundToRoot != bBindToRoot)
					{
#if WITH_EDITOR
						UE_LOG(LogTemp, Warning,
							TEXT("[OutputStruct] Fix IsBoundToRoot: %s -> %s (Param=%s)"),
							ExistingParam->Binding.IsBoundToRoot ? TEXT("TRUE") : TEXT("FALSE"),
							bBindToRoot ? TEXT("TRUE") : TEXT("FALSE"),
							*ParamName.ToString());
						ChooserTable->Modify();
#endif
						const_cast<FStructContextProperty*>(ExistingParam)->Binding.IsBoundToRoot = bBindToRoot;
					}

					// 若类型不同，提示并修正
					if (ExistingParam->Binding.StructType != StructType)
					{
#if WITH_EDITOR
						UE_LOG(LogTemp, Warning,
							TEXT("OutputStruct column '%s' binding matched but struct type changed: %s -> %s. Fixing types..."),
							*ParamName.ToString(),
							*GetNameSafe(ExistingParam->Binding.StructType),
							*GetNameSafe(StructType));
#endif
						const_cast<FStructContextProperty*>(ExistingParam)->Binding.StructType = StructType;

#if WITH_EDITORONLY_DATA
						if (!ExistingCol->DefaultRowValue.IsValid() ||
							ExistingCol->DefaultRowValue.GetScriptStruct() != StructType)
						{
							ExistingCol->DefaultRowValue.InitializeAs(StructType);
						}
#endif
						if (!ExistingCol->FallbackValue.IsValid() ||
							ExistingCol->FallbackValue.GetScriptStruct() != StructType)
						{
							ExistingCol->FallbackValue.InitializeAs(StructType);
						}
						InitStructArrayWithType(ExistingCol->RowValues, ExistingCol->RowValues.Num(), StructType);

#if WITH_EDITOR
						ExistingCol->StructTypeChanged();
#endif
					}

					// 行数对齐
					if (ExistingCol->RowValues.Num() != NumRows)
					{
						InitStructArrayWithType(ExistingCol->RowValues, NumRows, StructType);
#if WITH_EDITOR
						ChooserTable->Modify();
						ChooserTable->MarkPackageDirty();
						ChooserTable->Compile(true);
						ChooserTable->PostEditChange();
#endif
					}

					UE_LOG(LogTemp, Log, TEXT("OutputStruct column for '%s' already exists. Synced rows."), *ParamName.ToString());
					return;
				}
			}
		}
	}

	// 2) 没找到则创建
	FInstancedStruct NewColumnIS;
	NewColumnIS.InitializeAs<FOutputStructColumn>();
	FOutputStructColumn& NewCol = NewColumnIS.GetMutable<FOutputStructColumn>();

	// 设置输入绑定为 StructContextProperty
	NewCol.InputValue.InitializeAs<FStructContextProperty>();
	FStructContextProperty& Param = NewCol.InputValue.GetMutable<FStructContextProperty>();
	Param.Binding.ContextIndex = ContextIndex;
	Param.Binding.PropertyBindingChain = Chain;
	Param.Binding.IsBoundToRoot = bBindToRoot; // 关键：根绑定
	Param.Binding.StructType = StructType;     // 仅编辑器侧保存类型信息
	Param.Binding.DisplayName = ParamName.ToString();

	UE_LOG(LogTemp, Warning, TEXT("[OutputStruct] New Binding: Ctx=%d ChainLen=%d IsRoot=%s StructType=%s"),
		ContextIndex, Chain.Num(), bBindToRoot ? TEXT("TRUE") : TEXT("FALSE"), *GetNameSafe(StructType));

	// 初始化默认值、兜底值、行值数组为正确的结构体类型
#if WITH_EDITORONLY_DATA
	NewCol.DefaultRowValue.InitializeAs(StructType);
#endif
	NewCol.FallbackValue.InitializeAs(StructType);
	InitStructArrayWithType(NewCol.RowValues, NumRows, StructType);

	// 加入表并编译
	ChooserTable->ColumnsStructs.Add(MoveTemp(NewColumnIS));
#if WITH_EDITOR
	ChooserTable->Modify();
	ChooserTable->MarkPackageDirty();
	ChooserTable->Compile(true);
	ChooserTable->PostEditChange();
#endif

	UE_LOG(LogTemp, Log, TEXT("Created OutputStruct column for '%s' with struct type '%s'."), *ParamName.ToString(), *GetNameSafe(StructType));
}

#pragma endregion //列操作

#pragma region 创建子表结构
// 最简单易用：在当前层级上找/建一个名为 ChildName 的子表并连接成一条嵌套行
UChooserTable* UChooserTableUtility::CreateChildChooserAtThisLevel(
    UChooserTable* ParentChooser,
    const FString& ChildName)
{
    if (!ParentChooser || ChildName.IsEmpty())
    {
        return nullptr;
    }

    // 统一锚点：以真正 Root 为 Outer（避免 _0/_1 命名）
    UChooserTable* Root = ParentChooser->GetRootChooser() ? ParentChooser->GetRootChooser() : ParentChooser;

    // 1) 在父表已有的结果行中查找“指向子表且名字匹配”的条目（支持 FNestedChooser / FEvaluateChooser）
    auto GetChildFromResult = [](const FInstancedStruct& Res) -> UChooserTable*
    {
        if (!Res.IsValid()) return nullptr;
        const UScriptStruct* Ty = Res.GetScriptStruct();
        if (Ty == FNestedChooser::StaticStruct())
        {
            const FNestedChooser& N = Res.Get<FNestedChooser>();
            return N.Chooser;
        }
        if (Ty == FEvaluateChooser::StaticStruct())
        {
            const FEvaluateChooser& E = Res.Get<FEvaluateChooser>();
            return E.Chooser;
        }
        return nullptr;
    };

    for (const FInstancedStruct& Res : ParentChooser->ResultsStructs)
    {
        if (UChooserTable* Child = GetChildFromResult(Res))
        {
            if (Child->GetName() == ChildName)
            {
                // 复用时顺手统一 RootChooser（防御）
                if (Child->RootChooser != Root)
                {
#if WITH_EDITOR
                    Child->Modify();
#endif
                    Child->RootChooser = Root;
                }
                return Child;
            }
        }
    }

    // 2) 没找到：尝试在 Root 下复用同名对象（避免 NewObject 生成 _0/_1）
    UChooserTable* NewOrExistingChild = FindObject<UChooserTable>(Root, *ChildName);
    if (!NewOrExistingChild)
    {
        // 3) 仍然没有 => 正式创建子表（Outer=Root，名称=ChildName）
#if WITH_EDITOR
        const FScopedTransaction Tx(NSLOCTEXT("Chooser", "CreateChildChooserAtThisLevel", "Create Nested Chooser"));
        Root->Modify();
        ParentChooser->Modify();
#endif
        NewOrExistingChild = NewObject<UChooserTable>(Root, UChooserTable::StaticClass(), *ChildName, RF_Transactional);
        if (!NewOrExistingChild) return nullptr;
    }
    else
    {
#if WITH_EDITOR
        ParentChooser->Modify();
#endif
    }

    // 统一 RootChooser
    if (NewOrExistingChild->RootChooser != Root)
    {
#if WITH_EDITOR
        NewOrExistingChild->Modify();
#endif
        NewOrExistingChild->RootChooser = Root;
    }

    // 4) 在父表末尾插入一条 “指向该子表” 的结果行（使用 FNestedChooser）
    {
        FInstancedStruct NewRes;
        NewRes.InitializeAs<FNestedChooser>();
        NewRes.GetMutable<FNestedChooser>().Chooser = NewOrExistingChild;
        ParentChooser->ResultsStructs.Add(MoveTemp(NewRes));
    }

#if WITH_EDITOR
    // 5) 同步编辑器侧的 NestedChoosers，保证树视图可见
    //    若你有 RebuildNestedTreeFromResults，可直接调用它；否则最简单是调用 AddNestedChooser
#if WITH_EDITORONLY_DATA
    {
        bool bListed = false;
        for (UChooserTable* C : ParentChooser->NestedChoosers)
        {
            if (C == NewOrExistingChild) { bListed = true; break; }
        }
        if (!bListed)
        {
            ParentChooser->AddNestedChooser(NewOrExistingChild);
        }
    }
#endif

    // 6) 编译 + 脏包 + 刷新
    Root->Compile(true);
    Root->MarkPackageDirty();
    Root->PostEditChange();
#endif

    return NewOrExistingChild;
}
#pragma endregion

#pragma region Result相关
void UChooserTableUtility::AddResult(UChooserTable* ChooserTable, UObject* Asset)
{
	if (!ChooserTable || !Asset)
	{
		UE_LOG(LogTemp, Error, TEXT("AddResult: Invalid ChooserTable or Asset."));
		return;
	}

#if WITH_EDITOR
	const FScopedTransaction Tx(NSLOCTEXT("Chooser", "AddResult", "Add Chooser Result Row"));
	ChooserTable->Modify();
#endif

	// 新建一行结果：FAssetChooser（硬引用）
	FInstancedStruct NewResult;
	NewResult.InitializeAs(FAssetChooser::StaticStruct());
	NewResult.GetMutable<FAssetChooser>().Asset = Asset;

	// 追加到行尾
	const int32 NewRowIndex = ChooserTable->ResultsStructs.Add(MoveTemp(NewResult));

#if WITH_EDITOR
	// 同步内部状态并刷新 UI
	ChooserTable->Compile(true);
	ChooserTable->MarkPackageDirty();
	ChooserTable->PostEditChange();
#endif

	UE_LOG(LogTemp, Log, TEXT("AddResult: Row %d set to asset %s on %s"),
		NewRowIndex, *Asset->GetName(), *ChooserTable->GetName());
}

FInstancedStruct UChooserTableUtility::AddResult_ReturnRow(
	UChooserTable* ChooserTable, UObject* Asset, int32& OutRowIndex)
{
	FInstancedStruct Empty;
	if (!ChooserTable || !Asset)
	{
		UE_LOG(LogTemp, Error, TEXT("AddResult: Invalid ChooserTable or Asset."));
		return Empty;
	}

#if WITH_EDITOR
	const FScopedTransaction Tx(NSLOCTEXT("Chooser", "AddResult", "Add Chooser Result Row"));
	ChooserTable->Modify();
#endif

	// 1) 组装一行硬引用结果
	FInstancedStruct NewResult;
	NewResult.InitializeAs(FAssetChooser::StaticStruct());
	NewResult.GetMutable<FAssetChooser>().Asset = Asset; // FAssetChooser::Asset :contentReference[oaicite:7]{index=7}

	// 2) 追加：这里用“拷贝添加”，以便返回一份同内容的行（或先做一份 ReturnCopy 再 move 也可以）
	OutRowIndex = ChooserTable->ResultsStructs.Add(NewResult); // ResultsStructs 承载所有行 :contentReference[oaicite:8]{index=8}

	// 3) 确保所有列的“行值数组”长度与行数一致（新增一行时补一个默认值）
	const int32 NumRows = ChooserTable->ResultsStructs.Num();
	for (FInstancedStruct& ColIS : ChooserTable->ColumnsStructs) // ColumnsStructs 承载所有列 :contentReference[oaicite:9]{index=9}
	{
		if (FBoolColumn* BoolCol = ColIS.GetMutablePtr<FBoolColumn>())
		{
			BoolCol->RowValuesWithAny.SetNum(NumRows); // 行值数组应与结果行对齐 :contentReference[oaicite:10]{index=10}
			BoolCol->RowValuesWithAny[OutRowIndex] = EBoolColumnCellValue::MatchAny; // 默认先给 Any :contentReference[oaicite:11]{index=11}
		}
		// 其他列类型按需在此补默认单元值……
	}

#if WITH_EDITOR
	ChooserTable->Compile(true);
	ChooserTable->MarkPackageDirty();
	ChooserTable->PostEditChange();
#endif

	return NewResult; // 按你需求返回一份 FInstancedStruct
}
#pragma endregion

#pragma region 设置行属性具体值
bool UChooserTableUtility::SetBoolCellByParam(
	UChooserTable* ChooserTable,
	int32 RowIndex,
	FName ParamName,
	EBoolColumnCellValue NewCellValue,
	bool bCreateColumnIfMissing /*= true*/)
{
	if (!ChooserTable || !ChooserTable->ResultsStructs.IsValidIndex(RowIndex))
		return false;

	int32 ContextIndex = INDEX_NONE;
	TArray<FName> Chain;
	if (!ResolveContextAndChainForType<FBoolProperty>(ChooserTable, ParamName, ContextIndex, Chain))
		return false;

	FBoolColumn* TargetCol = nullptr;

	// 1) 在现有列中查找匹配绑定的 Bool 列
	for (FInstancedStruct& ColIS : ChooserTable->ColumnsStructs)
	{
		if (FBoolColumn* C = ColIS.GetMutablePtr<FBoolColumn>())
		{
			const FBoolContextProperty* P = C->InputValue.GetPtr<FBoolContextProperty>();
			if (P && P->Binding.ContextIndex == ContextIndex
				  && P->Binding.PropertyBindingChain == Chain) // 绑定信息来源：FChooserPropertyBinding :contentReference[oaicite:12]{index=12}
			{
				TargetCol = C;
				break;
			}
		}
	}

	// 2) 没找到就创建一列
	if (!TargetCol && bCreateColumnIfMissing)
	{
		AddBoolColumnFromParameters(ChooserTable, ParamName);
		TargetCol = ChooserTable->ColumnsStructs.Last().GetMutablePtr<FBoolColumn>();
	}
	if (!TargetCol) return false;

	// 3) 确保行值数组长度与结果行一致，然后写入该行
	TargetCol->RowValuesWithAny.SetNum(ChooserTable->ResultsStructs.Num()); // 对齐长度（列行值应与结果行数一致）:contentReference[oaicite:13]{index=13}
	TargetCol->RowValuesWithAny[RowIndex] = NewCellValue;                   // Bool 列的 RowValuesWithAny 单元值写入 :contentReference[oaicite:14]{index=14}

#if WITH_EDITOR
	ChooserTable->Modify();
	ChooserTable->MarkPackageDirty();
	ChooserTable->Compile(true);
	ChooserTable->PostEditChange();
#endif
	return true;
}

// 直接写入一个 GameplayTagContainer
bool UChooserTableUtility::SetGameplayTagCellByParam(
	UChooserTable* ChooserTable,
	int32 RowIndex,
	FName ParamName,
	const FGameplayTagContainer& NewTags,
	bool bCreateColumnIfMissing /*= true*/)
{
	if (!ChooserTable || !ChooserTable->ResultsStructs.IsValidIndex(RowIndex))
		return false;

	int32 ContextIndex = INDEX_NONE;
	TArray<FName> Chain;
	// 解析到 FGameplayTagContainer（结构体属性）
	if (!ResolveContextAndChainForType<FStructProperty>(ChooserTable, ParamName, ContextIndex, Chain))
		return false;

	FGameplayTagColumn* TargetCol = nullptr;

	// 1) 在现有列中查找匹配绑定（ContextIndex + PropertyBindingChain）的 GameplayTag 列
	for (FInstancedStruct& ColIS : ChooserTable->ColumnsStructs)
	{
		if (FGameplayTagColumn* C = ColIS.GetMutablePtr<FGameplayTagColumn>())
		{
			const FGameplayTagContextProperty* P = C->InputValue.GetPtr<FGameplayTagContextProperty>(); // 列输入类型
			if (P && P->Binding.ContextIndex == ContextIndex
				  && P->Binding.PropertyBindingChain == Chain) // 绑定匹配
			{
				TargetCol = C;
				break;
			}
		}
	}

	// 2) 未找到则按需创建
	if (!TargetCol && bCreateColumnIfMissing)
	{
		AddGameplayTagColumnFromParameters(ChooserTable, ParamName);
		TargetCol = ChooserTable->ColumnsStructs.Last().GetMutablePtr<FGameplayTagColumn>();
	}
	if (!TargetCol) return false;

	// 3) 行数对齐，再写入该行的 Tag 容器
	TargetCol->RowValues.SetNum(ChooserTable->ResultsStructs.Num()); // RowValues 必须与结果行等长 :contentReference[oaicite:3]{index=3}
	TargetCol->RowValues[RowIndex] = NewTags;

#if WITH_EDITOR
	ChooserTable->Modify();
	ChooserTable->MarkPackageDirty();
	ChooserTable->Compile(true);
	ChooserTable->PostEditChange();
#endif
	return true;
}


bool UChooserTableUtility::SetEnumCellByParam(
    UChooserTable* ChooserTable,
    int32 RowIndex,
    FName ParamName,
    uint8 EnumValue,
    EChooserEnumCellValueBP NewCellValue,
    bool bCreateColumnIfMissing)
{
    if (!ChooserTable || !ChooserTable->ResultsStructs.IsValidIndex(RowIndex))
        return false;

    // 解析绑定 & UEnum
    int32 ContextIndex = INDEX_NONE;
    TArray<FName> Chain;
    const UEnum* EnumType = nullptr;
    if (!ResolveEnumContextChainAndType(ChooserTable, ParamName, ContextIndex, Chain, EnumType) || !EnumType)
        return false;

    // 找已存在列
    FEnumColumn* TargetCol = nullptr;
    for (FInstancedStruct& ColIS : ChooserTable->ColumnsStructs)
    {
        if (FEnumColumn* C = ColIS.GetMutablePtr<FEnumColumn>())
        {
            if (const FEnumContextProperty* P = C->InputValue.GetPtr<FEnumContextProperty>())
            {
                if (P->Binding.ContextIndex == ContextIndex &&
                    P->Binding.PropertyBindingChain == Chain)
                {
                    TargetCol = C; break;
                }
            }
        }
    }

    // 按需创建
    if (!TargetCol && bCreateColumnIfMissing)
    {
        AddEnumColumnFromParameters(ChooserTable, ParamName);
        TargetCol = ChooserTable->ColumnsStructs.Last().GetMutablePtr<FEnumColumn>();
    }
    if (!TargetCol) return false;

    // 行数对齐
    TargetCol->RowValues.SetNum(ChooserTable->ResultsStructs.Num());

    // 写入该行
    FChooserEnumRowData& Cell = TargetCol->RowValues[RowIndex];
    Cell.Comparison = ToNative(NewCellValue);

    if (NewCellValue == EChooserEnumCellValueBP::MatchAny)
    {
        // 忽略此列：Value 无意义，清零更直观
        Cell.Value = 0;
    }
    else
    {
        // 仅当 Equal/NotEqual 时才用到枚举值
        Cell.Value = static_cast<uint8>(FMath::Clamp(EnumValue, 0, 255));
    }

#if WITH_EDITOR
    ChooserTable->Modify();
    ChooserTable->MarkPackageDirty();
    ChooserTable->Compile(true);
    ChooserTable->PostEditChange();
#endif
    return true;
}

bool UChooserTableUtility::SetNameCellByParam(
    UChooserTable* ChooserTable,
    int32 RowIndex,
    FName ParamName,
    FName NewCellValue,
    bool bMatchEqual,
    bool bCreateColumnIfMissing)
{
    if (!ChooserTable || !ChooserTable->ResultsStructs.IsValidIndex(RowIndex))
        return false;

    int32 ContextIndex = INDEX_NONE;
    TArray<FName> Chain;
    if (!ResolveContextAndChainForType<FNameProperty>(ChooserTable, ParamName, ContextIndex, Chain))
        return false;

    FChooserNameColumn* TargetCol = nullptr;

    // 1) 查找匹配的列
    for (FInstancedStruct& ColIS : ChooserTable->ColumnsStructs)
    {
        if (FChooserNameColumn* C = ColIS.GetMutablePtr<FChooserNameColumn>())
        {
            const FNameContextProperty* P = C->InputValue.GetPtr<FNameContextProperty>();
            if (P && P->Binding.ContextIndex == ContextIndex
                  && P->Binding.PropertyBindingChain == Chain)
            {
                TargetCol = C;
                break;
            }
        }
    }

    // 2) 没找到就创建
    if (!TargetCol && bCreateColumnIfMissing)
    {
        AddNameColumnFromParameters(ChooserTable, ParamName);
        TargetCol = ChooserTable->ColumnsStructs.Last().GetMutablePtr<FChooserNameColumn>();
    }
    if (!TargetCol) return false;

    // 3) 设置单元格值
    TargetCol->RowValues.SetNum(ChooserTable->ResultsStructs.Num());
    FChooserNameRowData& Cell = TargetCol->RowValues[RowIndex];
    Cell.Comparison = bMatchEqual ? ENameColumnCellValueComparison::MatchEqual : ENameColumnCellValueComparison::MatchNotEqual;
    Cell.Value = NewCellValue;

#if WITH_EDITOR
    ChooserTable->Modify();
    ChooserTable->MarkPackageDirty();
    ChooserTable->Compile(true);
    ChooserTable->PostEditChange();
#endif
    return true;
}




static uint32 BuildMaskFromValues(const TArray<uint8>& Values)
{
	uint32 Mask = 0;
	for (uint8 V : Values)
	{
		if (V < 32)
		{
			Mask |= (1u << static_cast<uint32>(V));
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("MultiEnum: value %u out of [0,31], ignored."), V);
		}
	}
	return Mask;
}


bool UChooserTableUtility::SetMultiEnumCellByParam(
	UChooserTable* ChooserTable,
	int32 RowIndex,
	FName ParamName,
	const TArray<uint8>& EnumValues,
	bool bCreateColumnIfMissing)
{
	if (!ChooserTable || !ChooserTable->ResultsStructs.IsValidIndex(RowIndex))
		return false;

	// 解析绑定 & UEnum（与 Enum 列相同）
	int32 ContextIndex = INDEX_NONE;
	TArray<FName> Chain;
	const UEnum* EnumType = nullptr;
	if (!ResolveEnumContextChainAndType(ChooserTable, ParamName, ContextIndex, Chain, EnumType) || !EnumType)
		return false;

	// 查找已存在的 Enum(Or) 列（绑定一致）
	FMultiEnumColumn* TargetCol = nullptr;
	for (FInstancedStruct& ColIS : ChooserTable->ColumnsStructs)
	{
		if (FMultiEnumColumn* C = ColIS.GetMutablePtr<FMultiEnumColumn>())
		{
			if (const FEnumContextProperty* P = C->InputValue.GetPtr<FEnumContextProperty>())
			{
				if (P->Binding.ContextIndex == ContextIndex &&
					P->Binding.PropertyBindingChain == Chain)
				{
					TargetCol = C; break;
				}
			}
		}
	}

	// 未找到则创建（你之前实现的 AddEnumOrColumnFromParameters）
	if (!TargetCol && bCreateColumnIfMissing)
	{
		AddEnumOrColumnFromParameters(ChooserTable, ParamName);
		TargetCol = ChooserTable->ColumnsStructs.Last().GetMutablePtr<FMultiEnumColumn>();
	}
	if (!TargetCol) return false;

	// 行数对齐：列的 RowValues 必须与结果行数一致
	TargetCol->RowValues.SetNum(ChooserTable->ResultsStructs.Num()); // 【行数需与结果行匹配】【turn15file10†Chooser.h†L12-L19】【turn15file10†Chooser.h†L43-L46】

	// 写入该行：把枚举值数组 OR 成掩码；0 表示 Any
	const uint32 NewMask = BuildMaskFromValues(EnumValues);
	FChooserMultiEnumRowData& Cell = TargetCol->RowValues[RowIndex];
	Cell.Value = NewMask; // 0=Any；否则与 (1<<当前枚举值) 做按位与判定【turn15file2†MultiEnumColumn.h†L22-L28】

#if WITH_EDITOR
	ChooserTable->Modify();
	ChooserTable->MarkPackageDirty();
	ChooserTable->Compile(true);
	ChooserTable->PostEditChange();
#endif
	return true;
}


bool UChooserTableUtility::SetStructColumnCellByParam(
    UChooserTable* ChooserTable,
    int32 RowIndex,
    FName ParamName,
    const FInstancedStruct& NewCellValue,
    bool bCreateColumnIfMissing /*= true*/)
{
    UE_LOG(LogTemp, Warning, TEXT("[SetStruct] Enter Param='%s' Row=%d CreateIfMissing=%s Table=%s(%p)"),
        *ParamName.ToString(), RowIndex, bCreateColumnIfMissing?TEXT("TRUE"):TEXT("FALSE"),
        ChooserTable? *ChooserTable->GetName():TEXT("nullptr"), ChooserTable);

    if (!ChooserTable)
    {
        UE_LOG(LogTemp, Warning, TEXT("[SetStruct] FAIL: Table is null."));
        return false;
    }

    const int32 NumResults = ChooserTable->ResultsStructs.Num();
    UE_LOG(LogTemp, Warning, TEXT("[SetStruct] Results=%d Columns=%d"),
        NumResults, ChooserTable->ColumnsStructs.Num());

    if (!ChooserTable->ResultsStructs.IsValidIndex(RowIndex))
    {
        UE_LOG(LogTemp, Warning, TEXT("[SetStruct] FAIL: Row %d out of range [0,%d)."), RowIndex, NumResults);
        return false;
    }

    // 新值类型
    const UScriptStruct* InStructType = NewCellValue.GetScriptStruct();
    UE_LOG(LogTemp, Warning, TEXT("[SetStruct] NewCellValue: Valid=%s Type=%s(%p)"),
        NewCellValue.IsValid()?TEXT("TRUE"):TEXT("FALSE"),
        *GetNameSafe(InStructType), InStructType);

    // 关键：支持“字段 or 根结构体”的解析
    int32 ContextIndex = INDEX_NONE;
    TArray<FName> Chain;
    UScriptStruct* ResolvedStructType = nullptr;
    if (!ResolveStructContextChainAndType(ChooserTable, ParamName, ContextIndex, Chain, ResolvedStructType) || !ResolvedStructType)
    {
        UE_LOG(LogTemp, Warning, TEXT("[SetStruct] FAIL: ResolveStructContextChainAndType FAILED for '%s'."), *ParamName.ToString());
        return false;
    }

    // 打印解析结果
    const bool bBindToRoot = (Chain.Num() == 0);
    FString ChainStr;
    for (int32 i = 0; i < Chain.Num(); ++i)
    {
        ChainStr += Chain[i].ToString();
        if (i + 1 < Chain.Num()) ChainStr += TEXT(".");
    }
    UE_LOG(LogTemp, Warning, TEXT("[SetStruct] Resolved: Ctx=%d Chain=[%s] BindToRoot=%s StructType=%s"),
        ContextIndex, *ChainStr, bBindToRoot?TEXT("TRUE"):TEXT("FALSE"), *GetNameSafe(ResolvedStructType));

    // 类型必须一致
    if (!InStructType || InStructType != ResolvedStructType)
    {
        UE_LOG(LogTemp, Warning, TEXT("[SetStruct] FAIL: NewCellValue type != Resolved type. Expected=%s Got=%s"),
            *GetNameSafe(ResolvedStructType), *GetNameSafe(InStructType));
        return false;
    }

    // 查找已有列（匹配 ContextIndex + Chain）
    FOutputStructColumn* TargetCol = nullptr;
    for (int32 colIdx = 0; colIdx < ChooserTable->ColumnsStructs.Num(); ++colIdx)
    {
        if (FOutputStructColumn* C = ChooserTable->ColumnsStructs[colIdx].GetMutablePtr<FOutputStructColumn>())
        {
            const FStructContextProperty* P = C->InputValue.GetPtr<FStructContextProperty>();
            if (!P) continue;

            FString ColChainStr;
            for (int32 i = 0; i < P->Binding.PropertyBindingChain.Num(); ++i)
            {
                ColChainStr += P->Binding.PropertyBindingChain[i].ToString();
                if (i + 1 < P->Binding.PropertyBindingChain.Num()) ColChainStr += TEXT(".");
            }

            UE_LOG(LogTemp, Warning, TEXT("[SetStruct] Column[%d] Bind: Ctx=%d Chain=[%s] IsRoot=%s StructType=%s"),
                colIdx, P->Binding.ContextIndex, *ColChainStr,
                P->Binding.IsBoundToRoot?TEXT("TRUE"):TEXT("FALSE"),
                *GetNameSafe(P->Binding.StructType));

            if (P->Binding.ContextIndex == ContextIndex && P->Binding.PropertyBindingChain == Chain)
            {
                TargetCol = C;
                UE_LOG(LogTemp, Warning, TEXT("[SetStruct] MATCH Column[%d]."), colIdx);
                break;
            }
        }
    }

    // 没有则创建（AddOutputStructColumnFromParameters 内部已处理根绑定 IsBoundToRoot）
    if (!TargetCol && bCreateColumnIfMissing)
    {
        UE_LOG(LogTemp, Warning, TEXT("[SetStruct] No column. Creating by AddOutputStructColumnFromParameters('%s')."),
            *ParamName.ToString());
        AddOutputStructColumnFromParameters(ChooserTable, ParamName);

        // 再次扫描拿到刚创建的列（而不是假设一定是 Last）
        for (int32 colIdx = 0; colIdx < ChooserTable->ColumnsStructs.Num(); ++colIdx)
        {
            if (FOutputStructColumn* C = ChooserTable->ColumnsStructs[colIdx].GetMutablePtr<FOutputStructColumn>())
            {
                const FStructContextProperty* P = C->InputValue.GetPtr<FStructContextProperty>();
                if (!P) continue;
                if (P->Binding.ContextIndex == ContextIndex && P->Binding.PropertyBindingChain == Chain)
                {
                    TargetCol = C;
                    UE_LOG(LogTemp, Warning, TEXT("[SetStruct] Created+Matched Column[%d]. IsRoot=%s StructType=%s"),
                        colIdx, P->Binding.IsBoundToRoot?TEXT("TRUE"):TEXT("FALSE"),
                        *GetNameSafe(P->Binding.StructType));
                    break;
                }
            }
        }
    }

    if (!TargetCol)
    {
        UE_LOG(LogTemp, Warning, TEXT("[SetStruct] FAIL: TargetCol still null."));
        return false;
    }

    // 行数对齐并写入
    if (TargetCol->RowValues.Num() != NumResults)
    {
        UE_LOG(LogTemp, Warning, TEXT("[SetStruct] Resize RowValues: %d -> %d"),
            TargetCol->RowValues.Num(), NumResults);
        TargetCol->RowValues.SetNum(NumResults);
    }

    // 写入前后打印
    {
        const FInstancedStruct& OldCell = TargetCol->RowValues[RowIndex];
        UE_LOG(LogTemp, Warning, TEXT("[SetStruct] Before: Row=%d OldValid=%s OldType=%s"),
            RowIndex, OldCell.IsValid()?TEXT("TRUE"):TEXT("FALSE"), *GetNameSafe(OldCell.GetScriptStruct()));
    }

    TargetCol->RowValues[RowIndex] = NewCellValue;

    {
        const FInstancedStruct& NewCell = TargetCol->RowValues[RowIndex];
        UE_LOG(LogTemp, Warning, TEXT("[SetStruct] After : Row=%d NewValid=%s NewType=%s"),
            RowIndex, NewCell.IsValid()?TEXT("TRUE"):TEXT("FALSE"), *GetNameSafe(NewCell.GetScriptStruct()));
    }

#if WITH_EDITOR
    ChooserTable->Modify();
    ChooserTable->MarkPackageDirty();
    ChooserTable->Compile(true);
    ChooserTable->PostEditChange();
    UE_LOG(LogTemp, Warning, TEXT("[SetStruct] Editor: Modify+MarkDirty+Compile+PostEditChange done."));
#endif

    UE_LOG(LogTemp, Warning, TEXT("[SetStruct] SUCCESS."));
    return true;
}






FInstancedStruct UChooserTableUtility::MakeInstancedStruct_Wildcard(const int32& /*Value*/)
{
	// 永不走到这里，真逻辑在 execMakeInstancedStruct_Wildcard
	checkNoEntry();
	return FInstancedStruct();
}

DEFINE_FUNCTION(UChooserTableUtility::execMakeInstancedStruct_Wildcard)
{
	// 读取蓝图传进来的“任意结构体”参数
	Stack.StepCompiledIn<FProperty>(nullptr);
	FProperty* Prop = Stack.MostRecentProperty;
	void*      Addr = Stack.MostRecentPropertyAddress;

	P_FINISH;

	FInstancedStruct Result;

	if (FStructProperty* StructProp = CastField<FStructProperty>(Prop))
	{
		// 用传入结构体的真实类型初始化 InstancedStruct
		Result.InitializeAs(StructProp->Struct);

		// 拷贝数据到 InstancedStruct 内部存储
		void* Dest = Result.GetMutableMemory();                // InstancedStruct 的可写内存
		check(Dest);
		StructProp->Struct->CopyScriptStruct(Dest, Addr);      // 安全拷贝（支持非平凡类型）
	}
	else
	{
		// 若不是结构体，给个警告（按需要也可 ensure 或者返回空实例）
		UE_LOG(LogTemp, Warning, TEXT("MakeInstancedStruct_Wildcard expects a struct input."));
	}

	// 返回值写回 Blueprint 节点
	*(FInstancedStruct*)RESULT_PARAM = MoveTemp(Result);
}


#pragma endregion



void UChooserTableUtility::AddEvaluateResult(UChooserTable* ChooserTable, UChooserTable* ReferencedChooser)
{
	if (!ChooserTable || !ReferencedChooser)
		return;

	// 创建新行
	FInstancedStruct NewResult;
	NewResult.InitializeAs(FEvaluateChooser::StaticStruct());

	FEvaluateChooser& Eval = NewResult.GetMutable<FEvaluateChooser>();
	Eval.Chooser = ReferencedChooser;

	ChooserTable->ResultsStructs.Add(NewResult);

#if WITH_EDITOR
	ChooserTable->Modify();
#endif
}

void UChooserTableUtility::ModifyEvaluateResult(UChooserTable* ChooserTable, int32 RowIndex,
	UChooserTable* NewReferencedChooser)
{
	if (!ChooserTable || !NewReferencedChooser) return;
	if (!ChooserTable->ResultsStructs.IsValidIndex(RowIndex)) return;

	FInstancedStruct& Result = ChooserTable->ResultsStructs[RowIndex];

	// 如果是 Evaluate 类型，直接改值；否则重新初始化
	if (Result.GetScriptStruct() == FEvaluateChooser::StaticStruct())
	{
		Result.GetMutable<FEvaluateChooser>().Chooser = NewReferencedChooser;
	}
	else
	{
		Result.InitializeAs(FEvaluateChooser::StaticStruct());
		Result.GetMutable<FEvaluateChooser>().Chooser = NewReferencedChooser;
	}

#if WITH_EDITOR
	ChooserTable->Modify();
#endif
}




void UChooserTableUtility::AddOrModifyObjectResult(UChooserTable* ChooserTable, int32 RowIndex, UObject* NewAsset)
{
	if (!ChooserTable || !NewAsset)
	{
		UE_LOG(LogTemp, Error, TEXT("Invalid chooser or asset."));
		return;
	}

	// 保证结果数组有足够长度
	while (ChooserTable->ResultsStructs.Num() <= RowIndex)
	{
		FInstancedStruct EmptyResult;
		EmptyResult.InitializeAs(FAssetChooser::StaticStruct()); // 默认用硬引用
		ChooserTable->ResultsStructs.Add(EmptyResult);
	}

	FInstancedStruct& TargetResult = ChooserTable->ResultsStructs[RowIndex];

	// 如果已经是 FAssetChooser 类型，修改 asset 字段
	if (TargetResult.GetScriptStruct() == FAssetChooser::StaticStruct())
	{
		TargetResult.GetMutable<FAssetChooser>().Asset = NewAsset;
	}
	else
	{
		TargetResult.InitializeAs(FAssetChooser::StaticStruct());
		TargetResult.GetMutable<FAssetChooser>().Asset = NewAsset;
	}

#if WITH_EDITOR
	const FScopedTransaction Tx(NSLOCTEXT("Chooser", "AddOrModifyObjectResult", "Set Chooser Row Asset"));
	ChooserTable->Modify();
	ChooserTable->MarkPackageDirty();
	ChooserTable->Compile(true);
	ChooserTable->PostEditChange();
#endif

	UE_LOG(LogTemp, Log, TEXT("Set Asset Result Row %d to %s"), RowIndex, *NewAsset->GetName());
}

void UChooserTableUtility::ModifyNestedChooserResult(UChooserTable* ParentChooser, int32 ParentResultIndex,
	int32 NestedResultIndex, UObject* NewAsset)
{
	if (!ParentChooser || !NewAsset)
	{
		UE_LOG(LogTemp, Error, TEXT("Invalid parent chooser or asset."));
		return;
	}

	if (!ParentChooser->ResultsStructs.IsValidIndex(ParentResultIndex))
	{
		UE_LOG(LogTemp, Error, TEXT("Invalid parent result index: %d"), ParentResultIndex);
		return;
	}

	FInstancedStruct& ResultStruct = ParentChooser->ResultsStructs[ParentResultIndex];

	UChooserTable* NestedChooser = nullptr;

	// 尝试获取 NestedChooser（支持 FNestedChooser 和 FEvaluateChooser）
	if (ResultStruct.GetScriptStruct() == FNestedChooser::StaticStruct())
	{
		NestedChooser = ResultStruct.GetMutable<FNestedChooser>().Chooser;
	}
	else if (ResultStruct.GetScriptStruct() == FEvaluateChooser::StaticStruct())
	{
		NestedChooser = ResultStruct.GetMutable<FEvaluateChooser>().Chooser;
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Result at index %d is not a nested chooser."), ParentResultIndex);
		return;
	}

	if (!NestedChooser)
	{
		UE_LOG(LogTemp, Error, TEXT("Nested chooser is null at index %d."), ParentResultIndex);
		return;
	}

	// 若 NestedChooser 的 ResultsStructs 数组不够长，自动扩展
	while (NestedChooser->ResultsStructs.Num() <= NestedResultIndex)
	{
		FInstancedStruct NewResult;
		NewResult.InitializeAs(FAssetChooser::StaticStruct());
		NestedChooser->ResultsStructs.Add(NewResult);
	}

	// 修改目标行
	FInstancedStruct& TargetResult = NestedChooser->ResultsStructs[NestedResultIndex];
	if (TargetResult.GetScriptStruct() == FAssetChooser::StaticStruct())
	{
		TargetResult.GetMutable<FAssetChooser>().Asset = NewAsset;
	}
	else
	{
		TargetResult.InitializeAs(FAssetChooser::StaticStruct());
		TargetResult.GetMutable<FAssetChooser>().Asset = NewAsset;
	}

#if WITH_EDITOR
	NestedChooser->Modify();
#endif

	UE_LOG(LogTemp, Log, TEXT("Modified NestedChooser[%d] -> Result[%d] with asset: %s"), ParentResultIndex, NestedResultIndex, *NewAsset->GetName());
}

TArray<FInstancedStruct> UChooserTableUtility::GetNamedEvaluateChoosers(UChooserTable* Table, const FString& NameFilter)
{
	TArray<FInstancedStruct> ResultList;

	if (!Table)
	{
		UE_LOG(LogTemp, Warning, TEXT("GetNamedEvaluateChoosers: Table is null."));
		return ResultList;
	}

	for (const FInstancedStruct& Struct : Table->ResultsStructs)
	{
		if (Struct.IsValid() && Struct.GetScriptStruct() == FEvaluateChooser::StaticStruct())
		{
			const FEvaluateChooser& EvalChooser = Struct.Get<FEvaluateChooser>();

			if (EvalChooser.Chooser && EvalChooser.Chooser->GetName() == NameFilter)
			{
				ResultList.Add(Struct);  // 拷贝原始结构体
			}
		}
	}

	return ResultList;
}

TArray<UChooserTable*> UChooserTableUtility::GetAllNestedChoosersRecursive(UChooserTable* RootTable)
{
	TArray<UChooserTable*> AllTables;
	TSet<UChooserTable*> Visited;  // 防止循环引用无限递归

	std::function<void(UChooserTable*)> Recurse;
	Recurse = [&](UChooserTable* Table)
	{
		if (!Table || Visited.Contains(Table)) return;

		Visited.Add(Table);
		AllTables.Add(Table);

		// 1. 使用引擎实际维护的 NestedObjects 数组（包含所有嵌套对象）
#if WITH_EDITORONLY_DATA
		for (TObjectPtr<UObject> Object : Table->NestedObjects)
		{
			// 只处理 UChooserTable 类型的对象
			if (UChooserTable* ChildTable = Cast<UChooserTable>(Object))
			{
				Recurse(ChildTable);
			}
		}
#endif

		// 2. 隐式嵌套的 FEvaluateChooser / FNestedChooser（兜底，防止 NestedObjects 未同步）
		for (const FInstancedStruct& Result : Table->ResultsStructs)
		{
			if (!Result.IsValid()) continue;

			if (Result.GetScriptStruct() == FEvaluateChooser::StaticStruct())
			{
				const FEvaluateChooser& Eval = Result.Get<FEvaluateChooser>();
				Recurse(Eval.Chooser);
			}
			else if (Result.GetScriptStruct() == FNestedChooser::StaticStruct())
			{
				const FNestedChooser& Nest = Result.Get<FNestedChooser>();
				Recurse(Nest.Chooser);
			}
		}
	};

	Recurse(RootTable);
	return AllTables;
}

FChooserCellData UChooserTableUtility::GetChooserCell(UChooserTable* Table, int RowIndex, int ColumnIndex)
{
	FChooserCellData Out;

	if (!Table)
	{
		UE_LOG(LogTemp, Warning, TEXT("GetChooserCell: Table is null."));
		return Out;
	}

	if (Table->ResultsStructs.IsValidIndex(RowIndex))
	{
		Out.RowResult = Table->ResultsStructs[RowIndex];
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Invalid RowIndex %d"), RowIndex);
	}

	if (Table->ColumnsStructs.IsValidIndex(ColumnIndex))
	{
		Out.ColumnCondition = Table->ColumnsStructs[ColumnIndex];
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Invalid ColumnIndex %d"), ColumnIndex);
	}

	return Out;
}

FString UChooserTableUtility::GetStructTypeName(const FInstancedStruct& Struct)
{
	if (Struct.IsValid())
	{
		return Struct.GetScriptStruct()->GetName();
	}
	return TEXT("Invalid");
}

FString UChooserTableUtility::DumpInstancedStructToJson_Extended(const FInstancedStruct& Struct)
{
	if (!Struct.IsValid())
	{
		return TEXT("{}");
	}

	const UScriptStruct* ScriptStruct = Struct.GetScriptStruct();
	const uint8* Memory = Struct.GetMemory();

	TSharedPtr<FJsonObject> RootJson = MakeShared<FJsonObject>();
	UE_LOG(LogTemp, Log, TEXT("==== Dumping Struct: %s ===="), *ScriptStruct->GetName());

	for (TFieldIterator<FProperty> It(ScriptStruct); It; ++It)
	{
		const FProperty* Property = *It;
		const FString PropName = Property->GetName();
		const void* ValuePtr = Property->ContainerPtrToValuePtr<void>(Memory);

		if (const FIntProperty* IntProp = CastField<FIntProperty>(Property))
		{
			RootJson->SetNumberField(PropName, IntProp->GetPropertyValue(ValuePtr));
		}
		else if (const FFloatProperty* FloatProp = CastField<FFloatProperty>(Property))
		{
			RootJson->SetNumberField(PropName, FloatProp->GetPropertyValue(ValuePtr));
		}
		else if (const FBoolProperty* BoolProp = CastField<FBoolProperty>(Property))
		{
			RootJson->SetBoolField(PropName, BoolProp->GetPropertyValue(ValuePtr));
		}
		else if (const FStrProperty* StrProp = CastField<FStrProperty>(Property))
		{
			RootJson->SetStringField(PropName, StrProp->GetPropertyValue(ValuePtr));
		}
		else if (const FNameProperty* NameProp = CastField<FNameProperty>(Property))
		{
			RootJson->SetStringField(PropName, NameProp->GetPropertyValue(ValuePtr).ToString());
		}
		else if (const FStructProperty* StructProp = CastField<FStructProperty>(Property))
		{
			if (StructProp->Struct == TBaseStructure<FVector>::Get())
			{
				const FVector& Vec = *reinterpret_cast<const FVector*>(ValuePtr);
				RootJson->SetStringField(PropName, Vec.ToString());
			}
			else if (StructProp->Struct == TBaseStructure<FRotator>::Get())
			{
				const FRotator& Rot = *reinterpret_cast<const FRotator*>(ValuePtr);
				RootJson->SetStringField(PropName, Rot.ToString());
			}
			else
			{
				RootJson->SetStringField(PropName, TEXT("[Nested Struct]"));
			}
		}
		else if (const FObjectProperty* ObjectProp = CastField<FObjectProperty>(Property))
		{
			UObject* Object = ObjectProp->GetObjectPropertyValue(ValuePtr);
			if (Object)
			{
				RootJson->SetStringField(PropName, Object->GetName());
			}
			else
			{
				RootJson->SetStringField(PropName, TEXT("None"));
			}
		}
		else if (const FArrayProperty* ArrayProp = CastField<FArrayProperty>(Property))
		{
			TArray<TSharedPtr<FJsonValue>> JsonArray;
			FScriptArrayHelper ArrayHelper(ArrayProp, ValuePtr);

			for (int32 Index = 0; Index < ArrayHelper.Num(); ++Index)
			{
				const void* ElemPtr = ArrayHelper.GetRawPtr(Index);
				const FProperty* InnerProp = ArrayProp->Inner;

				if (const FIntProperty* InnerInt = CastField<FIntProperty>(InnerProp))
				{
					JsonArray.Add(MakeShared<FJsonValueNumber>(InnerInt->GetPropertyValue(ElemPtr)));
				}
				else if (const FFloatProperty* InnerFloat = CastField<FFloatProperty>(InnerProp))
				{
					JsonArray.Add(MakeShared<FJsonValueNumber>(InnerFloat->GetPropertyValue(ElemPtr)));
				}
				else if (const FBoolProperty* InnerBool = CastField<FBoolProperty>(InnerProp))
				{
					JsonArray.Add(MakeShared<FJsonValueBoolean>(InnerBool->GetPropertyValue(ElemPtr)));
				}
				else if (const FStrProperty* InnerStr = CastField<FStrProperty>(InnerProp))
				{
					JsonArray.Add(MakeShared<FJsonValueString>(InnerStr->GetPropertyValue(ElemPtr)));
				}
				else if (const FNameProperty* InnerName = CastField<FNameProperty>(InnerProp))
				{
					JsonArray.Add(MakeShared<FJsonValueString>(InnerName->GetPropertyValue(ElemPtr).ToString()));
				}
				else
				{
					JsonArray.Add(MakeShared<FJsonValueString>(TEXT("[Unsupported Array Element]")));
				}
			}

			RootJson->SetArrayField(PropName, JsonArray);
		}
		else
		{
			RootJson->SetStringField(PropName, TEXT("[Unsupported Type]"));
			UE_LOG(LogTemp, Warning, TEXT("Unsupported Property Type: %s (%s)"), *PropName, *Property->GetCPPType());
		}
	}

	// Serialize
	FString OutputString;
	TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&OutputString);
	FJsonSerializer::Serialize(RootJson.ToSharedRef(), Writer);
	return OutputString;
}









void UChooserTableUtility::CopyChooserTableDataWithRename(
	UChooserTable* SourceTable,
	UChooserTable* TargetTable,
	const FString& ReplaceFrom,
	const FString& ReplaceTo)
{

	ClearTargetChoosers(SourceTable,TargetTable);
	if (!SourceTable || !TargetTable) return;
	// 遍历 SourceTable 的 ResultsStructs
	for (const FInstancedStruct& SourceInstance : SourceTable->ResultsStructs)
	{
		// 判断是否是 FNestedChooser 类型
		if (SourceInstance.GetScriptStruct() == FNestedChooser::StaticStruct())
		{
			const FNestedChooser* Nested = SourceInstance.GetPtr<FNestedChooser>();
			if (Nested && Nested->Chooser)
			{
				UChooserTable* SourceChildTable = Nested->Chooser;
				if (!IsValid(SourceChildTable)) continue;
				// FString SourceTableName=FString();
				FString SourceTableName = Nested->Chooser->GetName();
				UE_LOG(LogTemp, Warning, TEXT("找到 Nested 子表: %s"), *SourceTableName);

				//{ 这里生成子表 需要SNestedChooserTree.h的方法}
				// 创建新的 UChooserTable 实例
				
				UChooserTable* NewChooserTable = NewObject<UChooserTable>(TargetTable, UChooserTable::StaticClass(), FName(*SourceTableName));
				if (IsValid(NewChooserTable))
				{

					UE_LOG(LogTemp, Warning, TEXT("构建成功 NE: %s"), *NewChooserTable->GetName());



					// 通过 FInstancedStruct 创建 FNestedChooser 并将其添加到 ResultsStructs 中
					FInstancedStruct NewStruct;
					NewStruct.InitializeAs(FNestedChooser::StaticStruct());
					FNestedChooser& NewNested = NewStruct.GetMutable<FNestedChooser>();
					
					NewNested.Chooser = NewChooserTable;

					TargetTable->AddNestedChooser(NewChooserTable);  // 将新的 UChooserTable 添加到 NestedChoosers
					TargetTable->ResultsStructs.Add(NewStruct);  // 将 FNestedChooser 添加到 ResultsStructs

					// 递归调用复制方法
					CopyChooserTableDataWithRename(SourceChildTable, NewChooserTable, ReplaceFrom, ReplaceTo);
				}
				else 
				{
					UE_LOG(LogTemp, Warning, TEXT("构建失败 NE"));
				}
				continue;
			}
			else 
			{
				UE_LOG(LogTemp, Warning, TEXT("没有找到子表: NE"));
			}
		}

		// 复制 FInstancedStruct 数据
		if (!SourceInstance.IsValid()) continue;

		FInstancedStruct NewStruct;
		NewStruct.InitializeAs(SourceInstance.GetScriptStruct());
		SourceInstance.GetScriptStruct()->CopyScriptStruct(NewStruct.GetMutableMemory(), SourceInstance.GetMemory());

		// 替换资产路径
		const UStruct* StructType = SourceInstance.GetScriptStruct();
		uint8* StructMemory = (uint8*)NewStruct.GetMutableMemory();
		ReplaceAssetPathsInStruct(StructMemory, StructType, ReplaceFrom, ReplaceTo);

		// 将新创建的结构体添加到 ResultsStructs
		TargetTable->ResultsStructs.Add(NewStruct);
	}


#if WITH_EDITOR
	TargetTable->Modify();
#endif
	TargetTable->PostEditChange();
	TargetTable->MarkPackageDirty();
	TargetTable->CookData();
}


void UChooserTableUtility::ClearTargetChoosers(	UChooserTable* SourceTable,UChooserTable* TargetTable)
{
	// 检查源表和目标表是否有效
	if (!SourceTable || !TargetTable) return;

	UE_LOG(LogTemp, Log, TEXT("Copying ChooserTable: %s -> %s"), *SourceTable->GetName(), *TargetTable->GetName());

	// 复制基本的字段数据
	// TargetTable->ColumnsStructs.Empty();
	// TargetTable->DisabledRows.Empty();
	// TargetTable->ContextData.Empty();
	// TargetTable->Compile();
	
	TargetTable->NestedChoosers.Empty();
	TargetTable->ColumnsStructs = SourceTable->ColumnsStructs;
	TargetTable->DisabledRows = SourceTable->DisabledRows;
	TargetTable->ContextData = SourceTable->ContextData;
	TargetTable->OutputObjectType = SourceTable->OutputObjectType;
	TargetTable->ResultType = SourceTable->ResultType;

	TargetTable->ResultsStructs.Empty();  // 清空目标表的 ResultsStructs
}

void UChooserTableUtility::ReplaceAssetPathsInStruct(
    void* StructMemory,
    const UStruct* StructType,
    const FString& ReplaceFrom,
    const FString& ReplaceTo)
{
    if (!StructMemory || !StructType) return;

    // 获取 AssetRegistry
    FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");

    // 遍历结构体的属性
    for (TFieldIterator<FProperty> It(StructType); It; ++It)
    {
        FProperty* Property = *It;
        void* ValuePtr = Property->ContainerPtrToValuePtr<void>(StructMemory);
        if (!ValuePtr) continue;
    	
        // 处理 ObjectProperty 类型
        if (FObjectProperty* ObjProp = CastField<FObjectProperty>(Property))
        {
            UObject* Obj = ObjProp->GetObjectPropertyValue(ValuePtr);
            if (!Obj || !IsValid(Obj))
            {
                UE_LOG(LogTemp, Warning, TEXT("Object is null, 无法提取路径"));
                continue;
            }

            
        	FString ObjStr = Obj->GetName();
        	if (ObjStr.IsEmpty()) {
        		UE_LOG(LogTemp, Warning, TEXT("Obj is not valid"));
        		return;
        	} else if (ObjStr.Contains(ReplaceTo)) {
        		FString NewName = ObjStr.Replace(*ReplaceTo, *ReplaceFrom);
        		UE_LOG(LogTemp, Log, TEXT("尝试查找资源: %s"), *NewName); // 打印新路径

        		// 使用 FindAssetByPartialName 查找匹配的资产
        		FAssetData AssetData = FindAssetByPartialName(NewName);
        		if (AssetData.IsValid()) {
        			// 确保路径的正确性
        			FString AssetPath = AssetData.GetObjectPathString();  // 完整的资源路径
        			UE_LOG(LogTemp, Log, TEXT("找到匹配的资源: %s"), *AssetPath);

        			// 尝试加载对象
        			UObject* NewObj = StaticLoadObject(Obj->GetClass(), nullptr, *AssetPath);
        			if (NewObj) {
        				ObjProp->SetObjectPropertyValue(ValuePtr, NewObj);
        				UE_LOG(LogTemp, Log, TEXT("成功设置新对象引用: %s"), *AssetPath);
        			} else {
        				UE_LOG(LogTemp, Warning, TEXT("无法加载新对象: %s"), *AssetPath);
        			}
        		} else {
        			UE_LOG(LogTemp, Warning, TEXT("找不到匹配的资产: %s"), *NewName);
        		}
        	}


        }
        else
        {
            UE_LOG(LogTemp, Warning, TEXT("非 SoftObject 或 ObjectProperty，跳过"));
        }
    }
	
}

FAssetData UChooserTableUtility::FindAssetByPartialName(const FString& AssetNamePartial)
{
	// 获取 AssetRegistry 模块
	FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");

	// 创建一个空的 AssetData 数组来存储查找到的资源
	TArray<FAssetData> FoundAssets;

	// 创建过滤器
	FARFilter Filter;
	Filter.bRecursivePaths = true; // 遍历所有子文件夹
	Filter.PackagePaths.Add(FName("/Game"));  // 查找所有 /Game 目录下的资源

	// 创建 FTopLevelAssetPath 来传递 UAnimSequence 类的路径
	FTopLevelAssetPath AnimSequencePath(UAnimSequence::StaticClass()->GetPathName());
	Filter.ClassPaths.Add(AnimSequencePath);  // 使用正确的 FTopLevelAssetPath 类型

	// 获取所有符合条件的资产
	AssetRegistryModule.Get().GetAssets(Filter, FoundAssets);

	// 遍历所有的资源并匹配名称
	for (const FAssetData& Asset : FoundAssets)
	{
		FString AssetName = Asset.AssetName.ToString();  // 获取资源名称
		// 如果资源名称中包含给定的部分名称
		if (AssetName.Contains(AssetNamePartial))
		{
			UE_LOG(LogTemp, Log, TEXT("找到匹配的资源: %s"), *AssetName);
			return Asset;  // 返回匹配的第一个资源
		}
	}

	// 如果没有找到匹配的资源
	UE_LOG(LogTemp, Warning, TEXT("找不到包含 '%s' 的资产"), *AssetNamePartial);
	return FAssetData();  // 返回无效的 FAssetData
}

void UChooserTableUtility::ReplaceChooserParams(UChooserTable* InChooserTable, FString ReplaceFrom,
		 FString ReplaceTo)
{
	OnReplaceChooserParams(InChooserTable,ReplaceFrom,ReplaceTo);
	InChooserTable->PostEditChange();
	InChooserTable->MarkPackageDirty();
	InChooserTable->CookData();
	
}
void UChooserTableUtility::OnReplaceChooserParams(UChooserTable* InChooserTable, FString ReplaceFrom,
	FString ReplaceTo)
{
	if (InChooserTable == nullptr){return;}
	int32 RowCount = InChooserTable->ResultsStructs.Num();
	for (int32 RowIdx = 0; RowIdx < RowCount; ++RowIdx)
	{
		const FInstancedStruct& ResultStruct = InChooserTable->ResultsStructs[RowIdx];
		if (!ResultStruct.IsValid())
			continue;

		const UScriptStruct* ScriptStruct = ResultStruct.GetScriptStruct();

		if (ScriptStruct == FNestedChooser::StaticStruct())
		{
			const FNestedChooser* Nested = ResultStruct.GetPtr<FNestedChooser>();
			if (Nested && Nested->Chooser)
			{
				
				OnReplaceChooserParams(Nested->Chooser,ReplaceFrom,ReplaceTo);
			}
		}
		else if (ScriptStruct == FEvaluateChooser::StaticStruct())
		{
			const FEvaluateChooser* Eval = ResultStruct.GetPtr<FEvaluateChooser>();
			if (Eval && Eval->Chooser)
			{
				OnReplaceChooserParams(Eval->Chooser,ReplaceFrom,ReplaceTo);
			}
		}
		else if (ScriptStruct == FAssetChooser::StaticStruct())
		{
			FAssetChooser* AssetChooser = const_cast<FAssetChooser*>(ResultStruct.GetPtr<FAssetChooser>());
			if (AssetChooser && AssetChooser->Asset)
			{
				// 获取当前动画资源名
				FString OriginalName = AssetChooser->Asset->GetName();

				if (OriginalName.Contains(ReplaceFrom))
				{
					FString NewAssetName = OriginalName.Replace(*ReplaceFrom, *ReplaceTo);
					FAssetData NewAsset = UChooserTableUtility::FindAssetByPartialName(NewAssetName);

					if (NewAsset.IsValid())
					{
						UObject* NewAssetObj = NewAsset.GetAsset();
						if (NewAssetObj && NewAssetObj->IsA(UAnimSequence::StaticClass()))
						{
							UE_LOG(LogTemp, Log, TEXT("将 %s 替换为 %s"), *OriginalName, *NewAsset.AssetName.ToString());
							AssetChooser->Asset = Cast<UAnimSequence>(NewAssetObj);
						}
					}
					else
					{
						UE_LOG(LogTemp, Warning, TEXT("未找到替换动画 %s，保留原资源 %s"), *NewAssetName, *OriginalName);
					}
				}
			}
		}
		// 其他类型可按需扩展
	}
}

	
// void UChooserTableUtility::OnCopyChooserAllData(UChooserTable* SourceChooserTable, UChooserTable* TargetChooserTable)
// {
// 	//
// 	// ClearTargetChoosers(SourceChooserTable,TargetChooserTable);
// 	//
// 	//
// 	// if (SourceChooserTable == nullptr){return;}
// 	// int32 RowCount = SourceChooserTable->ResultsStructs.Num();
// 	// for (int32 RowIdx = 0; RowIdx < RowCount; ++RowIdx)
// 	// {
// 	// 	const FInstancedStruct& ResultStruct = SourceChooserTable->ResultsStructs[RowIdx];
// 	// 	if (!ResultStruct.IsValid())
// 	// 		continue;
// 	//
// 	// 	const UScriptStruct* ScriptStruct = ResultStruct.GetScriptStruct();
// 	//
// 	// 	if (ScriptStruct == FNestedChooser::StaticStruct())
// 	// 	{
// 	// 		const FNestedChooser* Nested = ResultStruct.GetPtr<FNestedChooser>();
// 	// 		if (Nested && Nested->Chooser)
// 	// 		{
// 	// 			
// 	// 			OnCopyChooserAllData(Nested->Chooser,TargetChooserTable);
// 	// 		}
// 	// 	}
// 	// 	else if (ScriptStruct == FEvaluateChooser::StaticStruct())
// 	// 	{
// 	// 		const FEvaluateChooser* Eval = ResultStruct.GetPtr<FEvaluateChooser>();
// 	// 		if (Eval && Eval->Chooser)
// 	// 		{
// 	// 			OnCopyChooserAllData(Eval->Chooser,TargetChooserTable);
// 	// 		}
// 	// 	}
// 	// 	else if (ScriptStruct == FAssetChooser::StaticStruct())
// 	// 	{
// 	// 		FAssetChooser* AssetChooser = const_cast<FAssetChooser*>(ResultStruct.GetPtr<FAssetChooser>());
// 	// 		if (AssetChooser && AssetChooser->Asset)
// 	// 		{
// 	// 			// 获取当前动画资源名
// 	// 			FString OriginalName = AssetChooser->Asset->GetName();
// 	//
// 	// 			// if (OriginalName.Contains(ReplaceFrom))
// 	// 			// {
// 	// 				FString NewAssetName = OriginalName.Replace(*ReplaceFrom, *ReplaceTo);
// 	// 				FAssetData NewAsset = UChooserTableUtility::FindAssetByPartialName(NewAssetName);
// 	//
// 	// 				if (NewAsset.IsValid())
// 	// 				{
// 	// 					UObject* NewAssetObj = NewAsset.GetAsset();
// 	// 					if (NewAssetObj && NewAssetObj->IsA(UAnimSequence::StaticClass()))
// 	// 					{
// 	// 						UE_LOG(LogTemp, Log, TEXT("将 %s 替换为 %s"), *OriginalName, *NewAsset.AssetName.ToString());
// 	// 						AssetChooser->Asset = Cast<UAnimSequence>(NewAssetObj);
// 	// 					}
// 	// 				// }
// 	// 				// else
// 	// 				// {
// 	// 				// 	UE_LOG(LogTemp, Warning, TEXT("未找到替换动画 %s，保留原资源 %s"), *NewAssetName, *OriginalName);
// 	// 				// }
// 	// 			}
// 	// 		}
// 	// 	}
// 	// 	// 其他类型可按需扩展
// 	// }
// 	//
//
//
//
//
//
//
// 	
// 	if (!SourceChooserTable || !TargetChooserTable) return;
// 	// 遍历 SourceTable 的 ResultsStructs
// 	for (const FInstancedStruct& SourceInstance : SourceChooserTable->ResultsStructs)
// 	{
// 		// 判断是否是 FNestedChooser 类型
// 		if (SourceInstance.GetScriptStruct() == FNestedChooser::StaticStruct())
// 		{
// 			const FNestedChooser* Nested = SourceInstance.GetPtr<FNestedChooser>();
// 			if (Nested && Nested->Chooser)
// 			{
// 				UChooserTable* SourceChildTable = Nested->Chooser;
// 				if (!IsValid(SourceChildTable)) continue;
// 				// FString SourceTableName=FString();
// 				FString SourceTableName = Nested->Chooser->GetName();
// 				UE_LOG(LogTemp, Warning, TEXT("找到 Nested 子表: %s"), *SourceTableName);
//
// 				//{ 这里生成子表 需要SNestedChooserTree.h的方法}
// 				// 创建新的 UChooserTable 实例
// 				
// 				UChooserTable* NewChooserTable = NewObject<UChooserTable>(TargetChooserTable, UChooserTable::StaticClass(), FName(*SourceTableName));
// 				if (IsValid(NewChooserTable))
// 				{
//
// 					UE_LOG(LogTemp, Warning, TEXT("构建成功 NE: %s"), *NewChooserTable->GetName());
//
//
//
// 					// 通过 FInstancedStruct 创建 FNestedChooser 并将其添加到 ResultsStructs 中
// 					FInstancedStruct NewStruct;
// 					NewStruct.InitializeAs(FNestedChooser::StaticStruct());
// 					FNestedChooser& NewNested = NewStruct.GetMutable<FNestedChooser>();
// 					
// 					NewNested.Chooser = NewChooserTable;
//
// 					TargetChooserTable->AddNestedChooser(NewChooserTable);  // 将新的 UChooserTable 添加到 NestedChoosers
// 					TargetChooserTable->ResultsStructs.Add(NewStruct);  // 将 FNestedChooser 添加到 ResultsStructs
// 					
// 					// 递归调用复制方法
// 					OnCopyChooserAllData(SourceChildTable, NewChooserTable);
// 				}
// 				else 
// 				{
// 					UE_LOG(LogTemp, Warning, TEXT("构建失败 NE"));
// 				}
// 				continue;
// 			}
// 			else 
// 			{
// 				UE_LOG(LogTemp, Warning, TEXT("没有找到子表: NE"));
// 			}
// 		}
//
// 		// 复制 FInstancedStruct 数据
// 		if (!SourceInstance.IsValid()) continue;
//
// 		FInstancedStruct NewStruct;
// 		NewStruct.InitializeAs(SourceInstance.GetScriptStruct());
// 		SourceInstance.GetScriptStruct()->CopyScriptStruct(NewStruct.GetMutableMemory(), SourceInstance.GetMemory());
//
// 		// 替换资产路径
// 		const UStruct* StructType = SourceInstance.GetScriptStruct();
// 		uint8* StructMemory = (uint8*)NewStruct.GetMutableMemory();
//
//
// 		// 将新创建的结构体添加到 ResultsStructs
// 		TargetChooserTable->ResultsStructs.Add(NewStruct);
// 	}
// 	
// }
//
//
//
// void UChooserTableUtility::CopyChooserAllData(UChooserTable* SourceChooserTable, UChooserTable* TargetChooserTable)
// {
// 	OnCopyChooserAllData(SourceChooserTable,TargetChooserTable);
// 	TargetChooserTable->PostEditChange();
// 	TargetChooserTable->MarkPackageDirty();
// 	TargetChooserTable->CookData();
// }






	





// ===== ChooserTableUtility.cpp 头部补充 =====
// #include "ChooserTableUtility.h"
// #include "Chooser.h"
// #include "BoolColumn.h"
// #include "IChooserColumn.h"
// #include "IHasContext.h"
// #include "StructUtils/InstancedStruct.h"
// #include "UObject/Class.h"      // ★ UScriptStruct
// #include "UObject/Package.h"
// #include "UObject/Script.h"     // 不是必须，但老分支有用

#if WITH_EDITOR
#include "Misc/ScopedSlowTask.h"
#endif

// ---------- 辅助：确保 Class/Struct Context 存在于 TargetRoot，并返回其索引 ----------
static int32 EnsureClassContext(UChooserTable* Root, UClass* ContextClass, EContextObjectDirection Dir = EContextObjectDirection::ReadWrite)
{
	if (!Root || !ContextClass) return INDEX_NONE;

	for (int32 i = 0; i < Root->ContextData.Num(); ++i)
	{
		if (const FContextObjectTypeClass* C = Root->ContextData[i].GetPtr<FContextObjectTypeClass>())
		{
			if (C->Class == ContextClass)
			{
				// 方向不一致时以“更宽”的 ReadWrite 为准
				if (C->Direction != EContextObjectDirection::ReadWrite && Dir == EContextObjectDirection::ReadWrite)
				{
					FContextObjectTypeClass& MC = const_cast<FContextObjectTypeClass&>(*C);
					MC.Direction = EContextObjectDirection::ReadWrite;
				}
				return i;
			}
		}
	}

	FInstancedStruct NewCtx;
	NewCtx.InitializeAs<FContextObjectTypeClass>();
	FContextObjectTypeClass& Ctx = NewCtx.GetMutable<FContextObjectTypeClass>();
	Ctx.Class = ContextClass;
	Ctx.Direction = Dir;

#if WITH_EDITOR
	Root->Modify();
#endif
	Root->ContextData.Add(MoveTemp(NewCtx));
#if WITH_EDITOR
	Root->MarkPackageDirty();
#endif
	return Root->ContextData.Num() - 1;
}

static int32 EnsureStructContext(
    UChooserTable* Root,
    const UScriptStruct* InStructType,
    EContextObjectDirection Dir = EContextObjectDirection::ReadWrite)
{
    if (!Root || !InStructType) return INDEX_NONE;

    for (int32 i = 0; i < Root->ContextData.Num(); ++i)
    {
        if (const FContextObjectTypeStruct* S = Root->ContextData[i].GetPtr<FContextObjectTypeStruct>())
        {
            if (S->Struct == InStructType)
            {
                if (S->Direction != EContextObjectDirection::ReadWrite && Dir == EContextObjectDirection::ReadWrite)
                {
                    FContextObjectTypeStruct& MS = const_cast<FContextObjectTypeStruct&>(*S);
                    MS.Direction = EContextObjectDirection::ReadWrite;
                }
                return i;
            }
        }
    }

    FInstancedStruct NewCtx;
    NewCtx.InitializeAs<FContextObjectTypeStruct>();
    FContextObjectTypeStruct& Ctx = NewCtx.GetMutable<FContextObjectTypeStruct>();
    Ctx.Struct = const_cast<UScriptStruct*>(InStructType);
    Ctx.Direction = Dir;

#if WITH_EDITOR
    Root->Modify();
#endif
    Root->ContextData.Add(MoveTemp(NewCtx));
#if WITH_EDITOR
    Root->MarkPackageDirty();
#endif
    return Root->ContextData.Num() - 1;
}


// ---------- 辅助：把 SourceRoot 的 Context 复制/对齐到 TargetRoot，并返回“源索引 -> 目标索引”的映射 ----------
static TArray<int32> BuildContextIndexRemap(const UChooserTable* SourceRoot, UChooserTable* TargetRoot)
{
	TArray<int32> Remap;
	Remap.Init(INDEX_NONE, SourceRoot ? SourceRoot->ContextData.Num() : 0);

	if (!SourceRoot || !TargetRoot) return Remap;

	for (int32 SrcIdx = 0; SrcIdx < SourceRoot->ContextData.Num(); ++SrcIdx)
	{
		const FInstancedStruct& Ctx = SourceRoot->ContextData[SrcIdx];
		if (const FContextObjectTypeClass* C = Ctx.GetPtr<FContextObjectTypeClass>())
		{
			Remap[SrcIdx] = EnsureClassContext(TargetRoot, C->Class, C->Direction);
		}
		else if (const FContextObjectTypeStruct* S = Ctx.GetPtr<FContextObjectTypeStruct>())
		{
			Remap[SrcIdx] = EnsureStructContext(TargetRoot, S->Struct, S->Direction);
		}
		else
		{
			Remap[SrcIdx] = INDEX_NONE; // 其他类型按需扩展
		}
	}
	return Remap;
}

// ---------- 辅助：在任意 InstancedStruct 内递归寻找 FChooserPropertyBinding，并把 ContextIndex 按映射表重定向 ----------
static void RemapBindingsInStruct(void* Memory, const UStruct* Type, const TArray<int32>& Remap)
{
	if (!Memory || !Type) return;

	for (TFieldIterator<FProperty> It(Type); It; ++It)
	{
		FProperty* P = *It;

		if (FStructProperty* SP = CastField<FStructProperty>(P))
		{
			uint8* Ptr = SP->ContainerPtrToValuePtr<uint8>(Memory);
			if (SP->Struct == TBaseStructure<FChooserPropertyBinding>::Get())
			{
				auto* B = reinterpret_cast<FChooserPropertyBinding*>(Ptr);
				if (B->ContextIndex >= 0 && B->ContextIndex < Remap.Num() && Remap[B->ContextIndex] != INDEX_NONE)
				{
					B->ContextIndex = Remap[B->ContextIndex];
				}
			}
			else
			{
				// 递归进入任意嵌套的 UStruct
				RemapBindingsInStruct(Ptr, SP->Struct, Remap);
			}
		}
		else if (FArrayProperty* AP = CastField<FArrayProperty>(P))
		{
			FScriptArrayHelper Helper(AP, P->ContainerPtrToValuePtr<void>(Memory));
			for (int32 i = 0; i < Helper.Num(); ++i)
			{
				void* ElemPtr = Helper.GetRawPtr(i);
				if (FStructProperty* InnerSP = CastField<FStructProperty>(AP->Inner))
				{
					RemapBindingsInStruct(ElemPtr, InnerSP->Struct, Remap);
				}
			}
		}
	}
}

// ---------- 辅助：复制一列并重映射绑定 ----------
static void CopyOneColumn_Remapped(const FInstancedStruct& Src, TArray<FInstancedStruct>& OutCols, const TArray<int32>& Remap)
{
	if (!Src.IsValid()) return;

	const UScriptStruct* Type = Src.GetScriptStruct();

	FInstancedStruct Dst;
	Dst.InitializeAs(Type);
	Type->CopyScriptStruct(Dst.GetMutableMemory(), Src.GetMemory());

	RemapBindingsInStruct(Dst.GetMutableMemory(), Type, Remap);

	OutCols.Add(MoveTemp(Dst));
}

// ---------- 辅助：创建子表，Root 指向 TargetRoot，确保 Outer 在 TargetRoot 下 ----------
static UChooserTable* CreateChildChooser(UChooserTable* TargetRoot, const FString& NameHint)
{
	if (!TargetRoot) return nullptr;

	// 避免重名（AddNestedChooser 内部也会处理编号冲突，但这里尽量给个可读名字）
	FName UniqueName = MakeUniqueObjectName(TargetRoot, UChooserTable::StaticClass(), FName(*NameHint));

	UChooserTable* NewChild = NewObject<UChooserTable>(TargetRoot, UChooserTable::StaticClass(), UniqueName);
	if (!NewChild) return nullptr;

#if WITH_EDITOR
	NewChild->Modify();

#endif
	NewChild->RootChooser = TargetRoot;            // ★关键：指到真正的根

#if WITH_EDITOR
	TargetRoot->MarkPackageDirty();

#endif
	return NewChild;
}

// 树重建
static void RebuildNestedTreeFromResults(UChooserTable* Parent)
{
	if (!Parent) return;
#if WITH_EDITORONLY_DATA
	Parent->NestedChoosers.Reset();

	for (const FInstancedStruct& Res : Parent->ResultsStructs)
	{
		const UScriptStruct* T = Res.GetScriptStruct();
		if (T == FNestedChooser::StaticStruct())
		{
			if (const FNestedChooser* N = Res.GetPtr<FNestedChooser>())
			{
				if (N->Chooser) Parent->AddNestedChooser(N->Chooser);
			}
		}
		else if (T == FEvaluateChooser::StaticStruct())
		{
			if (const FEvaluateChooser* E = Res.GetPtr<FEvaluateChooser>())
			{
				if (E->Chooser) Parent->AddNestedChooser(E->Chooser);
			}
		}
	}
	Parent->NestedChoosersChanged.Broadcast();
#endif
}

// ---------- 辅助：根据父子关系生成稳定的、可读且基本不冲突的名字 ----------
static FName MakeStableChildName(const UChooserTable* TargetRoot, const UChooserTable* SrcChild, const UChooserTable* SrcParent = nullptr)
{
	// 优先用 “父名__子名” 避免简单重名；还有多层嵌套时也更直观
	FString Base = SrcChild ? SrcChild->GetName() : TEXT("Child");
	if (SrcParent)
	{
		Base = SrcParent->GetName() + TEXT("__") + Base;
	}

	// 如果还是冲突，就再加一个短 hash（来源于源子表的对象路径，保证稳定）
	auto ExistsInOuter = [&](const FName& TestName) -> bool
	{
		return StaticFindObjectFast(
			UChooserTable::StaticClass(),
			const_cast<UChooserTable*>(TargetRoot), // 去掉 const，再传
			TestName
		) != nullptr;
	};

	FName Candidate(*Base);
	if (!ExistsInOuter(Candidate))
	{
		return Candidate;
	}

	// 追加短 hash，避免走 _0/_1
	uint32 Hash = FCrc::StrCrc32(*SrcChild->GetPathName()); // 稳定
	Candidate = FName(*FString::Printf(TEXT("%s_%08X"), *Base, Hash & 0xFFFFFFFF));
	if (!ExistsInOuter(Candidate))
	{
		return Candidate;
	}

	// 兜底再跑一遍递增（基本到不了这里）
	for (int i = 2; i < 1000; ++i)
	{
		Candidate = FName(*FString::Printf(TEXT("%s_%d"), *Base, i));
		if (!ExistsInOuter(Candidate))
		{
			return Candidate;
		}
	}
	return MakeUniqueObjectName(const_cast<UChooserTable*>(TargetRoot), UChooserTable::StaticClass(), *Base); // 最后兜底
}
// ---------- 辅助：创建/复用子表（稳定命名 + 不产生 _0/_1） ----------
static UChooserTable* CreateOrReuseChildChooser(UChooserTable* TargetRoot, const UChooserTable* SrcParent, const UChooserTable* SrcChild)
{
	if (!TargetRoot || !SrcChild) return nullptr;

	const FName DesiredName = MakeStableChildName(TargetRoot, SrcChild, SrcParent);

	// 1) 先查是否已有同名子表（上一次拷贝遗留或重复引用）=> 直接复用
	if (UObject* Existing = StaticFindObjectFast(UChooserTable::StaticClass(), TargetRoot, DesiredName))
	{
		if (UChooserTable* ExistTable = Cast<UChooserTable>(Existing))
		{
#if WITH_EDITOR
			ExistTable->Modify();
#endif
			ExistTable->RootChooser = TargetRoot; // 防御性同步
			// 不清空内容：可能你希望多处引用指向同一个子表
			return ExistTable;
		}
	}

	// 2) 没有就新建（名字我们已“去重”，基本不会走 _0/_1）
	UChooserTable* NewChild = NewObject<UChooserTable>(TargetRoot, UChooserTable::StaticClass(), DesiredName);
	if (!NewChild) return nullptr;

#if WITH_EDITOR
	NewChild->Modify();
#endif
	NewChild->RootChooser = TargetRoot;

#if WITH_EDITOR
	TargetRoot->MarkPackageDirty();
#endif
	return NewChild;
}
static UChooserTable* CreateOrReplaceChildChooser(
	UChooserTable* TargetRoot,
	const FString& NameHint
){
	if (!TargetRoot) return nullptr;

	FName DesiredName(*NameHint);

	// 1. 如果已存在同名子表，直接复用
	if (UChooserTable* Exist = FindObject<UChooserTable>(TargetRoot, *NameHint))
	{
#if WITH_EDITOR
		Exist->Modify();
#endif
		Exist->RootChooser = TargetRoot;

		// 清空旧数据，防止叠加
		Exist->ColumnsStructs.Reset();
#if WITH_EDITORONLY_DATA
		Exist->ResultsStructs.Reset();
		Exist->NestedChoosers.Reset();
#endif
		return Exist;
	}

	// 2. 不存在就新建
	UChooserTable* NewChild = NewObject<UChooserTable>(
		TargetRoot,
		UChooserTable::StaticClass(),
		DesiredName
	);

#if WITH_EDITOR
	NewChild->Modify();
	TargetRoot->MarkPackageDirty();
#endif

	NewChild->RootChooser = TargetRoot;
	return NewChild;
}

void ClearChooserTable(UChooserTable* ChooserTable)
{
	if (!ChooserTable)
	{
		return;
	}

	// 清空运行时数据
	ChooserTable->ColumnsStructs.Empty();
	ChooserTable->ContextData.Empty();
	ChooserTable->FallbackResult.Reset();
	ChooserTable->CookedResults.Empty();

#if WITH_EDITORONLY_DATA
	// 清空编辑器数据
	ChooserTable->ResultsStructs.Empty();
	ChooserTable->DisabledRows.Empty();
	ChooserTable->NestedChoosers.Empty();
	ChooserTable->Version = 0;
#endif

	// 清理根引用
	ChooserTable->RootChooser = nullptr;

	// 强制收缩容量，让内存回收
	ChooserTable->ColumnsStructs.Shrink();
	ChooserTable->ContextData.Shrink();
	ChooserTable->CookedResults.Shrink();

#if WITH_EDITORONLY_DATA
	ChooserTable->ResultsStructs.Shrink();
	ChooserTable->DisabledRows.Shrink();
	ChooserTable->NestedChoosers.Shrink();
#endif
}


void ClearChooserTableRecursive(UChooserTable* Root)
{
	if (!Root) return;

	// 记录访问，避免环
	TSet<UChooserTable*> Visited;
	// 用栈做迭代式 DFS，避免递归栈溢出
	TArray<UChooserTable*> Stack;
	Stack.Add(Root);

	while (Stack.Num() > 0)
	{
		// UChooserTable* Cur = Stack.Pop(false);
		UChooserTable* Cur = Stack.Pop(EAllowShrinking::No);
		if (!Cur || Visited.Contains(Cur)) continue;
		Visited.Add(Cur);

#if WITH_EDITORONLY_DATA
		// 在清理当前表之前，先把它的子表压栈
		// 过滤空指针、重复引用与自指
		for (UChooserTable* Child : Cur->NestedChoosers)
		{
			if (Child && Child != Cur && !Visited.Contains(Child))
			{
				Stack.Add(Child);
			}
		}
#endif

		// 清当前表（你已有的单表清理函数）
		ClearChooserTable(Cur);
	}
}

static void RebuildTreeRecursive(UChooserTable* Table)
{
	if (!Table) return;
	RebuildNestedTreeFromResults(Table);
#if WITH_EDITORONLY_DATA
	for (UChooserTable* Child : Table->NestedChoosers)
	{
		RebuildTreeRecursive(Child);
	}
#endif
}

// =================== 你的函数：递归复制（修复绑定丢失） ===================
void UChooserTableUtility::OnCopyChooserAllData(UChooserTable* SourceChooserTable, UChooserTable* TargetChooserTable)
{
	if (!SourceChooserTable || !TargetChooserTable) return;
	
	UChooserTable* SourceRoot = SourceChooserTable->GetRootChooser();
	UChooserTable* TargetRoot = TargetChooserTable->GetRootChooser();

	// A) 同步 Context，并构建“源索引 -> 目标索引”的映射
	const TArray<int32> CtxRemap = BuildContextIndexRemap(SourceRoot, TargetRoot);

	// B) 先复制列（重映射绑定）
	for (const FInstancedStruct& SrcCol : SourceChooserTable->ColumnsStructs)
	{
		CopyOneColumn_Remapped(SrcCol, TargetChooserTable->ColumnsStructs, CtxRemap);
	}

	// C) 复制结果（含嵌套），嵌套递归处理
	for (const FInstancedStruct& SourceInstance : SourceChooserTable->ResultsStructs)
	{
		if (!SourceInstance.IsValid()) continue;

		const UScriptStruct* Type = SourceInstance.GetScriptStruct();

		if (Type == FNestedChooser::StaticStruct())
		{
			const FNestedChooser* Nested = SourceInstance.GetPtr<FNestedChooser>();
			if (Nested && Nested->Chooser)
			{
				UChooserTable* SrcChild = Nested->Chooser;
				// UChooserTable* NewChild = CreateChildChooser(TargetRoot,SrcChild->GetName());
				UChooserTable* NewChild = CreateOrReplaceChildChooser(TargetRoot, SrcChild->GetName());
				if (NewChild)
				{
					// 在目标结果里添加对应的 FNestedChooser
					FInstancedStruct NewRes; NewRes.InitializeAs<FNestedChooser>();
					NewRes.GetMutable<FNestedChooser>().Chooser = NewChild;
					TargetChooserTable->ResultsStructs.Add(MoveTemp(NewRes));

					// 递归拷贝子表
					OnCopyChooserAllData(SrcChild, NewChild);
#if WITH_EDITOR
					// ★ 关键：对子表做一次重建，这样子表能看到自己的下一级
					RebuildNestedTreeFromResults(NewChild);
#endif
				}
				continue;
			}
		}
		else if (Type == FEvaluateChooser::StaticStruct())
		{
			const FEvaluateChooser* Eval = SourceInstance.GetPtr<FEvaluateChooser>();
			if (Eval && Eval->Chooser)
			{
				UChooserTable* SrcChild = Eval->Chooser;
				UChooserTable* NewChild = CreateChildChooser(TargetRoot,SrcChild->GetName());
				if (NewChild)
				{
					// 在目标结果里添加对应的 FEvaluateChooser
					FInstancedStruct NewRes; NewRes.InitializeAs<FEvaluateChooser>();
					NewRes.GetMutable<FEvaluateChooser>().Chooser = NewChild;
					TargetChooserTable->ResultsStructs.Add(MoveTemp(NewRes));

					// 递归拷贝子表
					OnCopyChooserAllData(SrcChild, NewChild);
#if WITH_EDITOR
					// ★ 同上：对子表重建
					RebuildNestedTreeFromResults(NewChild);
#endif
				}
				continue;
			}
		}

		// 其他结果类型（如 FAssetChooser 等）：直接深拷贝，并做一次绑定重映射（防御性）
		FInstancedStruct NewRes;
		NewRes.InitializeAs(Type);
		Type->CopyScriptStruct(NewRes.GetMutableMemory(), SourceInstance.GetMemory());
		RemapBindingsInStruct(NewRes.GetMutableMemory(), Type, CtxRemap);

		TargetChooserTable->ResultsStructs.Add(MoveTemp(NewRes));
	}

#if WITH_EDITOR
	// RebuildNestedTreeFromResults(TargetChooserTable);
	// RebuildNestedTreeFromResults(TargetRoot);
	// RebuildTreeRecursive(TargetRoot);

	TargetRoot->Compile(true);
	TargetRoot->MarkPackageDirty();
	TargetRoot->PostEditChange();
	
#endif
}

void UChooserTableUtility::CopyChooserAllData(UChooserTable* SourceChooserTable, UChooserTable* TargetChooserTable)
{	if (!SourceChooserTable || !TargetChooserTable) return;
	ClearChooserTableRecursive(TargetChooserTable);
	OnCopyChooserAllData(SourceChooserTable, TargetChooserTable);

#if WITH_EDITOR


	TargetChooserTable->PostEditChange();
	TargetChooserTable->MarkPackageDirty();
	TargetChooserTable->CookData();  // 如果你走烘焙流程
#endif
}

void UChooserTableUtility::ClearChooserTableAllData(UChooserTable* Table)
{
	if (!Table){return;}
	ClearChooserTableRecursive(Table);
}


int32 UChooserTableUtility::EnsureStructParameter(
	UChooserTable* Table,
	UScriptStruct* StructType,
	bool bAsOutput,
	bool bUnique)
{
	if (!Table || !StructType) return INDEX_NONE;

#if WITH_EDITOR
	Table->Modify();
#endif

	const EContextObjectDirection DesiredDir = bAsOutput
		? EContextObjectDirection::Write   // Output
		: EContextObjectDirection::Read;   // Input

	// 查找是否已有相同 Struct 的参数
	int32 FoundIndex = INDEX_NONE;
	for (int32 i = 0; i < Table->ContextData.Num(); ++i)
	{
		const FInstancedStruct& S = Table->ContextData[i];
		if (S.GetScriptStruct() == FContextObjectTypeStruct::StaticStruct())
		{
			const FContextObjectTypeStruct* Ctx = S.GetPtr<FContextObjectTypeStruct>();
			if (Ctx && Ctx->Struct == StructType)
			{
				FoundIndex = i;
				if (bUnique)
				{
					// 只更新方向，不重复添加
					FContextObjectTypeStruct Copy = *Ctx;
					Copy.Direction = DesiredDir;
					Table->ContextData[i].InitializeAs(FContextObjectTypeStruct::StaticStruct());
					*Table->ContextData[i].GetMutablePtr<FContextObjectTypeStruct>() = Copy;

#if WITH_EDITOR
					Table->MarkPackageDirty();
#endif
					return i;
				}
				// 不唯一时，仍然允许继续向后追加
			}
		}
	}

	// 追加一个新的 Struct Parameter
	FInstancedStruct NewSlot;
	NewSlot.InitializeAs(FContextObjectTypeStruct::StaticStruct());
	{
		FContextObjectTypeStruct& Ctx = NewSlot.GetMutable<FContextObjectTypeStruct>();
		Ctx.Struct    = StructType;
		Ctx.Direction = DesiredDir;
	}
	const int32 NewIndex = Table->ContextData.Add(MoveTemp(NewSlot));

#if WITH_EDITOR
	Table->MarkPackageDirty();
#endif
	return NewIndex;
}



// 小工具：在运行包里不依赖编辑器事务
struct FScopedTransactionDummy { explicit FScopedTransactionDummy(const FText&) {} };
#if WITH_EDITOR
using FScopedTransactionMaybe = FScopedTransaction;
#else
using FScopedTransactionMaybe = FScopedTransactionDummy;
#endif

static FORCEINLINE UChooserTable* GetChildFromResult(const FInstancedStruct& Res)
{
	if (!Res.IsValid()) return nullptr;
	const UScriptStruct* Ty = Res.GetScriptStruct();
	if (Ty == FNestedChooser::StaticStruct())
	{
		const FNestedChooser* N = Res.GetPtr<FNestedChooser>();
		return N ? N->Chooser : nullptr;
	}
	if (Ty == FEvaluateChooser::StaticStruct())
	{
		const FEvaluateChooser* E = Res.GetPtr<FEvaluateChooser>();
		return E ? E->Chooser : nullptr;
	}
	return nullptr;
}

// 递归收集：从 Node 出发收集所有可达子表；顺便把 RootChooser 统一到 Root
void UChooserTableUtility::DFS_CollectReachable(
	UChooserTable* Node, UChooserTable* Root,
	TSet<UChooserTable*>& Visited, TSet<UChooserTable*>& Reachable)
{
	if (!Node) return;
	if (Visited.Contains(Node)) return;
	Visited.Add(Node);

	// 统一 RootChooser（防止 UI 指针漂移）
	if (Node->RootChooser != Root)
	{
#if WITH_EDITOR
		Node->Modify();
#endif
		Node->RootChooser = Root;
	}

	for (const FInstancedStruct& Res : Node->ResultsStructs)
	{
		if (!Res.IsValid()) continue;
		UChooserTable* Child = GetChildFromResult(Res);
		if (!Child) continue;

		// 过滤自环避免死递归
		if (Child == Node) continue;

		Reachable.Add(Child);
		DFS_CollectReachable(Child, Root, Visited, Reachable);
	}
}

bool UChooserTableUtility::CheckColumnBindings(const UChooserTable* Table, TArray<FString>& OutIssues)
{
	OutIssues.Reset();
	if (!Table)
	{
		OutIssues.Add(TEXT("Table is null."));
		return false;
	}

	for (int32 ColIdx = 0; ColIdx < Table->ColumnsStructs.Num(); ++ColIdx)
	{
		const FInstancedStruct& ColIS = Table->ColumnsStructs[ColIdx];
		const UScriptStruct*    ColType = ColIS.GetScriptStruct();     // ✅ 用 const UScriptStruct*
		const void*             ColData = ColIS.GetMemory();           // ✅ 用 const void*
		if (!ColType || !ColData) { continue; }

		// InputValue (FInstancedStruct)
		const FStructProperty* InputProp = CastField<FStructProperty>(ColType->FindPropertyByName(TEXT("InputValue")));
		if (!InputProp) { continue; }

		const FInstancedStruct* ParamIS = InputProp->ContainerPtrToValuePtr<FInstancedStruct>(ColData);
		if (!ParamIS || !ParamIS->IsValid()) { continue; }

		const UScriptStruct* ParamType = ParamIS->GetScriptStruct();   // ✅ 用 const UScriptStruct*
		const void*          ParamData = ParamIS->GetMemory();         // ✅ 用 const void*
		if (!ParamType || !ParamData) { continue; }

		// Binding 子结构
		const FStructProperty* BindingProp = CastField<FStructProperty>(ParamType->FindPropertyByName(TEXT("Binding")));
		if (!BindingProp) { continue; }

		const void*           BindingPtr   = BindingProp->ContainerPtrToValuePtr<void>(ParamData); // 返回的是 void*，这里接成 const void*
		const UScriptStruct*  BindingType  = BindingProp->Struct;
		if (!BindingPtr || !BindingType) { continue; }

		// IsBoundToRoot
		bool bIsBoundToRoot = false;
		if (const FBoolProperty* BP = FindFProperty<FBoolProperty>(BindingType, TEXT("IsBoundToRoot")))
		{
			bIsBoundToRoot = BP->GetPropertyValue_InContainer(BindingPtr); // 接受 const void*
		}

		// PropertyBindingChain（兼容 _DEPRECATED），只读长度
		auto GetChainNum = [&](const FArrayProperty* AP) -> int32
		{
			if (!AP) return 0;
			const void* ArrayAddr = AP->ContainerPtrToValuePtr<void>(BindingPtr); // void* → 只读用
			const TArray<FName>* Chain = reinterpret_cast<const TArray<FName>*>(ArrayAddr);
			return Chain ? Chain->Num() : 0;
		};

		int32 ChainLen = 0;
		if (const FArrayProperty* AP = FindFProperty<FArrayProperty>(BindingType, TEXT("PropertyBindingChain")))
		{
			ChainLen = GetChainNum(AP);
		}
		else if (const FArrayProperty* AP2 = FindFProperty<FArrayProperty>(BindingType, TEXT("PropertyBindingChain_DEPRECATED")))
		{
			ChainLen = GetChainNum(AP2);
		}

		// 判定：不是 Root 绑定 且 链长度为 0 → 认为绑定丢失
		if (!bIsBoundToRoot && ChainLen == 0)
		{
			OutIssues.Add(FString::Printf(TEXT("[Col %d | %s] Binding lost (empty chain & not bound to root)."),
				ColIdx, ColType ? *ColType->GetName() : TEXT("Unknown")));
		}
	}

	return OutIssues.Num() == 0;
}



void UChooserTableUtility::ValidateAndFixChooserNestedTreeRecursive(UChooserTable* AnyTable, bool bHardReset /*=true*/)
{
	if (!AnyTable) return;

	UChooserTable* Root = AnyTable->GetRootChooser();
	if (!Root) Root = AnyTable;

	const FScopedTransactionMaybe Tx(NSLOCTEXT("Chooser", "ValidateFixNestedTreeRecursive", "Validate & Fix Nested Chooser Tree"));

#if WITH_EDITOR
	Root->Modify(true);
#endif

	// 1) 递归收集整棵“应当出现在 UI 的子表集合”
	TSet<UChooserTable*> Visited;
	TSet<UChooserTable*> Reachable;         // 不含 Root
	DFS_CollectReachable(Root, Root, Visited, Reachable);

	// 2) 把当前 UI（NestedChoosers）做成集合
	TSet<UChooserTable*> CurrentSet;
	for (UChooserTable* T : Root->NestedChoosers)
	{
		if (T && T != Root)
		{
			CurrentSet.Add(T);
		}
	}

	// 3) 差异判定
	const bool bDifferent = !CurrentSet.Difference(Reachable).IsEmpty()
	                      || !Reachable.Difference(CurrentSet).IsEmpty();

	// 4) 修复策略：可选“硬重建”（先清空后写入），最稳妥
	if (bDifferent || bHardReset)
	{
		// 清空 UI 列表
		Root->NestedChoosers.Reset();

		// 可选：如果你的 UI 期望把 Root 也显示出来，可加：
		// Root->AddNestedChooser(Root);

		// 稳定排序再写入（避免因哈希无序导致 UI 抖动）
		TArray<UChooserTable*> Sorted = Reachable.Array();
		Sorted.StableSort([](const UChooserTable& A, const UChooserTable& B)
		{
			return A.GetFName().LexicalLess(B.GetFName());
		});

		for (UChooserTable* Child : Sorted)
		{
			if (!Child) continue;
#if WITH_EDITOR
			Child->Modify();
#endif
			Child->RootChooser = Root;   // 双保险
			Root->AddNestedChooser(Child);
		}
	}

#if WITH_EDITOR
	// 5) 编译 + 标脏 + 刷新
	Root->Compile(true);
	Root->MarkPackageDirty();
	Root->PostEditChange();
#endif
}

bool UChooserTableUtility::ValidateChooserBindings(UChooserTable* ChooserTable, bool bRecursive, TArray<FString> &AllErrors)
{
	
	if (!ChooserTable)
	{
		AllErrors.Add(TEXT("ChooserTable为空"));
		return false;
	}

	// 验证当前表
	bool bIsCHTValid = ValidateSingleChooserBindings(ChooserTable, AllErrors);

	// 递归验证嵌套表
	if (bRecursive)
	{
		// 获取所有嵌套的Chooser表
		TArray<UChooserTable*> NestedTables = GetAllNestedChoosersRecursive(ChooserTable);
		for (UChooserTable* NestedTable : NestedTables)
		{
			if (NestedTable && NestedTable != ChooserTable)
			{
				/*直接将嵌套表的错误添加到总错误列表中
				错误消息已经包含了表名，所以不需要额外前缀*/ 
				ValidateSingleChooserBindings(NestedTable, AllErrors);
			}
		}
	}

	// 输出简化的结果
	if (AllErrors.Num() == 0)
	{
		UE_LOG(LogTemp, Log, TEXT("✅ CHT验证通过: %s"), *ChooserTable->GetName());
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("❌ CHT验证失败: %s"), *ChooserTable->GetName());
		for (const FString& Error : AllErrors)
		{
			UE_LOG(LogTemp, Error, TEXT("  - %s"), *Error);
		}
	}
	return bIsCHTValid;
	
}

// =================== Validation Helper Templates ===================

/**
 * 通用验证辅助：检查标准属性绑定（FChooserPropertyBinding）
 * @param Binding - 要验证的绑定
 * @param ChooserTable - 所属的ChooserTable
 * @param ColIdx - 列索引（用于错误消息）
 * @param ColumnTypeName - 列类型名称（用于错误消息）
 * @param OutErrors - 错误输出数组
 * @param bBindingOptional - 绑定是否可选（对于某些列类型如Randomize，绑定是可选的）
 * @return 是否有错误
 */
static bool ValidateStandardBinding(
	const FChooserPropertyBinding& Binding,
	UChooserTable* ChooserTable,
	int32 ColIdx,
	const FString& ColumnTypeName,
	TArray<FString>& OutErrors,
	bool bBindingOptional = false)
{
	// 获取表名用于错误信息
	const FString TableName = ChooserTable ? ChooserTable->GetName() : TEXT("Unknown");

	// 检查是否缺少绑定
	if (Binding.PropertyBindingChain.Num() == 0 && !Binding.IsBoundToRoot)
	{
		if (!bBindingOptional)  // 仅当绑定不是可选时才报错
		{
			OutErrors.Add(FString::Printf(TEXT("表[%s] %s列[%d]: 缺少属性绑定"),
				*TableName, *ColumnTypeName, ColIdx));
			return true; // 有错误
		}
		return false; // 绑定可选且为空，不算错误
	}

	// 对于非根绑定，验证绑定是否有效
	if (!Binding.IsBoundToRoot)
	{
		const_cast<FChooserPropertyBinding&>(Binding).Compile(ChooserTable, true);
		if (!Binding.CompiledBinding)
		{
			FString PropPath;
			for (const FName& Name : Binding.PropertyBindingChain)
			{
				if (!PropPath.IsEmpty()) PropPath += TEXT(".");
				PropPath += Name.ToString();
			}
			OutErrors.Add(FString::Printf(TEXT("表[%s] %s列[%d]: 属性'%s'不存在或类型不匹配"),
				*TableName, *ColumnTypeName, ColIdx, *PropPath));
			return true; // 有错误
		}
	}

	return false; // 无错误
}

/**
 * 通用验证辅助：检查枚举绑定（FChooserEnumPropertyBinding）
 */
static bool ValidateEnumBinding(
	const FChooserEnumPropertyBinding& Binding,
	UChooserTable* ChooserTable,
	int32 ColIdx,
	const FString& ColumnTypeName,
	TArray<FString>& OutErrors)
{
	// 获取表名用于错误信息
	const FString TableName = ChooserTable ? ChooserTable->GetName() : TEXT("Unknown");

	if (Binding.PropertyBindingChain.Num() == 0 && !Binding.IsBoundToRoot)
	{
		OutErrors.Add(FString::Printf(TEXT("表[%s] %s列[%d]: 缺少属性绑定"),
			*TableName, *ColumnTypeName, ColIdx));
		return true;
	}

	if (!Binding.IsBoundToRoot)
	{
		const_cast<FChooserEnumPropertyBinding&>(Binding).Compile(ChooserTable, true);
		if (!Binding.CompiledBinding)
		{
			FString PropPath;
			for (const FName& Name : Binding.PropertyBindingChain)
			{
				if (!PropPath.IsEmpty()) PropPath += TEXT(".");
				PropPath += Name.ToString();
			}
			OutErrors.Add(FString::Printf(TEXT("表[%s] %s列[%d]: 属性'%s'不存在或类型不匹配"),
				*TableName, *ColumnTypeName, ColIdx, *PropPath));
			return true;
		}
	}

	return false;
}

/**
 * 通用验证辅助：检查对象绑定（FChooserObjectPropertyBinding）
 */
static bool ValidateObjectBinding(
	const FChooserObjectPropertyBinding& Binding,
	UChooserTable* ChooserTable,
	int32 ColIdx,
	const FString& ColumnTypeName,
	TArray<FString>& OutErrors)
{
	// 获取表名用于错误信息
	const FString TableName = ChooserTable ? ChooserTable->GetName() : TEXT("Unknown");

	if (Binding.PropertyBindingChain.Num() == 0 && !Binding.IsBoundToRoot)
	{
		OutErrors.Add(FString::Printf(TEXT("表[%s] %s列[%d]: 缺少属性绑定"),
			*TableName, *ColumnTypeName, ColIdx));
		return true;
	}

	if (!Binding.IsBoundToRoot)
	{
		const_cast<FChooserObjectPropertyBinding&>(Binding).Compile(ChooserTable, true);
		if (!Binding.CompiledBinding)
		{
			FString PropPath;
			for (const FName& Name : Binding.PropertyBindingChain)
			{
				if (!PropPath.IsEmpty()) PropPath += TEXT(".");
				PropPath += Name.ToString();
			}
			OutErrors.Add(FString::Printf(TEXT("表[%s] %s列[%d]: 属性'%s'不存在或类型不匹配"),
				*TableName, *ColumnTypeName, ColIdx, *PropPath));
			return true;
		}
	}

	return false;
}

/**
 * 通用验证辅助：检查结构体绑定（FChooserStructPropertyBinding）
 */
static bool ValidateStructBinding(
	const FChooserStructPropertyBinding& Binding,
	UChooserTable* ChooserTable,
	int32 ColIdx,
	const FString& ColumnTypeName,
	TArray<FString>& OutErrors)
{
	// 获取表名用于错误信息
	const FString TableName = ChooserTable ? ChooserTable->GetName() : TEXT("Unknown");

	if (Binding.PropertyBindingChain.Num() == 0 && !Binding.IsBoundToRoot)
	{
		OutErrors.Add(FString::Printf(TEXT("表[%s] %s列[%d]: 缺少属性绑定"),
			*TableName, *ColumnTypeName, ColIdx));
		return true;
	}

	if (!Binding.IsBoundToRoot)
	{
		const_cast<FChooserStructPropertyBinding&>(Binding).Compile(ChooserTable, true);
		if (!Binding.CompiledBinding)
		{
			FString PropPath;
			for (const FName& Name : Binding.PropertyBindingChain)
			{
				if (!PropPath.IsEmpty()) PropPath += TEXT(".");
				PropPath += Name.ToString();
			}
			OutErrors.Add(FString::Printf(TEXT("表[%s] %s列[%d]: 属性'%s'不存在或类型不匹配"),
				*TableName, *ColumnTypeName, ColIdx, *PropPath));
			return true;
		}
	}

	return false;
}

// =================== Main Validation Function ===================

bool UChooserTableUtility::ValidateSingleChooserBindings(UChooserTable* ChooserTable, TArray<FString>& OutErrors)
{
	if (!ChooserTable)
	{
		OutErrors.Add(TEXT("ChooserTable is null"));
		return false;
	}

	bool bHasErrors = false;

	// 验证每个列的绑定
	for (int32 ColIdx = 0; ColIdx < ChooserTable->ColumnsStructs.Num(); ColIdx++)
	{
		const FInstancedStruct& ColStruct = ChooserTable->ColumnsStructs[ColIdx];

		#if WITH_EDITOR && 0  // 设为0以禁用详细日志
		if (const UScriptStruct* StructType = ColStruct.GetScriptStruct())
		{
			UE_LOG(LogTemp, Warning, TEXT("Column %d Type: %s"), ColIdx, *StructType->GetName());
		}
		#endif

		// 检查Bool列
		if (const FBoolColumn* BoolCol = ColStruct.GetPtr<FBoolColumn>())
		{
			if (const FBoolContextProperty* BoolParam = BoolCol->InputValue.GetPtr<FBoolContextProperty>())
			{
				bHasErrors |= ValidateStandardBinding(BoolParam->Binding, ChooserTable, ColIdx, TEXT("Bool"), OutErrors);
			}
		}
		// 检查GameplayTag列
		else if (const FGameplayTagColumn* TagCol = ColStruct.GetPtr<FGameplayTagColumn>())
		{
			if (const FGameplayTagContextProperty* TagParam = TagCol->InputValue.GetPtr<FGameplayTagContextProperty>())
			{
				bHasErrors |= ValidateStandardBinding(TagParam->Binding, ChooserTable, ColIdx, TEXT("GameplayTag"), OutErrors);
			}
		}
		// 检查Float列（FloatRange）
		else if (const FFloatRangeColumn* FloatCol = ColStruct.GetPtr<FFloatRangeColumn>())
		{
			if (const FFloatContextProperty* FloatParam = FloatCol->InputValue.GetPtr<FFloatContextProperty>())
			{
				bHasErrors |= ValidateStandardBinding(FloatParam->Binding, ChooserTable, ColIdx, TEXT("Float"), OutErrors);
			}
		}
		// 检查Int32列（Int32Range）
		else if (const FInt32RangeColumn* Int32Col = ColStruct.GetPtr<FInt32RangeColumn>())
		{
			if (const FInt32ContextProperty* Int32Param = Int32Col->InputValue.GetPtr<FInt32ContextProperty>())
			{
				bHasErrors |= ValidateStandardBinding(Int32Param->Binding, ChooserTable, ColIdx, TEXT("Int32"), OutErrors);
			}
		}
		// 检查Name列
		else if (const FChooserNameColumn* NameCol = ColStruct.GetPtr<FChooserNameColumn>())
		{
			if (const FNameContextProperty* NameParam = NameCol->InputValue.GetPtr<FNameContextProperty>())
			{
				bHasErrors |= ValidateStandardBinding(NameParam->Binding, ChooserTable, ColIdx, TEXT("Name"), OutErrors);
			}
		}
		// 检查Enum列
		else if (const FEnumColumn* EnumCol = ColStruct.GetPtr<FEnumColumn>())
		{
			if (const FEnumContextProperty* EnumParam = EnumCol->InputValue.GetPtr<FEnumContextProperty>())
			{
				bHasErrors |= ValidateEnumBinding(EnumParam->Binding, ChooserTable, ColIdx, TEXT("Enum"), OutErrors);
			}
		}
		// 检查MultiEnum列
		else if (const FMultiEnumColumn* MultiEnumCol = ColStruct.GetPtr<FMultiEnumColumn>())
		{
			if (const FEnumContextProperty* EnumParam = MultiEnumCol->InputValue.GetPtr<FEnumContextProperty>())
			{
				bHasErrors |= ValidateEnumBinding(EnumParam->Binding, ChooserTable, ColIdx, TEXT("MultiEnum"), OutErrors);
			}
		}
		// 检查Object列
		else if (const FObjectColumn* ObjCol = ColStruct.GetPtr<FObjectColumn>())
		{
			if (const FObjectContextProperty* ObjParam = ObjCol->InputValue.GetPtr<FObjectContextProperty>())
			{
				bHasErrors |= ValidateObjectBinding(ObjParam->Binding, ChooserTable, ColIdx, TEXT("Object"), OutErrors);
			}
		}
		// 检查ObjectClass列（基于Object引用的类检查）
		else if (const FObjectClassColumn* ObjClassCol = ColStruct.GetPtr<FObjectClassColumn>())
		{
			if (const FObjectContextProperty* ObjParam = ObjClassCol->InputValue.GetPtr<FObjectContextProperty>())
			{
				bHasErrors |= ValidateObjectBinding(ObjParam->Binding, ChooserTable, ColIdx, TEXT("ObjectClass"), OutErrors);
			}
		}
		// 检查GameplayTagQuery列（验证GameplayTagContainer绑定）
		else if (const FGameplayTagQueryColumn* TagQueryCol = ColStruct.GetPtr<FGameplayTagQueryColumn>())
		{
			if (const FGameplayTagContextProperty* TagParam = TagQueryCol->InputValue.GetPtr<FGameplayTagContextProperty>())
			{
				bHasErrors |= ValidateStandardBinding(TagParam->Binding, ChooserTable, ColIdx, TEXT("GameplayTagQuery"), OutErrors);
			}
		}
		// 检查FloatDifference列（评分列）
		else if (const FFloatDistanceColumn* FloatDistCol = ColStruct.GetPtr<FFloatDistanceColumn>())
		{
			if (const FFloatContextProperty* FloatParam = FloatDistCol->InputValue.GetPtr<FFloatContextProperty>())
			{
				bHasErrors |= ValidateStandardBinding(FloatParam->Binding, ChooserTable, ColIdx, TEXT("FloatDifference"), OutErrors);
			}
		}
		// 检查OutputBool列
		else if (const FOutputBoolColumn* OutputBoolCol = ColStruct.GetPtr<FOutputBoolColumn>())
		{
			if (const FBoolContextProperty* BoolParam = OutputBoolCol->InputValue.GetPtr<FBoolContextProperty>())
			{
				bHasErrors |= ValidateStandardBinding(BoolParam->Binding, ChooserTable, ColIdx, TEXT("OutputBool"), OutErrors);
			}
		}
		// 检查OutputEnum列
		else if (const FOutputEnumColumn* OutputEnumCol = ColStruct.GetPtr<FOutputEnumColumn>())
		{
			if (const FEnumContextProperty* EnumParam = OutputEnumCol->InputValue.GetPtr<FEnumContextProperty>())
			{
				bHasErrors |= ValidateEnumBinding(EnumParam->Binding, ChooserTable, ColIdx, TEXT("OutputEnum"), OutErrors);
			}
		}
		// 检查OutputFloat列
		else if (const FOutputFloatColumn* OutputFloatCol = ColStruct.GetPtr<FOutputFloatColumn>())
		{
			if (const FFloatContextProperty* FloatParam = OutputFloatCol->InputValue.GetPtr<FFloatContextProperty>())
			{
				bHasErrors |= ValidateStandardBinding(FloatParam->Binding, ChooserTable, ColIdx, TEXT("OutputFloat"), OutErrors);
			}
		}
		// 检查OutputGameplayTagQuery列
		else if (const FOutputGameplayTagQueryColumn* OutputTagQueryCol = ColStruct.GetPtr<FOutputGameplayTagQueryColumn>())
		{
			if (const FGameplayTagQueryContextProperty* TagQueryParam = OutputTagQueryCol->InputValue.GetPtr<FGameplayTagQueryContextProperty>())
			{
				bHasErrors |= ValidateStandardBinding(TagQueryParam->Binding, ChooserTable, ColIdx, TEXT("OutputGameplayTagQuery"), OutErrors);
			}
		}
		// 检查OutputObject列
		else if (const FOutputObjectColumn* OutputObjCol = ColStruct.GetPtr<FOutputObjectColumn>())
		{
			if (const FObjectContextProperty* ObjParam = OutputObjCol->InputValue.GetPtr<FObjectContextProperty>())
			{
				bHasErrors |= ValidateObjectBinding(ObjParam->Binding, ChooserTable, ColIdx, TEXT("OutputObject"), OutErrors);
			}
		}
		// 检查OutputStruct列
		else if (const FOutputStructColumn* OutputCol = ColStruct.GetPtr<FOutputStructColumn>())
		{
			if (const FStructContextProperty* StructParam = OutputCol->InputValue.GetPtr<FStructContextProperty>())
			{
				bHasErrors |= ValidateStructBinding(StructParam->Binding, ChooserTable, ColIdx, TEXT("OutputStruct"), OutErrors);
			}
		}
		// 检查Randomize列（绑定是可选的）
		else if (const FRandomizeColumn* RandomCol = ColStruct.GetPtr<FRandomizeColumn>())
		{
			if (const FRandomizeContextProperty* RandomParam = RandomCol->InputValue.GetPtr<FRandomizeContextProperty>())
			{
				// Randomize列的绑定是可选的，传入 bBindingOptional=true
				bHasErrors |= ValidateStandardBinding(RandomParam->Binding, ChooserTable, ColIdx, TEXT("Randomize"), OutErrors, true);
			}
		}
	}

	return !bHasErrors;
}


