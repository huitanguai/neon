#include "EditorValidator_POIData.h"
#include "GameplayTagsManager.h"
#include "GameplayTagsEditorModule.h"
#include "EditorValidator.h"
#include "Task/TaskStateTreeType.h"

UEditorValidator_POIData::UEditorValidator_POIData()
{
}

bool UEditorValidator_POIData::CanValidateAsset_Implementation(const FAssetData& InAssetData, UObject* InObject,
                                                               FDataValidationContext& InContext) const
{
	if (!InObject || !InObject->IsA<UDataTable>())
	{
		return false;
	}

	FString CurrentPath = InAssetData.PackageName.ToString();
	return CurrentPath.Equals("/Game/Gameplay/DataTable/DT_PCG_POI_Type") || CurrentPath.
		Equals("/Game/Gameplay/DataTable/DT_PCG_POI_Size") || CurrentPath.Equals(
			"/Game/Gameplay/DataTable/DT_PCG_POI_MapTheme");
}

EDataValidationResult UEditorValidator_POIData::ValidateLoadedAsset_Implementation(
	const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& InContext)
{
	UDataTable* TagTable = Cast<UDataTable>(InAsset);
	if (!TagTable || TagTable->RowStruct != FGameplayTagTableRow::StaticStruct())
	{
		return EDataValidationResult::NotValidated;
	}

	EDataValidationResult TotalResult = EDataValidationResult::Valid;

	TArray<FGameplayTagTableRow*> TagRows;
	TagTable->GetAllRows<FGameplayTagTableRow>(TEXT("TagValidation"), TagRows);

	for (int32 i = 0; i < TagRows.Num(); ++i)
	{
		FGameplayTagTableRow* Row = TagRows[i];
		FString TagName = Row->Tag.ToString();

		if (TagName.IsEmpty())
		{
			AssetFails(InAsset, FText::Format(FText::FromString(TEXT("Row {0}: Tag name is empty.")),
			                                  FText::AsNumber(i)));

			TotalResult = EDataValidationResult::Invalid;
		}
	}

	UDataTable* POITable = LoadObject<UDataTable>(nullptr, *POIDataTablePath);
	if (!POITable)
	{
		AssetFails(InAsset, FText::Format(FText::FromString(TEXT("Could not find POI Table at path: {0}")),
		                                  FText::FromString(POIDataTablePath)));

		return EDataValidationResult::Invalid;
	}

	if (POITable->RowStruct != FPOIInfo::StaticStruct())
	{
		AssetFails(InAsset, FText::FromString(TEXT("POI Table row type mismatch. Expected FPOIInfo.")));
		return EDataValidationResult::Invalid;
	}

	TArray<FPOIInfo*> POIRows;
	POITable->GetAllRows<FPOIInfo>(TEXT("SyncValidation"), POIRows);

	for (FPOIInfo* POIRow : POIRows)
	{
		if (POIRow)
		{
			if (POIRow->IsDataValid(InContext) == EDataValidationResult::Invalid)
			{
				TotalResult = EDataValidationResult::Invalid;
			}
		}
	}

	if (TotalResult == EDataValidationResult::Valid)
	{
		AssetPasses(InAsset);
	}

	return TotalResult;
}
