// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonSettingEditConditionHelper.h"

#include "NeonGameUserSettings.h"

FEditConditionEvaluatorHelper::FEditConditionEvaluatorHelper(const FString& InConditionFuncPath) : CachedConditionFunctionPath(InConditionFuncPath)
{
	CachedWeakGameUserSettings = UNeonGameUserSettings::Get();
}

bool FEditConditionEvaluatorHelper::EvaluateCondition() const
{
	// 检查GameUserSettings是否有效
	if (!CachedWeakGameUserSettings.IsValid())
	{
		return true; // 默认可编辑
	}

	// 通过PropertyPathHelpers调用条件函数并获取bool结果
	FString OutStringValue;
	const bool bSuccess = PropertyPathHelpers::GetPropertyValueAsString(
		CachedWeakGameUserSettings.Get(),
		CachedConditionFunctionPath,
		OutStringValue
	);

	if (!bSuccess)
	{
		// 函数调用失败，默认可编辑
		return true;
	}

	// 将字符串转换为bool
	// PropertyPathHelpers会将bool值转换为"True"或"False"字符串
	return OutStringValue.Equals(TEXT("True"), ESearchCase::IgnoreCase) ||
		   OutStringValue.Equals(TEXT("1"));
}

bool FEditConditionEvaluatorHelper::IsValid() const
{
	return CachedWeakGameUserSettings.IsValid() && CachedConditionFunctionPath.IsValid();
}

void FNeonSettingEditConditionHelperStruct::SetConditionFuncPath(const FString& InConditionFuncPath)
{
	ConditionFuncPath = InConditionFuncPath;
	
	// 创建或重新创建条件求值助手
	if (!ConditionFuncPath.IsEmpty())
	{
		ConditionEvaluator = MakeShared<FEditConditionEvaluatorHelper>(ConditionFuncPath);
	}
	else
	{
		ConditionEvaluator.Reset();
	}
}

bool FNeonSettingEditConditionHelperStruct::IsConditionMet() const
{
	// 如果没有设置条件路径，默认可编辑
	if (ConditionFuncPath.IsEmpty())
	{
		return true;
	}

	// 懒加载：如果助手还未创建，现在创建
	if (!ConditionEvaluator.IsValid())
	{
		ConditionEvaluator = MakeShared<FEditConditionEvaluatorHelper>(ConditionFuncPath);
	}

	// 调用助手进行条件判断
	return ConditionEvaluator.IsValid() ? ConditionEvaluator->EvaluateCondition() : true;
}




