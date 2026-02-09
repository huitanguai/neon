#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Player/LyraCheatManager.h"
#include "Task/TaskStateTreeType.h"
#include "StructUtils/InstancedStruct.h"
#include "TaskStateTreeCondition.generated.h"

USTRUCT(BlueprintType, meta = (Hidden))
struct FTaskStateTreeConditionBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere)
	bool bInvert = false;

	virtual ~FTaskStateTreeConditionBase()
	{
	}

	bool GetResult() const;

protected:
	virtual bool OnEvaluate() const;
};

USTRUCT(BlueprintType, DisplayName = "条件过滤-Enum")
struct FTaskStateTreeCondition_Enum : public FTaskStateTreeConditionBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere)
	TObjectPtr<UEnum> EnumType = StaticEnum<ETaskItemState>();

	UPROPERTY(EditAnywhere, Category = "Input", meta=(AllowAnyBinding))
	int64 LeftValue = 0;

	UPROPERTY(EditAnywhere)
	int64 RightValue = 0;

protected:
	virtual bool OnEvaluate() const override;
};

USTRUCT(BlueprintType, DisplayName = "条件过滤-Int32")
struct FTaskStateTreeCondition_Int32 : public FTaskStateTreeConditionBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere)
	int32 LeftValue = 0;

	UPROPERTY(EditAnywhere)
	int32 RightValue = 0;

	UPROPERTY(EditAnywhere, Category = "Parameter", DisplayName = "比较操作符")
	EGenericAICheck Operator = EGenericAICheck::Equal;

protected:
	virtual bool OnEvaluate() const override;
};

USTRUCT(BlueprintType, DisplayName = "条件过滤-Double")
struct FTaskStateTreeCondition_Double : public FTaskStateTreeConditionBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere)
	double LeftValue = 0;

	UPROPERTY(EditAnywhere)
	double RightValue = 0;

	UPROPERTY(EditAnywhere, Category = "Parameter", DisplayName = "比较操作符")
	EGenericAICheck Operator = EGenericAICheck::Equal;

protected:
	virtual bool OnEvaluate() const override;
};

UCLASS(Blueprintable)
class NEONGAME_API UTaskBlueprintFunctionLibrary_ST : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

	/** 测试单个 InstancedStruct 条件 */
	UFUNCTION(BlueprintCallable, Category = "StateTree")
	static bool TestCondition(const FInstancedStruct& InCondition)
	{
		// 1. 检查数据有效性
		if (!InCondition.IsValid())
		{
			return true; // 或者根据逻辑返回 false
		}

		// 2. 关键点：通过 Get<T>() 提取基类引用
		// 虽然结构体没有真正的虚函数多态，但 InstancedStruct 会正确处理内存对齐
		// 如果你的子结构体继承自 Base，这里可以安全转换
		const FTaskStateTreeConditionBase& BaseData = InCondition.Get<FTaskStateTreeConditionBase>();

		return BaseData.GetResult();
	}

	/** 测试所有条件 (AND 逻辑) */
	UFUNCTION(BlueprintCallable, Category = "StateTree")
	static bool TestAllConditions(const TArray<FInstancedStruct>& InConditions)
	{
		for (const FInstancedStruct& It : InConditions)
		{
			if (!TestCondition(It))
			{
				return false;
			}
		}
		return true;
	}

	/** 测试任一条件 (OR 逻辑) */
	UFUNCTION(BlueprintCallable, Category = "StateTree")
	static bool TestAnyConditions(const TArray<FInstancedStruct>& InConditions)
	{
		for (const FInstancedStruct& It : InConditions)
		{
			if (TestCondition(It))
			{
				return true;
			}
		}
		return false;
	}
};
