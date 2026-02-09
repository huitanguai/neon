// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Validation/EditorValidator.h"

#include "EditorValidator_Montages.generated.h"

class UAnimMontage;

/**
 * 蒙太奇验证器
 * 验证蒙太奇是否使用了禁止的插槽（如 DefaultSlot）
 */
UCLASS()
class UEditorValidator_Montages : public UEditorValidator
{
	GENERATED_BODY()

public:
	UEditorValidator_Montages();

protected:
	using Super::CanValidateAsset_Implementation;
	virtual bool CanValidateAsset_Implementation(const FAssetData& InAssetData, UObject* InObject, FDataValidationContext& InContext) const override;
	virtual EDataValidationResult ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context) override;

private:
	bool IsMontageUsingForbiddenSlot(UAnimMontage* Montage, FName& OutForbiddenSlot) const;
};
