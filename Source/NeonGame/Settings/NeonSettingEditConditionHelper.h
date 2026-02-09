// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "PropertyPathHelpers.h"
#include "UObject/Object.h"
#include "NeonSettingEditConditionHelper.generated.h"

class UNeonGameUserSettings;
/**
 * 
 */
class NEONGAME_API FEditConditionEvaluatorHelper
{
public:
	/**
	 * 构造函数
	 * 
	 * @param InConditionFuncPath 条件判断函数的路径字符串
	 *                            例如: "IsOverallVolumeEnabled"
	 * 
	 * 【路径格式】
	 * - 简单函数: "FunctionName"
	 * - 成员属性: "PropertyName.FunctionName"
	 * - 多级路径: "Property1.Property2.FunctionName"
	 */
	FEditConditionEvaluatorHelper(const FString& InConditionFuncPath);

	/**
	 * 求值条件判断
	 * 
	 * @return true表示条件满足（可编辑），false表示条件不满足（禁用）
	 * 
	 * 【实现说明】
	 * 通过PropertyPathHelpers动态调用GameUserSettings中的bool返回函数
	 * 
	 * 【错误处理】
	 * - 如果函数不存在，返回true（默认可编辑）
	 * - 如果返回类型不是bool，返回true
	 * - 如果GameUserSettings无效，返回true
	 */
	bool EvaluateCondition() const;

	/**
	 * 检查是否有效
	 * 
	 * @return true表示已正确初始化且GameUserSettings有效
	 */
	bool IsValid() const;

	/**
	 * 获取条件函数路径
	 * 
	 * @return 条件函数的路径字符串
	 */
	FString GetConditionFuncPath() const
	{
		return CachedConditionFunctionPath.ToString();
	}

private:
	/** 缓存的条件判断函数路径 */
	FCachedPropertyPath CachedConditionFunctionPath;
	
	/** 缓存的GameUserSettings弱引用 */
	TWeakObjectPtr<UNeonGameUserSettings> CachedWeakGameUserSettings;
};

USTRUCT(BlueprintType)
struct FNeonSettingEditConditionHelperStruct
{
	GENERATED_BODY()
	
/**
	 * 设置条件函数路径
	 * 
	 * @param InConditionFuncPath 条件判断函数的路径字符串
	 *                            例如: "IsOverallVolumeEnabled"
	 */
	void SetConditionFuncPath(const FString& InConditionFuncPath);

	/**
	 * 获取条件函数路径
	 */
	FString GetConditionFuncPath() const
	{
		return ConditionFuncPath;
	}

	/**
	 * 检查条件是否满足
	 * 
	 * @return true表示条件满足，可以编辑；false表示条件不满足，应禁用
	 */
	bool IsConditionMet() const;

	/**
	 * 判断条件描述符是否有效
	 */
	bool IsValid() const
	{
		return !ConditionFuncPath.IsEmpty() && ConditionEvaluator.IsValid();
	}

	/**
	 * 设置禁用原因
	 */
	void SetDisabledReason(const FText& InReason)
	{
		DisabledReason = InReason;
	}

	/**
	 * 获取禁用原因
	 */
	FText GetDisabledReason() const
	{
		return DisabledReason;
	}

	/**
	 * 设置禁用时强制显示的值
	 */
	void SetDisabledForcedValue(const FString& InValue)
	{
		DisabledForcedValue = InValue;
	}

	/**
	 * 获取禁用时强制显示的值
	 */
	FString GetDisabledForcedValue() const
	{
		return DisabledForcedValue;
	}

	/**
	 * 是否有强制显示值
	 */
	bool HasDisabledForcedValue() const
	{
		return !DisabledForcedValue.IsEmpty();
	}
	
	/** 条件函数路径字符串 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Options|EditCondition", meta = (AllowPrivateAccess = "true"))
	FString ConditionFuncPath;

	/** 禁用原因富文本 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Options|EditCondition", meta = (AllowPrivateAccess = "true"))
	FText DisabledReason;

	/** 禁用时强制显示的值 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Options|EditCondition", meta = (AllowPrivateAccess = "true"))
	FString DisabledForcedValue;

	/** 条件求值助手（运行时创建） */
	mutable TSharedPtr<FEditConditionEvaluatorHelper> ConditionEvaluator;
};

UCLASS(Meta = (ScriptMixin = "FNeonSettingEditConditionHelperStruct"))
class UConditionScriptMixinLibrary : public UObject
{
	GENERATED_BODY()
public:

	UFUNCTION(ScriptCallable)
	static void SetConditionFuncPath(FNeonSettingEditConditionHelperStruct& OptionsDataEditConditionDescriptor_DataDriven, const FString& InConditionFuncPath)
	{
		OptionsDataEditConditionDescriptor_DataDriven.ConditionFuncPath = InConditionFuncPath;
	
		// 创建或重新创建条件求值助手
		if (!OptionsDataEditConditionDescriptor_DataDriven.ConditionFuncPath.IsEmpty())
		{
			OptionsDataEditConditionDescriptor_DataDriven.ConditionEvaluator = MakeShared<FEditConditionEvaluatorHelper>(OptionsDataEditConditionDescriptor_DataDriven.ConditionFuncPath);
		}
		else
		{
			OptionsDataEditConditionDescriptor_DataDriven.ConditionFuncPath.Reset();
		}
	}
	
	UFUNCTION(ScriptCallable)
	static FString GetConditionFuncPath(const FNeonSettingEditConditionHelperStruct& OptionsDataEditConditionDescriptor_DataDriven)
	{
		return OptionsDataEditConditionDescriptor_DataDriven.ConditionFuncPath;
	}
	
	UFUNCTION(ScriptCallable)
	static bool IsConditionMet(const FNeonSettingEditConditionHelperStruct& OptionsDataEditConditionDescriptor_DataDriven)
	{
		// 如果没有设置条件路径，默认可编辑
		if (OptionsDataEditConditionDescriptor_DataDriven.ConditionFuncPath.IsEmpty())
		{
			return true;
		}

		// 懒加载：如果助手还未创建，现在创建
		if (!OptionsDataEditConditionDescriptor_DataDriven.ConditionEvaluator.IsValid())
		{
			OptionsDataEditConditionDescriptor_DataDriven.ConditionEvaluator = MakeShared<FEditConditionEvaluatorHelper>(OptionsDataEditConditionDescriptor_DataDriven.ConditionFuncPath);
		}

		// 调用助手进行条件判断
		return OptionsDataEditConditionDescriptor_DataDriven.ConditionEvaluator.IsValid() ? OptionsDataEditConditionDescriptor_DataDriven.ConditionEvaluator->EvaluateCondition() : true;
	}
	
	UFUNCTION(ScriptCallable)
	static bool IsValid(const FNeonSettingEditConditionHelperStruct& OptionsDataEditConditionDescriptor_DataDriven)
	{
		return !OptionsDataEditConditionDescriptor_DataDriven.ConditionFuncPath.IsEmpty() && OptionsDataEditConditionDescriptor_DataDriven.ConditionEvaluator.IsValid();
	}
	
	UFUNCTION(ScriptCallable)
	static bool IsValidEditConditionDescriptor(const FNeonSettingEditConditionHelperStruct& OptionsDataEditConditionDescriptor_DataDriven)
	{
		return !OptionsDataEditConditionDescriptor_DataDriven.ConditionFuncPath.IsEmpty() && OptionsDataEditConditionDescriptor_DataDriven.ConditionEvaluator.IsValid();
	}
	
	UFUNCTION(ScriptCallable)
	static void SetDisabledReason(FNeonSettingEditConditionHelperStruct& OptionsDataEditConditionDescriptor_DataDriven, const FText& InReason)
	{
		OptionsDataEditConditionDescriptor_DataDriven.DisabledReason = InReason;
	}

	UFUNCTION(ScriptCallable)
	static FText GetDisabledReason(const FNeonSettingEditConditionHelperStruct& OptionsDataEditConditionDescriptor_DataDriven)
	{
		return OptionsDataEditConditionDescriptor_DataDriven.DisabledReason;
	}
	
	UFUNCTION(ScriptCallable)
	static void SetDisabledForcedValue(FNeonSettingEditConditionHelperStruct& OptionsDataEditConditionDescriptor_DataDriven, const FString& InValue)
	{
		OptionsDataEditConditionDescriptor_DataDriven.DisabledForcedValue = InValue;
	}
	
	UFUNCTION(ScriptCallable)
	static FString GetDisabledForcedValue(const FNeonSettingEditConditionHelperStruct& OptionsDataEditConditionDescriptor_DataDriven)
	{
		return OptionsDataEditConditionDescriptor_DataDriven.DisabledForcedValue;
	}
	
	UFUNCTION(ScriptCallable)
	static bool HasDisabledForcedValue(const FNeonSettingEditConditionHelperStruct& OptionsDataEditConditionDescriptor_DataDriven)
	{
		return !OptionsDataEditConditionDescriptor_DataDriven.DisabledForcedValue.IsEmpty();
	}
};
