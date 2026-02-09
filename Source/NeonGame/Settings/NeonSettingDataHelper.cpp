#include "NeonSettingDataHelper.h"
#include "NeonGameUserSettings.h"

FNeonSettingDataHelper::FNeonSettingDataHelper(const FString& InSetterOrGetterFuncPath) : CachedDynamicFunctionPath(InSetterOrGetterFuncPath)
{
	CachedWeakGameUserSettings = UNeonGameUserSettings::Get();
}

FString FNeonSettingDataHelper::GetValueAsString() const
{	
	FString OutStringValue;
	PropertyPathHelpers::GetPropertyValueAsString(
		CachedWeakGameUserSettings.Get(),
		CachedDynamicFunctionPath,
		OutStringValue
	);

	return OutStringValue;
}

void FNeonSettingDataHelper::SetValueFromString(const FString& InStringValue)
{
	PropertyPathHelpers::SetPropertyValueFromString(
		CachedWeakGameUserSettings.Get(),
		CachedDynamicFunctionPath,
		InStringValue
	);
}