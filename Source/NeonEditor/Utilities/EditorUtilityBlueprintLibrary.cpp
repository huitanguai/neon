// Fill out your copyright notice in the Description page of Project Settings.


#include "Utilities/EditorUtilityBlueprintLibrary.h"


template <typename T>
bool UDataTableBlueprintLibrary::RegenerateDataTable(UDataTable* DataTable, TArray<T> Data)
{
	static_assert(TIsDerivedFrom<T, FTableRowBase>::Value, "T must inherit from FTableRowBase");
	if (DataTable->GetRowStruct() == T::StaticStruct())
	{
		DataTable->EmptyTable();
		for (int i = 0; i < Data.Num(); i++)
		{
			DataTable->AddRow(FName("Mat",i), Data[i]);
		}
		return DataTable->MarkPackageDirty();
	}
	return false;
}

bool UDataTableBlueprintLibrary::RegenerateDataTable(UDataTable* DataTable, TArray<FPostProcessMaterialData> Data)
{
	return RegenerateDataTable<FPostProcessMaterialData>(DataTable, Data);
}


template <typename T>
bool UDataTableBlueprintLibrary::ChangeRowDataAtIndex(UDataTable* DataTable, const int32 Index, const T& NewRowData)
{
	// 获取所有行数据的映射表
	const TMap<FName, uint8*> RowDataMap = DataTable->GetRowMap();
	if (Index >= 0 && Index < RowDataMap.Num())
	{
		TArray<uint8*> RowData;
		RowDataMap.GenerateValueArray(RowData);
		static_assert(TIsDerivedFrom<T, FTableRowBase>::Value, "T must inherit from FTableRowBase");
		if (DataTable->GetRowStruct() == T::StaticStruct()) // 判断结构体类型一致
		{
			T* TypedRowData = reinterpret_cast<T*>(RowData[Index]); // 转化指针为对应结构体类型指针
			*TypedRowData = NewRowData;
			return DataTable->MarkPackageDirty();
		}
	}
	return false;
}

UUserWidget* UEditorUtilityBlueprintLibrary::GetUserWidgetFromItem(UListView* ListView, UObject* Item)
{
	return ListView->GetEntryWidgetFromItem<UUserWidget>(Item);
}


void UEditorUtilityBlueprintLibrary::SetTextBoxBackgroundColor(UEditableTextBox* target, FLinearColor Color)
{
	target->WidgetStyle.BackgroundColor = Color;
}

void UEditorUtilityBlueprintLibrary::SetComboBoxStringBackgroundColor(UEditorUtilityComboBoxString* target, FLinearColor Color)
{
	FComboBoxStyle ComboBoxStyle = target->GetWidgetStyle();
	ComboBoxStyle.ComboButtonStyle.ButtonStyle.Normal.TintColor = Color;
	target->SetWidgetStyle(ComboBoxStyle);
	//target->WidgetStyle.ComboButtonStyle.ButtonStyle.Normal.TintColor = Color;
}

void UEditorUtilityBlueprintLibrary::SetSpinBoxBackgroundColor(UEditorUtilitySpinBox* target, FLinearColor Color)
{
	FSpinBoxStyle SpinBoxStyle = target->GetWidgetStyle();
	SpinBoxStyle.BackgroundBrush.TintColor = Color;
	target->SetWidgetStyle(SpinBoxStyle);
	//target->WidgetStyle.BackgroundBrush.TintColor = Color;
}

void UEditorUtilityBlueprintLibrary::SetItemAtIndex(UListView* ListView, int32 Index, UObject* Item)
{
	TArray<UObject*> Items = ListView->GetListItems();
	Items[Index] = Item;
	ListView->SetListItems(Items);
}


