enum ETaskTypeEnum
{
	//主线
	MainLine,
	//分支
	Branch,
	//日常
	Daily,
};

enum EPreTaskRelationEnum
{
	//串联前置
	SeriesPre,
	//并联AND前置
	InparalelAND,
	//并联OR前置
	InparalelOR,
};

enum ENextTaskRelationEnum
{
	//串联后置
	SeriesNext,
	//并联后置
	InparalelNext,
};

enum ETaskAwardType
{
	//每人
	Personal,
	//共享
	Share,
};

struct FTaskItem
{
	//物品id
	UPROPERTY()
	int32 ItemId;
	//物品数量
	UPROPERTY()
	int32 ItemNum;

	UPROPERTY()
	FVector Location = FVector(0,0,-10);

	UPROPERTY()
	FRotator Rotation = FRotator(90,0,0);

	UPROPERTY()
	FVector Scale3D = FVector(2,2,2);


};

struct FTaskItemBucket
{
	// 道具桶ID
	UPROPERTY()
	int32 ActorId;
	//道具列表
	UPROPERTY()
	TArray<FTaskItem> ItemList;
};

enum ETaskTargetTypeEnum
{
	//杀怪
	Monster,
	//到达actor位置
	LocationActor,
	//任务交互
	Interaction,
	//防守
	Defense,
	//自定义蓝图
	Customblue,
};

struct FTargetParam
{
	// 类型
	UPROPERTY()
	ETaskTargetTypeEnum TargetType;

	/*参数【杀怪】 0 怪物ID， 1 杀怪数量
	【到达目标位置】 0 目标ID ，1 次数
	【任务交互】 0 交互设备ID ，1 次数 ，  2 招怪器ID(收集任务生效)  ，  3 收集物品ID(收集任务生效) 
	【防守】 0 秒数  ，1 次数 ，2 招怪器ID , 3 光圈点 */
	UPROPERTY()
	TArray<int32> IntParamList;
	//字符串参数 未使用
	UPROPERTY()
	TArray<FString> StrParamList;
	//【任务交互】完成事件
	UPROPERTY()
	FString DoneEvent;
	//目标描述
	UPROPERTY()
	FText TargetDesc;

	//招怪器步骤  防禦 收集任务有效
    UPROPERTY()
    TArray<FTaskDefAIFlowStep> TaskDefAIFlowList;

	//触发入侵事件
	UPROPERTY()
	TSoftObjectPtr<UNeonAIDeliverySpawner_InvasionEventV2> DeliverySpawner;

	//任务节点结束 招怪开启
    UPROPERTY()
    int32 AIMonsterId = 0;

	//任务节点结束 容器物品激活
	UPROPERTY()
	int32 PickItemId = 0;

};

struct FPickItemData
{
	int32 PickItemId = 0;
}

// 任务结构
struct FTaskDesc
{
	//任务ID
	UPROPERTY(Category = "base")
	int32 TaskID = 0;

	//任务类型
	UPROPERTY(Category = "base")
	ETaskTypeEnum TaskType;

	//任务名字
	UPROPERTY(Category = "base")
	FText TaskName;

	//图标
	UPROPERTY(Category = "base")
	TObjectPtr<UTexture2D> Icon;

	//任务描述
	UPROPERTY(Category = "base")
	FText TaskDesc;

	//任务难度
	UPROPERTY(Category = "base")
	int32 TaskDifficulty;

	//是否在任务面板显示
	UPROPERTY(Category = "base")
	bool bShowInHUD = true;

	//任务是否提示
	UPROPERTY(Category = "base")
	bool bShowTip = true; 

	//是否暫停入侵
	UPROPERTY(Category = "base")
	bool bPauseSpawnPatrolPartyActor = false;

	//自动接取
	UPROPERTY()
	bool bAutoAccept = false;

	//任务位置
	UPROPERTY(Category = "position")
	int32 TaskLocation;

	//是否显示光柱
	UPROPERTY(Category = "position")
	bool bShowBeam = true;

	//任务位置激活距离
	UPROPERTY(Category = "position")
	int32 TaskActiveDistance;

	//前置任务
	UPROPERTY()
	TArray<int32> PreTaskList;

	//前置任务关系
	UPROPERTY()
	EPreTaskRelationEnum PreTaskRelation;

	//后置任务
	UPROPERTY()
	TArray<int32> NextTaskList;

	//后置任务关系
	UPROPERTY()
	ENextTaskRelationEnum NexTaskRelation;

	//后置任务参数
	UPROPERTY()
	FString NextTaskParam;

	//任务完成停留
	UPROPERTY()
	int32 DoneDelay;

	//任务完成剧情ID
	UPROPERTY()
	int32 TaskStory;

	//任务区域id
	UPROPERTY(Category = "position")
	int32 AreaID;

	//奖励方式
	UPROPERTY()
	ETaskAwardType AwardType;

	//奖励道具
	UPROPERTY()
	TArray<FTaskItemBucket> AwardList;

	//掉落奖励
	UPROPERTY()
	TArray<int32> RandomAwardList;

	//奖励描述
	UPROPERTY()
	FText AwardDesc;

	//奖励描述颜色
	UPROPERTY()
	FLinearColor AwardColor = FLinearColor(1,1,1,1);

	//任务目标
	UPROPERTY(Category = "Target")
	TArray<FTargetParam> TargetParamList;

	//任务目标
	//UPROPERTY(Category = "Target")
	//TArray<FTaskTargetInfo> TargetList;

};

