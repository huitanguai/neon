#include "NeonCallUFuncFunctionLibrary.h"

#include "UObject/Object.h"
#include "Engine/Console.h"
#include "UObject/TextProperty.h"
#include "Misc/Paths.h"

// 调用无参的UFunction
bool UNeonCallUFuncFunctionLibrary::CallObjectFunction(UObject* TargetObj, const FName& UFuncName)
{
	if (!IsValid(TargetObj))
	{
		UE_LOG(LogTemp, Error, TEXT("[%hs](Obj:???, FuncName:'%s'), object is invalid!"), __FUNCTION__, *UFuncName.ToString());
		return false;
	}

	UFunction* Function = TargetObj->FindFunction(UFuncName);
	if (Function)
	{
		bool FuncSigCheck = true;
		/*参数检查: 函数输入参数数量及类型要完全对应*/
		for (TFieldIterator<FProperty> It(Function); It; ++It)
		{
			if ((It->PropertyFlags & CPF_Parm) == 0)
				continue;

			// 简单起见：禁止目标UFunction有返回值，函数返回值会导致情况变复杂。
			if (It->PropertyFlags & CPF_ReturnParm)
			{
				UE_LOG(LogTemp, Error, TEXT("[%hs](Obj:%s, FuncName:'%s'), Target ufunction cannot have a return value input!"), __FUNCTION__, *(TargetObj->GetName()), *UFuncName.ToString());
				FuncSigCheck = false;
				break;
			}

			UE_LOG(LogTemp, Error, TEXT("[%hs](Obj:%s, FuncName:'%s'), Target ufunction don't need any input parameters!"), __FUNCTION__, *(TargetObj->GetName()), *UFuncName.ToString());
			FuncSigCheck = false;
			break;
		}
		
		if (FuncSigCheck)
		{
			// 调用无参数函数。
			TargetObj->ProcessEvent(Function, nullptr);
		}

		return FuncSigCheck;
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("[%hs](Obj:%s, FuncName:'%s'), Can't find ufunction by name!"), __FUNCTION__, *(TargetObj->GetName()), *UFuncName.ToString());
		return false;
	}
}


#pragma region 单个参数的UFunction
/*
* 测试函数定义宏
bool UNeonCallUFuncFunctionLibrary::CallObjectFunction_TestTemplate(UObject* TargetObj, const FName& UFuncName, const FText& P1)
{ 
	if (!IsValid(TargetObj)) 
	{ 
		UE_LOG(LogTemp, Error, TEXT("[%hs](Obj:???, FuncName:'%s'), object is invalid!"), __FUNCTION__, *UFuncName.ToString()); 
		return false; 
	} 
		
		UFunction* Function = TargetObj->FindFunction(UFuncName); 
		if (Function) 
		{ 
			int32 FunParamIndex = 0; 
			// 参数类型检查. 简单起见，不允许UFunction有返回值。
			for (TFieldIterator<FProperty> It(Function); It; ++It) 
			{ 
				if ((It->PropertyFlags & CPF_Parm) == 0) 
					continue; 
					if (It->PropertyFlags & CPF_ReturnParm) 
					{ 
						UE_LOG(LogTemp, Error, TEXT("[%hs](Obj:%s, FuncName:'%s'), Target ufunction can not return value!"), __FUNCTION__, *(TargetObj->GetName()), *UFuncName.ToString()); 
						return false; 
					} 
						FProperty* PropertyParam = *It; 
						if (FunParamIndex == 0 && CastField<FTextProperty>(PropertyParam) == nullptr) 
						{ 
							UE_LOG(LogTemp, Error, TEXT("[%hs](Obj:%s, FuncName:'%s'), Param(Index:%d) type miss match! Target param type:%s, Supply param property type:%s"), __FUNCTION__, 
								* (TargetObj->GetName()), *UFuncName.ToString(), FunParamIndex, *(PropertyParam->GetCPPType()), *(FTextProperty::StaticClass()->GetName())); 
							return false; 
						} 
							FunParamIndex++; 
			} 
			// 参数数量限制
			const int32 TargetParamCnt = 1; 
			if (FunParamIndex != TargetParamCnt) 
			{ 
				UE_LOG(LogTemp, Error, TEXT("[%hs](Obj:%s, FuncName:'%s'), Param Num miss match! Target param num:%d, Supply param num:%d"), __FUNCTION__, *(TargetObj->GetName()), *UFuncName.ToString(), FunParamIndex, TargetParamCnt); 
				return false; 
			} 
								
			struct FuncParms 
			{ 
				FText P1; 
			}DynParams; 
			DynParams.P1 = P1; 
			TargetObj->ProcessEvent(Function, &DynParams); 
			return true; 
		} 
		else 
		{	
			UE_LOG(LogTemp, Error, TEXT("[%hs](Obj:%s, FuncName:'%s'), Can't find ufunction by name!"), __FUNCTION__, *(TargetObj->GetName()), *UFuncName.ToString()); 
			return false; 
		} 
}
*/

#define __IMPLEMENT_CALLUFUNC_FUNC_ONE_PARAM(p1_cpp_type, p1_property_type) \
bool UNeonCallUFuncFunctionLibrary::CallObjectFunction_##p1_cpp_type(UObject *TargetObj, const FName& UFuncName, const p1_cpp_type & P1) \
{ \
	if (!IsValid(TargetObj)) \
	{ \
		UE_LOG(LogTemp, Error, TEXT("[%hs](Obj:???, FuncName:'%s'), object is invalid!"), __FUNCTION__, *UFuncName.ToString()); \
		return false; \
	} \
	\
	UFunction* Function = TargetObj->FindFunction(UFuncName); \
	if (Function) \
	{ \
		int32 FunParamIndex = 0; \
		/* 参数类型检查. 简单起见，不允许UFunction有返回值。 */ \
		for (TFieldIterator<FProperty> It(Function); It; ++It) \
		{ \
			if ((It->PropertyFlags & CPF_Parm) == 0) \
				continue; \
			if (It->PropertyFlags & CPF_ReturnParm) \
			{ \
				UE_LOG(LogTemp, Error, TEXT("[%hs](Obj:%s, FuncName:'%s'), Target ufunction can not return value!"), __FUNCTION__, *(TargetObj->GetName()), *UFuncName.ToString()); \
				return false; \
			} \
			FProperty* PropertyParam = *It; \
			if (FunParamIndex == 0 && CastField<p1_property_type>(PropertyParam) == nullptr) \
			{ \
				UE_LOG(LogTemp, Error, TEXT("[%hs](Obj:%s, FuncName:'%s'), Param(Index:%d) type miss match! Target param type:%s, Supply param property type:%s"), __FUNCTION__, \
						*(TargetObj->GetName()), *UFuncName.ToString(), FunParamIndex, *(PropertyParam->GetCPPType()), *(p1_property_type::StaticClass()->GetName())); \
				return false; \
			} \
			FunParamIndex++; \
		} \
		/* 参数数量限制*/ \
		const int32 TargetParamCnt = 1; \
		if (FunParamIndex != TargetParamCnt) \
		{ \
			UE_LOG(LogTemp, Error, TEXT("[%hs](Obj:%s, FuncName:'%s'), Param Num miss match! Target param num:%d, Supply param num:%d"), __FUNCTION__, *(TargetObj->GetName()), *UFuncName.ToString(), FunParamIndex, TargetParamCnt); \
			return false; \
		} \
		\
		struct FuncParms \
		{ \
			p1_cpp_type P1; \
		}DynParams; \
		DynParams.P1 = P1; \
		TargetObj->ProcessEvent(Function, &DynParams); \
		return true; \
	} \
	else \
	{	\
		UE_LOG(LogTemp, Error, TEXT("[%hs](Obj:%s, FuncName:'%s'), Can't find ufunction by name!"), __FUNCTION__, *(TargetObj->GetName()), *UFuncName.ToString()); \
		return false; \
	} \
	\
}


__IMPLEMENT_CALLUFUNC_FUNC_ONE_PARAM(bool, FBoolProperty)

__IMPLEMENT_CALLUFUNC_FUNC_ONE_PARAM(uint8, FByteProperty)

__IMPLEMENT_CALLUFUNC_FUNC_ONE_PARAM(int32, FIntProperty)

__IMPLEMENT_CALLUFUNC_FUNC_ONE_PARAM(int64, FInt64Property)

__IMPLEMENT_CALLUFUNC_FUNC_ONE_PARAM(float, FFloatProperty)

__IMPLEMENT_CALLUFUNC_FUNC_ONE_PARAM(double, FDoubleProperty)

__IMPLEMENT_CALLUFUNC_FUNC_ONE_PARAM(FString, FStrProperty)

__IMPLEMENT_CALLUFUNC_FUNC_ONE_PARAM(FName, FNameProperty)

__IMPLEMENT_CALLUFUNC_FUNC_ONE_PARAM(FText, FTextProperty)

#pragma endregion

#pragma region 两个参数的UFunction

#define __IMPLEMENT_CALLUFUNC_FUNC_TWO_PARAMS(p1_cpp_type, p1_property_type, p2_cpp_type, p2_property_type) \
bool UNeonCallUFuncFunctionLibrary::CallObjectFunction_##p1_cpp_type##_##p2_cpp_type(UObject *TargetObj, const FName& UFuncName, const p1_cpp_type & P1, const p2_cpp_type & P2) \
{ \
	if (!IsValid(TargetObj)) \
	{ \
		UE_LOG(LogTemp, Error, TEXT("[%hs](Obj:???, FuncName:'%s'), object is invalid!"), __FUNCTION__, *UFuncName.ToString()); \
		return false; \
	} \
	\
	UFunction* Function = TargetObj->FindFunction(UFuncName); \
	if (Function) \
	{ \
		/* 参数类型检查 */ \
		int32 FunParamIndex = 0; \
		for (TFieldIterator<FProperty> It(Function); It; ++It) \
		{ \
			if ((It->PropertyFlags & CPF_Parm) == 0) \
				continue; \
			if (It->PropertyFlags & CPF_ReturnParm) \
			{ \
				UE_LOG(LogTemp, Error, TEXT("[%hs](Obj:%s, FuncName:'%s'), Target ufunction can not return value!"), __FUNCTION__, *(TargetObj->GetName()), *UFuncName.ToString()); \
				return false; \
			} \
			FProperty* PropertyParam = *It; \
			if (FunParamIndex == 0 && CastField<p1_property_type>(PropertyParam) == nullptr) \
			{ \
				UE_LOG(LogTemp, Error, TEXT("[%hs](Obj:%s, FuncName:'%s'), Param(Index:%d) type miss match! Target param type:%s, Supply param property type:%s"), __FUNCTION__, \
						*(TargetObj->GetName()), *UFuncName.ToString(), FunParamIndex, *(PropertyParam->GetCPPType()), *(p1_property_type::StaticClass()->GetName())); \
				return false; \
			} \
			else if (FunParamIndex == 1 && CastField<p2_property_type>(PropertyParam) == nullptr) \
			{ \
				UE_LOG(LogTemp, Error, TEXT("[%hs](Obj:%s, FuncName:'%s'), Param(Index:%d) type miss match! Target param type:%s, Supply param property type:%s"), __FUNCTION__, \
					* (TargetObj->GetName()), *UFuncName.ToString(), FunParamIndex, *(PropertyParam->GetCPPType()), *(p2_property_type::StaticClass()->GetName())); \
				return false; \
			} \
			FunParamIndex++; \
		} \
		/* 参数数量限制*/ \
		const int32 TargetParamCnt = 2; \
		if (FunParamIndex != TargetParamCnt) \
		{ \
			UE_LOG(LogTemp, Error, TEXT("[%hs](Obj:%s, FuncName:'%s'), ParamNum miss match! Target paramnum:%d, Supply param num:%d"), __FUNCTION__, *(TargetObj->GetName()), *UFuncName.ToString(), FunParamIndex, TargetParamCnt); \
			return false; \
		} \
		\
		struct FuncParms \
		{ \
			p1_cpp_type P1; \
			p2_cpp_type P2; \
		}DynParams; \
		DynParams.P1 = P1; \
		DynParams.P2 = P2; \
		TargetObj->ProcessEvent(Function, &DynParams); \
		return true; \
	} \
	else \
	{	\
		UE_LOG(LogTemp, Error, TEXT("[%hs](Obj:%s, FuncName:'%s'), Can't find ufunction by name!"), __FUNCTION__, *(TargetObj->GetName()), *UFuncName.ToString()); \
		return false; \
	} \
	\
}

__IMPLEMENT_CALLUFUNC_FUNC_TWO_PARAMS(int32, FIntProperty, int32, FIntProperty)

__IMPLEMENT_CALLUFUNC_FUNC_TWO_PARAMS(bool, FBoolProperty, bool, FBoolProperty)

__IMPLEMENT_CALLUFUNC_FUNC_TWO_PARAMS(bool, FBoolProperty, int32, FIntProperty)

__IMPLEMENT_CALLUFUNC_FUNC_TWO_PARAMS(bool, FBoolProperty, FString, FStrProperty)

__IMPLEMENT_CALLUFUNC_FUNC_TWO_PARAMS(int32, FIntProperty, FString, FStrProperty)

__IMPLEMENT_CALLUFUNC_FUNC_TWO_PARAMS(FString, FStrProperty, FString, FStrProperty)

#pragma endregion

#pragma region 三个参数的UFunction

#define __IMPLEMENT_CALLUFUNC_FUNC_THREE_PARAMS(p1_cpp_type, p1_property_type, p2_cpp_type, p2_property_type, p3_cpp_type, p3_property_type) \
bool UNeonCallUFuncFunctionLibrary::CallObjectFunction_##p1_cpp_type##_##p2_cpp_type##_##p3_cpp_type(UObject *TargetObj, const FName& UFuncName, const p1_cpp_type & P1, const p2_cpp_type & P2, const p3_cpp_type & P3) \
{ \
	if (!IsValid(TargetObj)) \
	{ \
		UE_LOG(LogTemp, Error, TEXT("[%hs](Obj:???, FuncName:'%s'), object is invalid!"), __FUNCTION__, *UFuncName.ToString()); \
		return false; \
	} \
	\
	UFunction* Function = TargetObj->FindFunction(UFuncName); \
	if (Function) \
	{ \
		/* 参数类型检查 */ \
		int32 FunParamIndex = 0; \
		for (TFieldIterator<FProperty> It(Function); It; ++It) \
		{ \
			if ((It->PropertyFlags & CPF_Parm) == 0) \
				continue; \
			if (It->PropertyFlags & CPF_ReturnParm) \
			{ \
				UE_LOG(LogTemp, Error, TEXT("[%hs](Obj:%s, FuncName:'%s'), Target ufunction can not return value!"), __FUNCTION__, *(TargetObj->GetName()), *UFuncName.ToString()); \
				return false; \
			} \
			FProperty* PropertyParam = *It; \
			if (FunParamIndex == 0 && CastField<p1_property_type>(PropertyParam) == nullptr) \
			{ \
				UE_LOG(LogTemp, Error, TEXT("[%hs](Obj:%s, FuncName:'%s'), Param(Index:%d) type miss match! Target param type:%s, Supply param property type:%s"), __FUNCTION__, \
						*(TargetObj->GetName()), *UFuncName.ToString(), FunParamIndex, *(PropertyParam->GetCPPType()), *(p1_property_type::StaticClass()->GetName())); \
				return false; \
			} \
			else if (FunParamIndex == 1 && CastField<p2_property_type>(PropertyParam) == nullptr) \
			{ \
				UE_LOG(LogTemp, Error, TEXT("[%hs](Obj:%s, FuncName:'%s'), Param(Index:%d) type miss match! Target param type:%s, Supply param property type:%s"), __FUNCTION__, \
						*(TargetObj->GetName()), *UFuncName.ToString(), FunParamIndex, *(PropertyParam->GetCPPType()), *(p2_property_type::StaticClass()->GetName())); \
				return false; \
			} \
			else if (FunParamIndex == 2 && CastField<p3_property_type>(PropertyParam) == nullptr) \
			{ \
				UE_LOG(LogTemp, Error, TEXT("[%hs](Obj:%s, FuncName:'%s'), Param(Index:%d) type miss match! Target param type:%s, Supply param property type:%s"), __FUNCTION__, \
						*(TargetObj->GetName()), *UFuncName.ToString(), FunParamIndex, *(PropertyParam->GetCPPType()), *(p3_property_type::StaticClass()->GetName())); \
				return false; \
			} \
			FunParamIndex++; \
		} \
		/* 参数数量限制*/ \
		const int32 TargetParamCnt = 3; \
		if (FunParamIndex != TargetParamCnt) \
		{ \
			UE_LOG(LogTemp, Error, TEXT("[%hs](Obj:%s, FuncName:'%s'), ParamNum miss match! Target param num:%d, Supply param num:%d"), __FUNCTION__, *(TargetObj->GetName()), *UFuncName.ToString(), FunParamIndex, TargetParamCnt); \
			return false; \
		} \
		\
		struct FuncParms \
		{ \
			p1_cpp_type P1; \
			p2_cpp_type P2; \
			p3_cpp_type P3; \
		}DynParams; \
		DynParams.P1 = P1; \
		DynParams.P2 = P2; \
		DynParams.P3 = P3; \
		TargetObj->ProcessEvent(Function, &DynParams); \
		return true; \
	} \
	else \
	{	\
		UE_LOG(LogTemp, Error, TEXT("[%hs](Obj:%s, FuncName:'%s'), Can't find ufunction by name!"), __FUNCTION__, *(TargetObj->GetName()), *UFuncName.ToString()); \
		return false; \
	} \
	\
}

__IMPLEMENT_CALLUFUNC_FUNC_THREE_PARAMS(int32, FIntProperty, int32, FIntProperty, int32, FIntProperty)

__IMPLEMENT_CALLUFUNC_FUNC_THREE_PARAMS(bool, FBoolProperty, int32, FIntProperty, FString, FStrProperty)

#pragma endregion

#pragma region 四个参数的UFunction
#define __IMPLEMENT_CALLUFUNC_FUNC_FOUR_PARAMS(p1_cpp_type, p1_property_type, p2_cpp_type, p2_property_type, p3_cpp_type, p3_property_type, p4_cpp_type, p4_property_type) \
bool UNeonCallUFuncFunctionLibrary::CallObjectFunction_##p1_cpp_type##_##p2_cpp_type##_##p3_cpp_type##_##p4_cpp_type(UObject *TargetObj, const FName& UFuncName, const p1_cpp_type & P1, const p2_cpp_type & P2, const p3_cpp_type & P3, const p4_cpp_type & P4) \
{ \
	if (!IsValid(TargetObj)) \
	{ \
		UE_LOG(LogTemp, Error, TEXT("[%hs](Obj:???, FuncName:'%s'), object is invalid!"), __FUNCTION__, *UFuncName.ToString()); \
		return false; \
	} \
	\
	UFunction* Function = TargetObj->FindFunction(UFuncName); \
	if (Function) \
	{ \
		/* 参数类型检查 */ \
		int32 FunParamIndex = 0; \
		for (TFieldIterator<FProperty> It(Function); It; ++It) \
		{ \
			if ((It->PropertyFlags & CPF_Parm) == 0) \
				continue; \
			if (It->PropertyFlags & CPF_ReturnParm) \
			{ \
				UE_LOG(LogTemp, Error, TEXT("[%hs](Obj:%s, FuncName:'%s'), Target ufunction can not return value!"), __FUNCTION__, *(TargetObj->GetName()), *UFuncName.ToString()); \
				return false; \
			} \
			FProperty* PropertyParam = *It; \
			if (FunParamIndex == 0 && CastField<p1_property_type>(PropertyParam) == nullptr) \
			{ \
				UE_LOG(LogTemp, Error, TEXT("[%hs](Obj:%s, FuncName:'%s'), Param(Index:%d) type miss match! Target param type:%s, Supply param property type:%s"), __FUNCTION__, \
						*(TargetObj->GetName()), *UFuncName.ToString(), FunParamIndex, *(PropertyParam->GetCPPType()), *(p1_property_type::StaticClass()->GetName())); \
				return false; \
			} \
			else if (FunParamIndex == 1 && CastField<p2_property_type>(PropertyParam) == nullptr) \
			{ \
				UE_LOG(LogTemp, Error, TEXT("[%hs](Obj:%s, FuncName:'%s'), Param(Index:%d) type miss match! Target param type:%s, Supply param property type:%s"), __FUNCTION__, \
						*(TargetObj->GetName()), *UFuncName.ToString(), FunParamIndex, *(PropertyParam->GetCPPType()), *(p2_property_type::StaticClass()->GetName())); \
				return false; \
			} \
			else if (FunParamIndex == 2 && CastField<p3_property_type>(PropertyParam) == nullptr) \
			{ \
				UE_LOG(LogTemp, Error, TEXT("[%hs](Obj:%s, FuncName:'%s'), Param(Index:%d) type miss match! Target param type:%s, Supply param property type:%s"), __FUNCTION__, \
						*(TargetObj->GetName()), *UFuncName.ToString(), FunParamIndex, *(PropertyParam->GetCPPType()), *(p3_property_type::StaticClass()->GetName())); \
				return false; \
			} \
			else if (FunParamIndex == 3 && CastField<p4_property_type>(PropertyParam) == nullptr) \
			{ \
				UE_LOG(LogTemp, Error, TEXT("[%hs](Obj:%s, FuncName:'%s'), Param(Index:%d) type miss match! Target param type:%s, Supply param property type:%s"), __FUNCTION__, \
						*(TargetObj->GetName()), *UFuncName.ToString(), FunParamIndex, *(PropertyParam->GetCPPType()), *(p4_property_type::StaticClass()->GetName())); \
				return false; \
			} \
			FunParamIndex++; \
		} \
		/* 参数数量限制*/ \
		const int32 TargetParamCnt = 4; \
		if (FunParamIndex != TargetParamCnt) \
		{ \
			UE_LOG(LogTemp, Error, TEXT("[%hs](Obj:%s, FuncName:'%s'), ParamNum miss match! Target param num:%d, Supply param num:%d"), __FUNCTION__, *(TargetObj->GetName()), *UFuncName.ToString(), TargetParamCnt, FunParamIndex); \
			return false; \
		} \
		\
		struct FuncParms \
		{ \
			p1_cpp_type P1; \
			p2_cpp_type P2; \
			p3_cpp_type P3; \
			p4_cpp_type P4; \
		}DynParams; \
		DynParams.P1 = P1; \
		DynParams.P2 = P2; \
		DynParams.P3 = P3; \
		DynParams.P4 = P4; \
		TargetObj->ProcessEvent(Function, &DynParams); \
		return true; \
	} \
	else \
	{	\
		UE_LOG(LogTemp, Error, TEXT("[%hs](Obj:%s, FuncName:'%s'), Can't find ufunction by name!"), __FUNCTION__, *(TargetObj->GetName()), *UFuncName.ToString()); \
		return false; \
	} \
	\
}

__IMPLEMENT_CALLUFUNC_FUNC_FOUR_PARAMS(int32, FIntProperty, int32, FIntProperty, int32, FIntProperty, int32, FIntProperty)

#pragma endregion



