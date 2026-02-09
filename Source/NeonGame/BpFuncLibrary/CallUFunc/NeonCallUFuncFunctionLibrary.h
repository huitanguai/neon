
#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "Engine/GameInstance.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Internationalization/StringTableRegistry.h"
#include "NeonCallUFuncFunctionLibrary.generated.h"


/**
 * 【通用】调用UObject的任意一个UFunction
 */
UCLASS(Blueprintable)
class NEONGAME_API UNeonCallUFuncFunctionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
#pragma region 无参数的UFunction
	UFUNCTION(BlueprintCallable)
	static bool CallObjectFunction(UObject* TargetObj, const FName& UFuncName);
#pragma endregion

#pragma region 单个参数的UFunction
	//UFUNCTION(BlueprintCallable)
	//static bool CallObjectFunction_TestTemplate(UObject *TargetObj, const FName& UFuncName, const FText & P1);  // 测试函数定义宏
	
	UFUNCTION(BlueprintCallable)
	static bool CallObjectFunction_bool(UObject* TargetObj, const FName& UFuncName, const bool& P1);

	UFUNCTION(BlueprintCallable)
	static bool CallObjectFunction_uint8(UObject* TargetObj, const FName& UFuncName, const uint8& P1);

	UFUNCTION(BlueprintCallable)
	static bool CallObjectFunction_int32(UObject* TargetObj, const FName& UFuncName, const int32& P1);

	UFUNCTION(BlueprintCallable)
	static bool CallObjectFunction_int64(UObject* TargetObj, const FName& UFuncName, const int64& P1);

	UFUNCTION(BlueprintCallable)
	static bool CallObjectFunction_float(UObject* TargetObj, const FName& UFuncName, const float& P1);

	UFUNCTION(BlueprintCallable)
	static bool CallObjectFunction_double(UObject* TargetObj, const FName& UFuncName, const double& P1);

	UFUNCTION(BlueprintCallable)
	static bool CallObjectFunction_FString(UObject* TargetObj, const FName& UFuncName, const FString& P1);

	UFUNCTION(BlueprintCallable)
	static bool CallObjectFunction_FName(UObject* TargetObj, const FName& UFuncName, const FName& P1);

	UFUNCTION(BlueprintCallable)
	static bool CallObjectFunction_FText(UObject* TargetObj, const FName& UFuncName, const FText& P1);

	

#pragma endregion

#pragma region 两个参数的UFunction，为单参数类型的任意两两组合
	UFUNCTION(BlueprintCallable)
	static bool CallObjectFunction_int32_int32(UObject* TargetObj, const FName& UFuncName, const int32 & P1, const int32 & P2);

	UFUNCTION(BlueprintCallable)
	static bool CallObjectFunction_bool_bool(UObject* TargetObj, const FName& UFuncName, const bool& P1, const bool& P2);

	UFUNCTION(BlueprintCallable)
	static bool CallObjectFunction_bool_int32(UObject* TargetObj, const FName& UFuncName, const bool& P1, const int32& P2);

	UFUNCTION(BlueprintCallable)
	static bool CallObjectFunction_bool_FString(UObject* TargetObj, const FName& UFuncName, const bool& P1, const FString& P2);

	UFUNCTION(BlueprintCallable)
	static bool CallObjectFunction_int32_FString(UObject* TargetObj, const FName& UFuncName, const int32& P1, const FString& P2);

	UFUNCTION(BlueprintCallable)
	static bool CallObjectFunction_FString_FString(UObject* TargetObj, const FName& UFuncName, const FString& P1, const FString& P2);

	// todo: 按需补充BpFunc，cpp中可借助宏__IMPLEMENT_CALLUFUNC_FUNC_TWO_PARAMS做快速实现。

#pragma endregion

#pragma region 三个参数的UFunction，为单参数类型的任意组合
	UFUNCTION(BlueprintCallable)
	static bool CallObjectFunction_int32_int32_int32(UObject* TargetObj, const FName& UFuncName, const int32& P1, const int32& P2, const int32 &P3);

	UFUNCTION(BlueprintCallable)
	static bool CallObjectFunction_bool_int32_FString(UObject* TargetObj, const FName& UFuncName, const bool& P1, const int32& P2, const FString& P3);

	// todo: 按需补充BpFunc，cpp中可借助宏__IMPLEMENT_CALLUFUNC_FUNC_THREE_PARAMS做快速实现。

#pragma endregion

#pragma region 四个参数的UFunction，为单参数类型的任意组合
	UFUNCTION(BlueprintCallable)
	static bool CallObjectFunction_int32_int32_int32_int32(UObject* TargetObj, const FName& UFuncName, const int32& P1, const int32& P2, const int32& P3, const int32 & P4);

	// todo: 按需补充BpFunc，cpp中可借助宏__IMPLEMENT_CALLUFUNC_FUNC_FOUR_PARAMS做快速实现。

#pragma endregion




	
};

