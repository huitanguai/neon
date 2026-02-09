
#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "Engine/GameInstance.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Internationalization/StringTableRegistry.h"
#include "ObjPropertyAccFunctionLibrary.generated.h"


/**
 * 封装从一个UObject对象上获取一个指定名称的及指定类型的Property的相关接口。
 * 利用反射遍历查询FProperty，需注意性能。
 */
UCLASS(Blueprintable)
class NEONGAME_API UObjPropertyAccFunctionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Neon|ObjFunc")
	static bool GetBoolPropertyValueFromObject(UObject* Obj, const FName &PropertyName, bool& OutValue);

	UFUNCTION(BlueprintCallable, Category = "Neon|ObjFunc")
	static bool GetBytePropertyValueFromObject(UObject* Obj, const FName &PropertyName, uint8& OutValue);
	
	UFUNCTION(BlueprintCallable, Category = "Neon|ObjFunc")
	static bool GetInt32PropertyValueFromObject(UObject* Obj, const FName &PropertyName, int32& OutValue);

	UFUNCTION(BlueprintCallable, Category = "Neon|ObjFunc")
	static bool GetInt64PropertyValueFromObject(UObject* Obj, const FName &PropertyName, int64& OutValue);
	
	UFUNCTION(BlueprintCallable, Category = "Neon|ObjFunc")
	static bool GetDoublePropertyValueFromObject(UObject* Obj, const FName &PropertyName, double& OutValue);

	UFUNCTION(BlueprintCallable, Category = "Neon|ObjFunc")
	static bool GetStringPropertyValueFromObject(UObject* Obj, const FName &PropertyName, FString& OutValue);

	UFUNCTION(BlueprintCallable, Category = "Neon|ObjFunc")
	static bool GetNamePropertyValueFromObject(UObject* Obj, const FName &PropertyName, FName& OutValue);
	
	UFUNCTION(BlueprintCallable, Category = "Neon|ObjFunc")
	static bool SetBoolPropertyValueInObject(UObject* Obj, const FName &PropertyName, const bool InValue);

	UFUNCTION(BlueprintCallable, Category = "Neon|ObjFunc")
	static bool SetBytePropertyValueInObject(UObject* Obj, const FName &PropertyName, const uint8 InValue);

	UFUNCTION(BlueprintCallable, Category = "Neon|ObjFunc")
	static bool SetInt32PropertyValueInObject(UObject* Obj, const FName &PropertyName, const int32 InValue);

	UFUNCTION(BlueprintCallable, Category = "Neon|ObjFunc")
	static bool SetInt64PropertyValueInObject(UObject* Obj, const FName &PropertyName, const int64 InValue);

	UFUNCTION(BlueprintCallable, Category = "Neon|ObjFunc")
	static bool SetDoublePropertyValueInObject(UObject* Obj, const FName &PropertyName, const double InValue);

	UFUNCTION(BlueprintCallable, Category = "Neon|ObjFunc")
	static bool SetStringPropertyValueInObject(UObject* Obj, const FName &PropertyName, const FString& InValue);

	UFUNCTION(BlueprintCallable, Category = "Neon|ObjFunc")
	static bool SetNamePropertyValueInObject(UObject* Obj, const FName &PropertyName, const FName& InValue);
};

