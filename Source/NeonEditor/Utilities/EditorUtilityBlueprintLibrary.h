// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "EditorUtilityWidgetComponents.h"
#include "Engine/DataTable.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Tools/PostProcessMaterialManager/PostProcessMaterialsManager.h"
#include "EditorUtilityBlueprintLibrary.generated.h"

/**
 * 添加EditorUtilityWidget内各类控件操作的蓝图函数
 */
UCLASS()
class NEONEDITOR_API UEditorUtilityBlueprintLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable)
	static void SetTextBoxBackgroundColor(UEditableTextBox* target,FLinearColor Color);
	
	UFUNCTION(BlueprintCallable)
	static void SetComboBoxStringBackgroundColor(UEditorUtilityComboBoxString* target,FLinearColor Color);
	
	UFUNCTION(BlueprintCallable)
	static void SetSpinBoxBackgroundColor(UEditorUtilitySpinBox* target, FLinearColor Color);
	
	UFUNCTION(BlueprintCallable)
	static void SetItemAtIndex(UListView* ListView, int32 Index, UObject* Item);

	UFUNCTION(BlueprintCallable)
	static UUserWidget* GetUserWidgetFromItem(UListView* ListView, UObject* Item);
};

/**
 * 添加编辑器下对数据表数据进行修改的蓝图函数
 */
UCLASS()
class NEONEDITOR_API UDataTableBlueprintLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
	
public:
	template<typename T>
	static bool RegenerateDataTable(UDataTable* DataTable, TArray<T> Data);

	UFUNCTION(BlueprintCallable)
	static bool RegenerateDataTable(UDataTable* DataTable, TArray<FPostProcessMaterialData> Data);
	
	template <typename T>
	static bool ChangeRowDataAtIndex(UDataTable* DataTable, int32 Index, const T& NewRowData);
};
