// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Materials/MaterialInstance.h"
#include "Curves/CurveFloat.h"
#include "Engine/DataTable.h"
#include "PostProcessMaterialsData.generated.h"

#pragma region 信息相关
UENUM(BlueprintType)
enum class EWeightMode : uint8
{
	Standard UMETA(DisplayName = "标准设置"),
	Curve UMETA(DisplayName = "曲线设置"),
	Dynamic UMETA(DisplayName = "动态设置")
};
#pragma endregion


UENUM(BlueprintType)
enum class EParameterType : uint8
{
	Float,
	Scaler,
	Bool,
	Vector,
	Color,
	Texture,
};

UENUM(BlueprintType)
enum class EUpdateFreq : uint8
{
	PerFrame UMETA(DisplayName = "每帧"),
	PerSecond UMETA(DispalyName = "每秒"),
	OnEvent UMETA(DisplayName = "事件"),
	Once UMETA(DisplayName = "单次"),
	CustomInterval UMETA(DisplayName = "自定义间隔")
};

USTRUCT(BlueprintType)
struct NEONGAME_API FDynamicParamLUT
{
	GENERATED_USTRUCT_BODY()
	
public:
	/** 参数名 */
	UPROPERTY(EditAnywhere)
	FString ParameterName;
	/** 参数类型 */
	UPROPERTY(EditAnywhere)
	EParameterType ParameterType;
	/** 更新频率 */
	UPROPERTY(EditAnywhere)
	EUpdateFreq UpdateFrequency;
	/** 数值来源(在功能中赋值) */
	UPROPERTY(EditAnywhere)
	TObjectPtr<UObject> Source;
	
};

USTRUCT(BlueprintType)
struct NEONGAME_API FPostProcessMaterialsData : public FTableRowBase
{
	GENERATED_USTRUCT_BODY()
public:
	/** 后处理材质 */
	UPROPERTY(EditAnywhere, Category = "Info")
	TObjectPtr<UMaterialInstance> Material;
	/**可否重复 */
	UPROPERTY(EditAnywhere, Category = "Info")
	bool bRepeatable = false;
	/** 可否中断 */
	UPROPERTY(EditAnywhere, Category = "Info")
	bool bInterruptible = true;
	/** 模式 */
	UPROPERTY(EditAnywhere, Category = "Rules")
	EWeightMode WeightMode = EWeightMode::Standard;
	/** 权重 */
	UPROPERTY(EditAnywhere, Category = "Rules", meta = (ToolTip = "X:开始权重\nY:持续权重\nZ:结束权重",
														ClampMin = 0.0, ClampMax = 1.0))
	FVector3f Weights = FVector3f(0.0f, 1.0f, 0.0f);
	/**时间 */
	UPROPERTY(EditAnywhere, Category = "Rules", meta = (ToolTip = "X:淡入时间\nY:持续时间\nZ:淡出时间"))
	FVector3f Times = FVector3f(0.0f, 1.0f, 0.0f);
	/** 曲线 */
	UPROPERTY(EditAnywhere, Category = "Rules", meta = (ToolTip = "X:时间\nY:权重\n动态模式下,曲线设置ProgressValue的值",
														EditCondition = "WeightMode != EWeightMode::Standard",
														EditConditionHides = true))
	FRuntimeFloatCurve Curve;
	/** 动态参数参照表 */
	UPROPERTY(EditAnywhere, Category = "Rules", meta = (EditCondition = "WeightMode == EWeightMode::Dynamic",
														EditConditionHides = true))
	TArray<FDynamicParamLUT> DynamicChangeValues;
};

USTRUCT(BlueprintType)
struct NEONGAME_API FPostProcessMissionInfo : public FPostProcessMaterialsData
{
	GENERATED_USTRUCT_BODY()

public:
	/** 优先级 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	int32 Priority = 1;

public:
	FPostProcessMissionInfo() {};
	FPostProcessMissionInfo(const FPostProcessMaterialsData& Data, int32 Priority);
	static FPostProcessMissionInfo GenerateMissionInfo(UDataTable* DataTable, FName RowName);
};