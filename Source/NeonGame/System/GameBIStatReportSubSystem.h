#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Tickable.h"
#include "BaseClasses/ScriptGameInstanceSubsystem.h"
#include "Dom/JsonObject.h"
#include "Engine/TimerHandle.h"
#include "ProtobufMesg/ProtoWrapper/Dedicated/C2SDSLogBIReportMsgObject.h"
#include "GameBIStatReportSubSystem.generated.h"

class ALyraPlayerController;
/** 
 * BI数据类型枚举：用于区分不同的日志流 
 */
UENUM(BlueprintType)
enum class EBIDataType : uint8
{
    BattleDetail     UMETA(DisplayName = "战斗详情"),
    BattleEnd     UMETA(DisplayName = "战斗结束"),
    Max             UMETA(Hidden)
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(
    FOnCollectGameEndBIData, 
    EBIDataType, DataType,        
    int64 ,PlayerUID,      
    UBILogFlowObject*, LogFlow       
);

/**
 * UGameBIStatReportSubSystem
 * 负责全埋点数据的：数据补全 -> 内存缓冲 -> 限流分发
 */
UCLASS(Abstract, Blueprintable)
class UGameBIStatReportSubSystem : public UScriptGameInstanceSubsystem
{
    GENERATED_BODY()

public:

    // --- FTickableGameObject 接口 ---
    virtual bool IsTickable() const override { return !IsTemplate(); }
    virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UGameBIStatReportSubSystem, STATGROUP_Tickables); }


    // /**
    //  * 业务层入口：记录一个BI事件
    //  * @param DataType 数据类型
    //  * @param MsgObject 包含业务字段的对象
    //  * @param bImmediate 是否无视缓冲直接上报
    //  */
    // void RecordEvent(EBIDataType DataType, UC2SDSLogBIReportMsgObject* MsgObject, bool bImmediate = false);

    // UFUNCTION(BlueprintCallable)
    // void BroadCastCollectBIData(EBIDataType DataType,const ALyraPlayerController& PC, UBILogFlowObject& LogFlow);
    //
    UPROPERTY(BlueprintAssignable, Category = "GameBI")
    FOnCollectGameEndBIData OnCollectGameEndBIData;
};