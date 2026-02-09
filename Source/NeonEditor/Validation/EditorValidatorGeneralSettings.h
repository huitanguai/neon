// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "EditorValidatorGeneralSettings.generated.h"

/**
 * EditorValidator_Redirector General Settings for All Validator
 */
UCLASS(Config = EditorValidation, DefaultConfig, meta = (DisplayName= "Editor Validator General Settings"))
class NEONEDITOR_API UEditorValidatorGeneralSettings : public UObject
{
	GENERATED_BODY()
	
public:
	
#pragma region RedirectorValidator
	
	UPROPERTY(Config, EditDefaultsOnly, Category = ValidatorSettings)
	bool bEnableRedirectorValidator = true;
	
#pragma endregion	
};
