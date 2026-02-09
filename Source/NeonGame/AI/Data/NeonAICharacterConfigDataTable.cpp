#include "NeonAICharacterConfigDataTable.h"

#include "NeonAIAbilityConfigDataAsset.h"
#include "NeonAIPawnDataAsset.h"
#include "AI/NeonAIConfigAsset.h"
#include "AI/Character/NeonAICharacter.h"
#include "Engine/DataTable.h"
#include "Misc/DataValidation.h"

void FNeonAICharacterConfigTableRow::OnPostDataImport(const UDataTable* InDataTable, const FName InRowName,
                                                      TArray<FString>& OutCollectedImportProblems)
{
	FGameplayTagTableRow::OnPostDataImport(InDataTable, InRowName, OutCollectedImportProblems);
	UpdateInfo(InDataTable, InRowName);
}

void FNeonAICharacterConfigTableRow::OnDataTableChanged(const UDataTable* InDataTable, const FName InRowName)
{
	FGameplayTagTableRow::OnDataTableChanged(InDataTable, InRowName);
	UpdateInfo(InDataTable, InRowName);
}

#if WITH_EDITOR
EDataValidationResult FNeonAICharacterConfigTableRow::IsDataValid(FDataValidationContext& Context) const
{
	if (ID == INDEX_NONE)
	{
		Context.AddError(FText::AsCultureInvariant(TEXT("ID 非法!")));
		return EDataValidationResult::Invalid;
	}
	
#if WITH_EDITORONLY_DATA
	if (CachedDataTable.IsValid())
	{
		const UDataTable* DataTable = CachedDataTable.Get();
		TArray<FName> DuplicateRows;
		
		for (const FName& RowName : DataTable->GetRowNames())
		{
			const FNeonAICharacterConfigTableRow* Row = DataTable->FindRow<FNeonAICharacterConfigTableRow>(RowName, TEXT("NeonAICharacterConfigValidation"), false);
			if (!Row || Row->ID != ID)
			{
				continue;
			}

			DuplicateRows.Add(RowName);
		}

		if (DuplicateRows.Num() > 1)
		{
			TArray<FString> DuplicateRowNames;
			for (const FName& RowName : DuplicateRows)
			{
				DuplicateRowNames.Add(RowName.ToString());
			}

			const FString JoinedRowNames = FString::Join(DuplicateRowNames, TEXT(", "));
			Context.AddWarning(FText::Format(
				FText::AsCultureInvariant(TEXT("ID 重复: {0} 出现在行 {1}!")),
				FText::AsNumber(ID),
				FText::AsCultureInvariant(JoinedRowNames)));
			return EDataValidationResult::Invalid;
		}
	}
#endif
	
	if (Tag == NAME_None)
	{
		Context.AddError(FText::AsCultureInvariant(TEXT("Tag 非法，Tag由数据表行名生成，请检查行名是否正确!")));
		return EDataValidationResult::Invalid;
	}

	if (AIConfigAsset.IsNull())
	{
		Context.AddWarning(FText::AsCultureInvariant(TEXT("配置为空!")));
		return EDataValidationResult::Invalid;
	}

	if (UNeonAIConfigAsset* AIConfigAssetObj = AIConfigAsset.LoadSynchronous())
	{
		if (!IsValid(AIConfigAssetObj->GetCharacterClass()))
		{
			Context.AddWarning(FText::AsCultureInvariant(TEXT("AI Config中CharacterClass未配置!")));
			return EDataValidationResult::Invalid;
		}
	}
	else
	{
		Context.AddWarning(FText::AsCultureInvariant(TEXT("AI Config加载失败!")));
		return EDataValidationResult::Invalid;
	}
	
	return EDataValidationResult::NotValidated;
}
#endif

void FNeonAICharacterConfigTableRow::UpdateInfo(const UDataTable* DataTable, const FName RowName)
{
	static const FName InvalidRowName = TEXT("NewRow");
	if (RowName != InvalidRowName)
	{
		Tag = RowName;
	}
	else
	{
		Tag = NAME_None;
	}
#if WITH_EDITORONLY_DATA
	CachedDataTable = DataTable;
#endif
	if (Tag != NAME_None)
	{
		TArray<FString> SplitStrings;
		FString TagString = Tag.ToString();
		TagString.ParseIntoArray(SplitStrings, TEXT("."), true);
		if (SplitStrings.Num() >= 2)
		{
			Race = FName(SplitStrings[1]);
		}
		else
		{
			Race = NAME_None;
		}
	}
	UpdateInfoFormConfig();
}

void FNeonAICharacterConfigTableRow::UpdateInfoFormConfig()
{
	if (AIConfigAsset.IsNull())
	{
		return;
	}
	if (UNeonAIConfigAsset* AIConfigAssetObj = AIConfigAsset.LoadSynchronous())
	{
		PawnClass = AIConfigAssetObj->CharacterClass;
		UNeonAIPawnData* PawnData = nullptr;
		UNeonAIAbilityConfigAsset* AbilityConfigAsset = nullptr;
		TArray<UNeonAIPrimaryDataAsset*> DataAssets;
		AIConfigAssetObj->GetConfig().GetCombinedConfigs(DataAssets);
		for (UNeonAIPrimaryDataAsset* DataAsset : DataAssets)
		{
			if (DataAsset->IsA(UNeonAIPawnData::StaticClass()))
			{
				PawnData = Cast<UNeonAIPawnData>(DataAsset);
			}
			else if (DataAsset->IsA(UNeonAIAbilityConfigAsset::StaticClass()))
			{
				AbilityConfigAsset = Cast<UNeonAIAbilityConfigAsset>(DataAsset);
			}
		}
		
		if (PawnData)
		{
			Size = PawnData->MonsterSizeType;
		}

		if (AbilityConfigAsset)
		{
			
		}
	}
}
