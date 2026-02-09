#pragma once

#include "CoreMinimal.h"
#include "PropertyPathHelpers.h"
#include "NeonGameUserSettings.h"
#include "NeonSettingDataHelper.generated.h"

/**
 * 这里通过FCachedPropertyPath映射对应函数路径，来实现对UFrontendGameUserSettings中设置项的动态访问。Only in C++
 */
class NEONGAME_API FNeonSettingDataHelper
{
public:
	FNeonSettingDataHelper(const FString& InSetterOrGetterFuncPath);

	FString GetValueAsString() const;
	void SetValueFromString(const FString& InStringValue);

private:
	FCachedPropertyPath CachedDynamicFunctionPath;
	TWeakObjectPtr<UNeonGameUserSettings> CachedWeakGameUserSettings;
};

USTRUCT(BlueprintType)
struct FNeonSettingDataHelperStruct
{
	GENERATED_BODY()
	
	TSharedPtr<FNeonSettingDataHelper> DataDynamicGetter;
	TSharedPtr<FNeonSettingDataHelper> DataDynamicSetter;
};

UCLASS(Meta = (ScriptMixin = "FNeonSettingDataHelperStruct"))
class UDataInteractionScriptMixinLibrary : public UObject
{
	GENERATED_BODY()
	
public:
	UFUNCTION(ScriptCallable)
	static void SetDataDynamicGetter(FNeonSettingDataHelperStruct& InOutStruct, const FString& FuncName)
	{
		InOutStruct.DataDynamicGetter = MakeShared<FNeonSettingDataHelper>(FuncName);
	}
	
	UFUNCTION(ScriptCallable)
	static void SetDataDynamicSetter(FNeonSettingDataHelperStruct& InOutStruct, const FString& FuncName)
	{
		InOutStruct.DataDynamicSetter = MakeShared<FNeonSettingDataHelper>(FuncName);
	}
	
	UFUNCTION(ScriptCallable)
	static void SetValueFromString(FNeonSettingDataHelperStruct& InStruct, const FString& InStringValue)
	{
		if (InStruct.DataDynamicSetter.IsValid())
		{
			InStruct.DataDynamicSetter->SetValueFromString(InStringValue);
		}
	}
	
	UFUNCTION(ScriptCallable)
	static FString GetValueAsString(const FNeonSettingDataHelperStruct& InStruct)
	{
		if (InStruct.DataDynamicGetter.IsValid())
		{
			return InStruct.DataDynamicGetter->GetValueAsString();
		}
		
		return FString();
	}
	
	UFUNCTION(ScriptCallable)
	static bool IsValid(const FNeonSettingDataHelperStruct& InStruct)
	{
		return InStruct.DataDynamicGetter.IsValid() && InStruct.DataDynamicSetter.IsValid();
	}
		
};

