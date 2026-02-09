#pragma once

#include "CoreMinimal.h"
#include "NeonInteractorInterface.h"
#include "NeonInteractionTypes.generated.h"


// 物品查询方式
UENUM(BlueprintType)
enum class ENeonInteractionQueryType : uint8
{
	EProject2XY 	UMETA(DisplayName="投影到XY平面"),
};


// 交互目标点类型
UENUM(BlueprintType)
enum class ENeonInteractionTargetType : uint8
{
	ActorLocation		UMETA(DisplayName="基于Actor中心位置偏移"),
	SkeletalMeshSocket  UMETA(DisplayName="基于SKM Socket偏移")
};


// 交互物查询参数
USTRUCT(BlueprintType)
struct FNeonInteractorQueryParams
{
	GENERATED_BODY()
	
	// 查询位置中心点
	UPROPERTY(BlueprintReadWrite)
	FVector QueryLocation = FVector::Zero();

	// 朝向
	UPROPERTY(BlueprintReadWrite)
	FVector QueryDirection = FVector::Zero();

	// 最短距离
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float QueryExtent = 10.0f;

	// 查询时间间隔
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float QueryInternal = 0.5f;
	
	// 碰撞目标检测 起点
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FVector> CollisionTestStartLocations;

	// 交互接口类
	TSharedPtr<TScriptInterface<INeonInteractorInterface>> NeonInteractorInterface;

	// 查询PC, 当交互物要求在屏幕范围内时使用
	UPROPERTY(Transient)
	TObjectPtr<APlayerController> QueryController = nullptr;
};


// 交互物件基本配置
USTRUCT(BlueprintType)
struct FNeonInteractionConfig
{
	GENERATED_BODY()

	// 构造参数
	FNeonInteractionConfig()
	{
		bEnableInteraction = true;
		QueryType = ENeonInteractionQueryType::EProject2XY;
		bNeedOnScreen = false;
		
		ScreenRegion.Min = FVector2D(0.25, 0.25);
		ScreenRegion.Max = FVector2D(0.75, 0.75);
	}

	// 交互开关，WorldActor使用ChildActor嵌套，子Actor需要关闭
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bEnableInteraction;
	
	// 物品查询方式
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	ENeonInteractionQueryType QueryType;

	// 交互优先级0-255，数字越大，优先级越高
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	uint8 Priority = 0;
	
	// 交互距离下限
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float MinRadius = 10;

	// 交互距离上限
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float MaxRadius = 150.0f;

	// 盒体检测尺寸Extend
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector BoxExtend = FVector::Zero();

	// 最大角度, Angle<=0 忽略角度限制
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Angle = -1.0f;
	
	// 进行碰撞检测，只有没有碰撞的才会触发
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bRequireLineTrace = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bNeedOnScreen = false;
	
	// 屏幕范围区间,以屏幕中心为原点
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FBox2D ScreenRegion;

	// 视锥限制距离
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float LimitSightConeDistance = 300.f;
	
	/** 是否在屏幕范围内 */
	bool InScreenRegion(const FVector& WorldPosition, APlayerController* PlayerController) const;
};


// 交互目标点配置
USTRUCT(BlueprintType)
struct FInteractionTargetConfig
{
	GENERATED_BODY()

	// 交互目标点类型
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	ENeonInteractionTargetType TargetType = ENeonInteractionTargetType::ActorLocation;

	// 骨骼插槽
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(EditConditionHides, EditCondition="TargetType==ENeonInteractionTargetType::SkeletalMeshSocket"))
	FName SocketName = FName("None");
	
	// 位置偏置
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector LocationOffset = FVector::Zero();
};


// 交互行为类型枚举
UENUM(BlueprintType)
enum class ENeonInteractionBehaviorType : uint8 //设置uint8类型  
{
    E_Acquire UMETA(DisplayName = "独占"),
    E_Greet   UMETA(DisplayName = "招呼"),
};

USTRUCT(BlueprintType)
struct FNeonInteractorInfo
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
    TObjectPtr<UNeonInteractionComponent> InteractionComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
    int OccupySlotIndex = -1;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
    int OccupyInteractionId = -1;
};

USTRUCT(BlueprintType)
struct FNeonInteractionSlotInfo
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
    TScriptInterface<INeonInteractorInterface> Occupy;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<UNeonInteractionComponent> InteractionComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	int SlotIndex;
};

USTRUCT(BlueprintType)
struct FNeonInteractionInfo
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
    TMap<int, FNeonInteractionSlotInfo> SlotInfoMap;
};