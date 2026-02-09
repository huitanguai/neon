// Copyright 2025-2026 xc . All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "ChooserTestTypes.generated.h"

/**
 * CHT绑定测试用结构体
 * 用于测试CHT绑定验证功能
 * 可以随时修改成员变量名称和类型来触发绑定丢失
 */
USTRUCT(BlueprintType)
struct NEONEDITOR_API FChooserTestStruct
{
	GENERATED_BODY()

	// 测试用Bool值 - 可以改名为 bTestFlag2 来测试绑定丢失
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Test")
	bool bTestFlag = false;

	// 测试用Float值 - 可以改名为 TestValue2 或改类型为 int32
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Test")
	float TestValue = 0.0f;

	// 测试用GameplayTag - 可以改名为 TestTags2
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Test")
	FGameplayTagContainer TestTags11;

	// 测试用枚举 - 可以改名或改类型
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Test")
	uint8 TestEnum = 0;

	// 测试用对象引用 - 可以改名或改类型
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Test")
	TSoftObjectPtr<UObject> TestObject;

	// 测试用字符串 - 可以改名为 TestName2
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Test")
	FString TestString;

	// 测试用向量 - 可以改类型为 FVector2D
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Test")
	FVector TestVector;
};

/**
 * 用于测试的嵌套结构体
 */
USTRUCT(BlueprintType)
struct NEONEDITOR_API FChooserNestedTestStruct
{
	GENERATED_BODY()

	// 内嵌的测试结构体 - 可以改名测试嵌套绑定
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Test")
	FChooserTestStruct InnerStruct;

	// 额外的测试值
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Test")
	int32 ExtraValue = 0;
};

/**
 * 测试用的上下文类
 * 可以作为CHT的Context Object使用
 */
UCLASS(BlueprintType, Blueprintable)
class NEONEDITOR_API UChooserTestContext : public UObject
{
	GENERATED_BODY()

public:
	// 主测试结构体
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Test Data")
	FChooserTestStruct TestData;

	// 嵌套测试结构体
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Test Data")
	FChooserNestedTestStruct NestedData;

	// 简单属性测试
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Simple")
	bool bSimpleBool = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Simple")
	float SimpleFloat = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Simple")
	FGameplayTagContainer SimpleTags;

	// 函数测试 - CHT也可以绑定到函数
	UFUNCTION(BlueprintCallable, Category = "Test")
	bool GetTestBool() const { return bSimpleBool; }

	UFUNCTION(BlueprintCallable, Category = "Test")
	float GetTestFloat() const { return SimpleFloat; }
};

/**
 * 测试用的DataAsset
 * 可以保存测试配置
 */
UCLASS(BlueprintType)
class NEONEDITOR_API UChooserTestDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Test")
	FChooserTestStruct TestStruct;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Test")
	TArray<FChooserTestStruct> TestArray;
};