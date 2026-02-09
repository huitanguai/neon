//任务目标数据
struct FTaskTargetConfig
{

    //目标描述
	UPROPERTY()
	FText TargetDesc;

    //目标参数
    UPROPERTY()
    FSTTargetParam TargetParam;

    //【任务交互】任务特殊处理事件
	UPROPERTY()
	FString DoneEvent;


    //招怪器步骤  防禦 收集任务有效
    UPROPERTY()
    TArray<FTaskDefAIFlowStep> TaskDefAIFlowList;

	//触发入侵事件
	UPROPERTY()
	TSoftObjectPtr<UNeonAIDeliverySpawner_InvasionEventV2> DeliverySpawner;

}

struct FTaskTargetInfo
{
    // 类型
	UPROPERTY()
	ETaskTargetTypeEnum TargetType;

    // 类型
	UPROPERTY()
    int32 ID;

}

struct FSTTargetParam
{
	/*【杀怪】 怪物ID
    【到达目标位置】 目标ID 
    【任务交互】 交互设备ID
    【防守】 秒数*/
	UPROPERTY()
	int32 IntParam1;

    /*【杀怪】 
    【到达目标位置】 
    【任务交互】 招怪器ID
    【防守】 招怪器ID*/
    UPROPERTY()
	int32 IntParam2;

    /*【杀怪】 
    【到达目标位置】 
    【任务交互】 收集物品ID
    【防守】 光圈点*/
    UPROPERTY()
	int32 IntParam3;



};



//非配置，动态数据，仅StateTree使用）
struct FTaskTargetParam
{
    /*【杀怪】 杀怪数量
    【到达目标位置】 次数
    【任务交互】 次数
    【防守】 次数*/
    int32 IntParam1;

    
    int32 IntParam2;


    int32 IntParam3;
}