#pragma once

#include "CoreMinimal.h"
#include "EditorValidatorBase.h"
#include "Engine/DataTable.h"
#include "EditorValidator_POIData.generated.h"

UCLASS()
class NEONEDITOR_API UEditorValidator_POIData : public UEditorValidatorBase
{
	GENERATED_BODY()

public:
	UEditorValidator_POIData();

protected:
	virtual bool CanValidateAsset_Implementation(const FAssetData& InAssetData, UObject* InObject, FDataValidationContext& InContext) const override;

	virtual EDataValidationResult ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& InContext) override;

private:
	const FString POIDataTablePath = TEXT("/NeonBaseGame/PCG/ToolsHoudini/DT_AllPOIInfo");
};