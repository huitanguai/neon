#pragma once

#include "CoreMinimal.h"
#include "DataRegistryId.h"
#include "GameplayTagContainer.h"
#include "Curves/CurveFloat.h"
#include "Engine/DataTable.h"
#include "TableExported/Common/TableCfgEnumDefine.h"
#include "NeonBeaconData.generated.h"


class UNiagaraSystem;
class ALyraCharacter;
class UNeonShootWeaponInstance;


// 发射载荷类型
UENUM(BlueprintType)
enum class EEmitPayload : uint8
{
    None        UMETA(DisplayName = "默认"),
    Nuke        UMETA(DisplayName = "核弹"),
    ElecTower   UMETA(DisplayName = "广域电网"),
    TrainLaser  UMETA(DisplayName = "列车激光"),
    AutoHoming  UMETA(DisplayName = "自动索敌"),
    HellFire    UMETA(DisplayName = "地狱火")
};


UENUM(BlueprintType)
enum class ENeonMissileStage : uint8
{
	None = 0        UMETA(DisplayName = "空闲"),
	Ready = 1       UMETA(DisplayName = "就绪"),
	Launch = 2      UMETA(DisplayName = "发射"),
	Ascend = 3      UMETA(DisplayName = "起飞"),
	Cruise = 4      UMETA(DisplayName = "巡航"),
	ToDive = 5      UMETA(DisplayName = "转向"),
	Descend = 6     UMETA(DisplayName = "降落"),
	ToComplete = 7  UMETA(DisplayName = "反推"),
	Complete = 8    UMETA(DisplayName = "完成"),
	Recycle = 9     UMETA(DisplayName = "回收")
};


// 大招充能器使用状态
UENUM(BlueprintType)
enum class EUltiChargerUsingState : uint8
{
	None = 0   UMETA(DisplayName = "默认"),
	Start = 1  UMETA(DisplayName = "开始"),
	Pause = 2  UMETA(DisplayName = "终止"),
	End = 3    UMETA(DisplayName = "结束"),
};


USTRUCT(BlueprintType)
struct FNeonSkillTraceConfig
{
	GENERATED_BODY()

public:
	/** 是否过滤 Pawn 类型目标 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bFilterPawn = false;

	/** 是否启用地面检查（倾斜角、建筑检查等） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bGroundCheck = false;

	/** 地面倾斜角度限制（单位：度） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float GroundInclination = 45.0f;

	/** 最大射程限制（米） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float MaxRange = 5000.0f;

	/** 启用备用射线逻辑（主射线不合法时自动回退） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = FallBack)
	bool bEnableFallbackTrace = false;

	/** 备用逻辑：垂直射线的起点高度（相对水平终点） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = FallBack)
	float FallbackVerticalOffset = 50.0f;

	/** 备用逻辑：垂直射线的最大下探距离（相对水平终点）*/
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = FallBack)
	float FallbackVerticalRange = 5000.0f;
};

// 信标配置表
USTRUCT(BlueprintType)
struct NEONGAME_API FBeaconConfig : public FTableRowBase
{
    GENERATED_BODY()

	// 技能ID
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config")
	FDataRegistryId UltimateSkillID;
	
	/** 发射载荷类型 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Emit|Event")
	EEmitPayload PayloadType = EEmitPayload::None;

    /** 触发发射事件的信标数量阈值 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Beacon")
    int32 TriggerCount = 1;

    /** MaxRange 选点最大半径 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Beacon")
    float MaxRange = 0.0f;

	// 命中点过滤Pawn类型
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Detect")
	bool bFilterPawn = false;

    // 命中点地形检测
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Detect")
	bool bGroundCheck = false;
	
	/** 信标选点仅命中地板 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Detect")
	bool bOnlyHitGround = false;

    // 地面倾角
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Detect")
    float GroundInclination = 45.0f;

	/** 是否显示预警标识 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Warning")
	bool bShowWarningSign = false;
    
    /** 爆炸范围, 即预警光波最大半径*/
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Warning")
    float MaxWarningRadius = 1500.0f;
    
    /** 预警光波扩散速率 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Warning")
    float WaveDiffusionRate = 1500.0f;
	
	/** 是否显示预警倒计时 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Warning")
	bool bShowWarningCountDown = true;

	/** 预警倒计时 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Warning")
	float CountDownDuration = 0.0f;

    /** 预警光波扩散曲线 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Warning")
    TObjectPtr<UCurveFloat> WaveDiffusionCurve;

    UPROPERTY(EditAnywhere)
    FString DevComment;

public:
	static FNeonSkillTraceConfig ConvertBeaconConfig(const FBeaconConfig& InBeacon)
	{
		
		FNeonSkillTraceConfig Out;
		Out.bFilterPawn       = InBeacon.bFilterPawn;
		Out.bGroundCheck      = InBeacon.bGroundCheck;
		Out.GroundInclination = InBeacon.GroundInclination;
		Out.MaxRange          = InBeacon.MaxRange;
		return Out;
	}
};

// 触发发射事件结构体
USTRUCT(BlueprintType)
struct NEONGAME_API FTrigEmitEventData
{
    GENERATED_BODY()

    FTrigEmitEventData() 
        : PayloadType(EEmitPayload::None)
    {
    }

    FTrigEmitEventData(EEmitPayload InPayloadType, const TArray<FVector>& InDropPoints)
        : PayloadType(InPayloadType), DropPoints(InDropPoints)
    {
    }

    /** 载荷类型 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    EEmitPayload PayloadType = EEmitPayload::None;

    /** 落点位置 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    TArray<FVector> DropPoints;

    /** 触发者 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    TObjectPtr<ALyraCharacter> CauseCharacter;

    /** 触发武器 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    TObjectPtr<UNeonShootWeaponInstance> DamageCauser;

    /** 发射该导弹的玩家的UID */
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    int64 PlayerUID;
};

// 技能标记事件, 用于生成预瞄特效
USTRUCT(BlueprintType)
struct NEONGAME_API FNeonSkillMarkerEventData
{
	GENERATED_BODY()

    FNeonSkillMarkerEventData()
		: PayloadType(EEmitPayload::None)
	{
	}

	/** 载荷类型 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EEmitPayload PayloadType = EEmitPayload::None;

	/** 标记位置 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector MarkerPoint = FVector::ZeroVector;

	/** 触发者 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<APawn> Instigator;
};

/** 导弹实例起飞事件 */
USTRUCT(BlueprintType)
struct NEONGAME_API FMissileLaunchEvent
{
	GENERATED_BODY()
    
    FMissileLaunchEvent()
        : MissileType(EEmitPayload::None)
    {
    }

    FMissileLaunchEvent(TObjectPtr<AActor> InMissilePtr, EEmitPayload InMissileType, ENeonMissileStage InMissileStage)
    {
        MissilePtr = InMissilePtr;
        MissileType = InMissileType;
        MissileStage = InMissileStage;
    }

    /** 导弹实例指针 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    TObjectPtr<AActor> MissilePtr;

    /** 导弹载荷类型 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    EEmitPayload MissileType;

	/** 导弹飞行阶段 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
    ENeonMissileStage MissileStage;

    /** 导弹索引 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    int32 MissileIndex = INDEX_NONE;

    /** 导弹所属的PlayerUID */
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    int64 PlayerUID = INDEX_NONE;

	/** 导弹生成位置 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector SpawnLocation = FVector::ZeroVector;

	/** 导弹目标生成位置 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector HomingLocation = FVector::ZeroVector;
	
	/** 车厢指针，用于获取相机表现配置，临时！！！ */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<AActor> CarriageInstance;
	
	/** 是否为最后一枚导弹 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bIsLastOne = false;
};

/** 大招充能器使用事件 */
USTRUCT(BlueprintType)
struct NEONGAME_API FUltiChargerUsingEvent
{
    GENERATED_BODY()

    // 物品品阶
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    EItemQuality Quality;

    // 使用状态
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    EUltiChargerUsingState UsingState;

    // 持续时间
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float DurationTime = 0.0f;
};

/** 技能预警标识事件, 用于生成预警游标箭头 */
USTRUCT(BlueprintType)
struct NEONGAME_API FSkillWarningSignEvent
{
	GENERATED_BODY()

	/** 载荷类型 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EEmitPayload PayloadType = EEmitPayload::None;

	// 预警标识位置, 通过位置来唯一标记
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector SignPoint = FVector::ZeroVector;

    // 最大爆炸范围
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float MaxWaveRadius = 1000.0f;

	// 启用预警标识
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bEnableSign = false;
};