

namespace NeonAISpawn
{
    bool UpdateTickTime(float32 DeltaTime, float32& InUpdateTickTime)
    {
        if (InUpdateTickTime >= 0)
        {
            InUpdateTickTime = InUpdateTickTime - DeltaTime;
            if (InUpdateTickTime < 0)
            {
                return true;
            }
        }
        return false;
    }

    bool UpdateTickTimePassed(float32 DeltaTime, float32& InUpdateTickTime)
    {
        return InUpdateTickTime < 0 || UpdateTickTime(DeltaTime, InUpdateTickTime);
    }
}

UCLASS(Abstract)
class UScriptNeonAIProcessModifierFunction : UNeonAIProcessModifierFunction
{
}

enum EXxx
{
    bit=1,
    bit2=4,
};

//UENUM(BlueprintType)
enum ECountMethod
{
    QuantityRange       UMETA(DisplayName = "QuantityRange"),
    WithWeigth          UMETA(DisplayName = "WithWeigth"),
};


struct FCurrentSpawnableContainer
{
    TArray<AActor> CurrentSpawnables;
    float32 SpawnWeightPercent = 0;
};

USTRUCT(Blueprintable)
struct FOnCharacterDeathParam
{
	UPROPERTY(VisibleInstanceOnly, Transient, BlueprintReadWrite)
    int32 SelectFlowTableRowIndex;

	UPROPERTY(VisibleInstanceOnly, Transient, BlueprintReadWrite)
    int32 CacheWaveTableRowNameIndex;

	UPROPERTY(VisibleInstanceOnly, Transient, BlueprintReadWrite)
    int32 SelectEntryTableRowIndex;

	UPROPERTY(VisibleInstanceOnly, Transient, BlueprintReadWrite)
    int32 SelectMonsterGroupTableRowIndex;

	UPROPERTY(VisibleInstanceOnly, Transient, BlueprintReadWrite)
    int32 SelectMonsterWeigth;
};

USTRUCT(Blueprintable)
struct FNeonAIProcessMonster
{
    ///+++ 运行时数据
    UPROPERTY(NotVisible, Transient)
    bool bIsDebug;

	UPROPERTY(VisibleAnywhere, Transient, BlueprintReadWrite, Meta = (EditCondition = bIsDebug, EditConditionHides))
	int32 CurrentNumModifier = 1;
	
	UPROPERTY(VisibleAnywhere, Transient, BlueprintReadWrite, Meta = (EditCondition = bIsDebug, EditConditionHides))
	TArray<float32> SpawnKeepTimes;
	
	UPROPERTY(VisibleAnywhere, Transient, BlueprintReadWrite, Meta = (EditCondition = bIsDebug, EditConditionHides))
	TArray<AActor> CurrentSpawnables;
    
	TArray<FCurrentSpawnableContainer> CurrentSpawnableContainers;
    ///--- 运行时数据

	//怪物类型
	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName="怪物类型", meta = (Categories = "AI.Type"))
	FGameplayTag MonsterType;

	//生成器编号
	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName="怪物生成ID")
	FName SpawnID;

    UPROPERTY(NotVisible, Transient)
    bool bVisibleGeneratingWeight = true;

	//概率权重的映射
	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName="生成权重", meta = (ClampMin = "1", UIMin = "1", EditCondition = bVisibleGeneratingWeight, EditConditionHides))
	float32 GeneratingWeight = 1;

	UPROPERTY(VisibleAnywhere, Transient, DisplayName="----预估百分比", meta=(Units="%", EditCondition = bVisibleGeneratingWeight, EditConditionHides))
    float32 GeneratingWeightPercent = 0;

	//数量修饰
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Instanced, DisplayName="数量修饰", Meta = (EditCondition = "CountMethod == ECountMethod::QuantityRange", EditConditionHides))
	UScriptNeonAIProcessModifierFunction NumModifier;

	//数量区间
	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName="数量最小值", Meta = (EditCondition = "CountMethod == ECountMethod::QuantityRange", EditConditionHides))
	int32 QuantityRangeMin = 1;

	//数量区间
	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName="数量最大值", Meta = (EditCondition = "CountMethod == ECountMethod::QuantityRange", EditConditionHides))
	int32 QuantityRangeMax = 1;

	//AI Modifier Modifier 有多种类型，比如行为配置覆盖，感知配置覆盖等；一个怪物可以配置多个Modifier;Modifier 可以先站位，等AI底层全支持后就全实现；六月做到完整版
	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName="AI修饰")
	FGameplayTag AIModifier;

	//计数方式
	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName="计数方式")
	ECountMethod CountMethod = ECountMethod::QuantityRange;

	//容量占据
	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName="容量占据") ///, Meta = (EditCondition = "CountMethod == ECountMethod::WithWeigth", EditConditionHides)
	int32 MonsterWeigth = 1;

	//UPROPERTY(EditAnywhere, BlueprintReadWrite, Meta = (EditCondition = false, EditConditionHides))
	//float SpawnDelayTime = 0;
    
    UPROPERTY(NotVisible, Transient)
    bool bVisibleSpawnKeepTime = true;

	//持续时间：生成完上述怪物用的总时间，在这个时间内随机生成满，默认为 2 秒
	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName="生成持续时间", Meta=(EditCondition = bVisibleSpawnKeepTime, EditConditionHides))
	float32 SpawnKeepTime = 0;

    UPROPERTY(NotVisible, Transient)
    bool bVisibleSpawnable = true;

	//生成点Actor
	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "出生点", meta = (Categories = "Quest,Spawn", EditCondition = bVisibleSpawnable, EditConditionHides))
	FGameplayTagContainer SpawnableTags;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, DisplayName = "出生点（新）", Meta=(EditCondition = bVisibleSpawnable, EditConditionHides))
    FGameplayTagContainerArray SpawnableTagContainers;


	int32 _QuantityRangeMin;
    int32 _QuantityRangeMax;
};

USTRUCT(Blueprintable)
struct FNeonAIProcessMonsterGroupTableRow
{
    ///+++ 运行时数据
    UPROPERTY(NotVisible, Transient)
    bool bIsDebug;

	UPROPERTY(VisibleInstanceOnly, Transient, BlueprintReadWrite, Meta = (EditCondition = bIsDebug, EditConditionHides))
    int32 TotalCapacityNow;

	UPROPERTY(VisibleInstanceOnly, Transient, BlueprintReadWrite, Meta = (EditCondition = bIsDebug, EditConditionHides))
	float32 AllGeneratingWeight = 0;
    ///--- 运行时数据

	//总容量
	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "总容量")
	int32 TotalCapacity = 25;

    UPROPERTY(NotVisible, Transient)
    bool bVisibleSpawnable = true;

	//生成点Actor
	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "出生点", meta = (Categories = "Quest,Spawn", EditCondition = bVisibleSpawnable, EditConditionHides))
	FGameplayTagContainer SpawnableTags;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, DisplayName = "出生点（新）", Meta=(EditCondition = bVisibleSpawnable, EditConditionHides))
    FGameplayTagContainerArray SpawnableTagContainers;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "怪物类型")
	TArray<FNeonAIProcessMonster> MonsterObjects;
};

USTRUCT(Blueprintable)
struct FNeonAIProcessEntryTableRow
{
    ///+++ 运行时数据
    UPROPERTY(NotVisible, Transient)
    bool bIsDebug;

	UPROPERTY(VisibleInstanceOnly, Transient, BlueprintReadWrite, Meta = (EditCondition = bIsDebug, EditConditionHides))
	TArray<FNeonAIProcessMonsterGroupTableRow> CacheMonsterGroupObjects;

	//UPROPERTY(BlueprintReadWrite, Transient)
	//float32 CurrentSpawnDelayTimeModifier = 1;

    //int32 TotalCapacityNow;

	UPROPERTY(VisibleInstanceOnly, Transient, BlueprintReadWrite, Meta = (EditCondition = bIsDebug, EditConditionHides))
	int32 SelectMonsterGroupTableRowIndex = -1;
    ///--- 运行时数据

	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName="条目名字")
	FName EntryName;

	//下一波开启的时间
	//UPROPERTY(EditAnywhere, BlueprintReadWrite, Instanced, meta=(DisplayName="Next Spawn Time Modifier"))
	//UScriptNeonAIProcessModifierFunction SpawnDelayTimeModifier;
    
	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName="条目生成权重")
	float32 SpawnWeight = 1;

	UPROPERTY(VisibleAnywhere, Transient, DisplayName="----预估百分比", meta=(Units="%"))
	float32 SpawnWeightPercent = 0;

	// //下一波开启的时间
	// UPROPERTY(EditAnywhere, BlueprintReadWrite)
	// float32 SpawnDelayTimeMin = 10;

	// //下一波开启的时间
	// UPROPERTY(EditAnywhere, BlueprintReadWrite)
	// float32 SpawnDelayTimeMax = 10;

	// float32 _SpawnDelayTimeMin, _SpawnDelayTimeMax;

	//总容量
	// UPROPERTY(EditAnywhere, BlueprintReadWrite)
	// int32 TotalCapacity = 100;

	//出生后行为（枚举）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName="行为")
	EBehavior Behavior = EBehavior::Nothing;

	//出生后行为（枚举）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName="覆盖行为", Meta = (EditCondition = "Behavior == EBehavior::Custom", EditConditionHides))
	FGameplayTag OverrideBehavior;

	//UPROPERTY(EditAnywhere, BlueprintReadWrite, AdvancedDisplay, Meta = (EditCondition = false, EditConditionHides))
	//TSoftClassPtr<UNeonAIFlexPatrolComponent> MoveToPatrolComponentClass;// = TSoftClassPtr<UNeonAIFlexPatrolComponent>(FSoftClassPath(TEXT("/Script/Engine.BlueprintGeneratedClass'/Game/Gameplay/AI/FlexPatrolEx/BP_MoveToAreaNeonAIFlexPatrolComponent.BP_MoveToAreaNeonAIFlexPatrolComponent_C'")));

	//持续时间：生成完上述怪物用的总时间，在这个时间内随机生成满，默认为 2 秒
	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName="生成持续时间")
	float32 SpawnKeepTime = 2;

	//是否需要特效表现
	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "有出生特效")
	bool bHasEffect;

	//生成点Actor
	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "出生点", meta = (Categories = "Quest,Spawn"))
	FGameplayTagContainer SpawnableTags;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, DisplayName = "出生点（新）")
    FGameplayTagContainerArray SpawnableTagContainers;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName="怪物映射", meta=(RowType = "/Script/Angelscript.NeonAIProcessMonsterGroupTableRow"))//
	TArray<FDataTableRowHandle> MonsterGroupHandles;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName="怪物映射组")
	TMap<FName, FNeonAIProcessMonsterGroupTableRow> MonsterGroupByHandleObjects;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName="怪物组")
	TArray<FNeonAIProcessMonsterGroupTableRow> MonsterGroupObjects;

	//UPROPERTY(EditAnywhere, BlueprintReadWrite, Meta = (EditCondition = false, EditConditionHides))
	//TObjectPtr<UDataTable> MonsterGroupTableRows;

};

USTRUCT(Blueprintable)
struct FNeonAIProcessWaveTableRow
{
    ///+++ 运行时数据
    UPROPERTY(NotVisible, Transient)
    bool bIsDebug;
    
	UPROPERTY(VisibleInstanceOnly, Transient, BlueprintReadWrite, Meta = (EditCondition = bIsDebug, EditConditionHides))
	float32 AllEntryWeight;

    UPROPERTY(VisibleInstanceOnly, Transient, BlueprintReadWrite, Meta = (EditCondition = bIsDebug, EditConditionHides))
    float32 CurrentDelayTimeModifier = 1;

	UPROPERTY(VisibleInstanceOnly, Transient, BlueprintReadWrite, Meta = (EditCondition = bIsDebug, EditConditionHides))
    float32 CurrentSpawnDelayTimeModifier = 1;
	
	UPROPERTY(VisibleInstanceOnly, Transient, BlueprintReadWrite, Meta = (EditCondition = bIsDebug, EditConditionHides))
	int32 SelectEntryTableRowIndex = -1;
    ///--- 运行时数据

	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "波次ID")
	FName WaveName;

	//权重；默认为 1，在随流程控制为随机时生效；
	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "波次权重")
	float32 WaveWeight = 1;

	UPROPERTY(VisibleAnywhere, Transient, DisplayName = "----预估百分比", meta=(Units="%"))
	float32 WaveWeightPercent = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool RelativeToPreviousWaveEndTime;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Instanced, DisplayName = "延迟启动时间修饰")
	UScriptNeonAIProcessModifierFunction DelayTimeModifier;

	//下一波开启的时间
	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "延迟启动时间最小值")
	float32 DelayTimeMin = 0;

	//下一波开启的时间
	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "延迟启动时间最大值")
	float32 DelayTimeMax = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Instanced, DisplayName = "当前持续启动时间修饰")
	UScriptNeonAIProcessModifierFunction SpawnDelayTimeModifier;

	//下一波开启的时间
	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "当前持续时间最小值")
	float32 SpawnDelayTimeMin = 10;

	//下一波开启的时间
	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "当前持续时间最大值")
	float32 SpawnDelayTimeMax = 10;

	float32 _DelayTimeMin, _DelayTimeMax, _SpawnDelayTimeMin, _SpawnDelayTimeMax;

	//生成点Actor
	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "出生点", meta = (Categories = "Quest,Spawn"))
	FGameplayTagContainer SpawnableTags;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, DisplayName = "出生点（新）")
    FGameplayTagContainerArray SpawnableTagContainers;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "条目")
	TArray<FNeonAIProcessEntryTableRow> EntryObjects;

	//UPROPERTY(EditAnywhere, BlueprintReadWrite, Meta = (EditCondition = false, EditConditionHides))
	//TObjectPtr<UDataTable> EntryTableRows;
};

USTRUCT(Blueprintable)
struct FNeonAIProcessFlowTableRow
{
    ///+++ 运行时数据
    UPROPERTY(NotVisible, Transient)
    bool bIsDebug;
    
	UPROPERTY(VisibleInstanceOnly, Transient, BlueprintReadWrite, Meta = (EditCondition = bIsDebug, EditConditionHides))
	float32 AllWeightWeight;

	UPROPERTY(VisibleInstanceOnly, Transient, BlueprintReadWrite, Meta = (EditCondition = bIsDebug, EditConditionHides))
    float32 DelayTimeNow;

    UPROPERTY(VisibleInstanceOnly, Transient, BlueprintReadWrite, Meta = (EditCondition = bIsDebug, EditConditionHides))
    float32 LoopIntervalNow;

	UPROPERTY(VisibleInstanceOnly, Transient, BlueprintReadWrite, Meta = (EditCondition = bIsDebug, EditConditionHides))
    int32 RunSelectCountNow;

	UPROPERTY(VisibleInstanceOnly, Transient, BlueprintReadWrite, Meta = (EditCondition = bIsDebug, EditConditionHides))
	int32 CacheWaveTableRowNameIndex = -1;

	UPROPERTY(VisibleInstanceOnly, Transient, BlueprintReadWrite, Meta = (EditCondition = bIsDebug, EditConditionHides))
    int32 TotalCapacityNow;
    ///--- 运行时数据

	UPROPERTY(EditAnywhere, BlueprintReadOnly, DisplayName="阶段ID")
	FName FlowName = n"0";

	//是否默认激活刷怪流
	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "是否激活")
	bool bIsActive;

	//延迟执行时间
	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "延迟时间")
	float32 DelayTime;

	//流程控制器
	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName="波次激活顺序")
	ESelectGroupType RunSelectType = ESelectGroupType::Random;

	//次数
	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName="随机选次数", Meta = (EditCondition = "RunSelectType == ESelectGroupType::Random", EditConditionHides))
	int32 RunSelectCount = 3;

	//循环间隔
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Meta = (EditCondition = "RunSelectType == ESelectGroupType::Loop", EditConditionHides))
	float32 LoopInterval;

    //总容量
	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName="总容量")
	int32 TotalCapacity = 100;

	//生成点Actor
	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName="出生点", meta = (Categories = "Quest,Spawn"))
	FGameplayTagContainer SpawnableTags;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, DisplayName = "出生点（新）")
    FGameplayTagContainerArray SpawnableTagContainers;

	//怪物生成 Wave | 数组
	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "波次")
	TArray<FNeonAIProcessWaveTableRow> WaveObjects;
};

// UCLASS(Blueprintable, EditInlineNew, Meta=(AdvancedClassDisplay="1"))
// class UNeonAIProcessEntry1111111 : UDataAsset
// {
// 	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ShowOnlyInnerProperties))
// 	FNeonAIProcessEntryTableRow Data;

// 	UPROPERTY(EditAnywhere, BlueprintReadWrite)
// 	TArray<FNeonAIProcessMonsterGroupTableRow> MonsterObjects;
// };

UCLASS(Blueprintable)
class UScriptNeonAIProcessPOI : UNeonAIProcessPOI
{
    ///+++ 运行时数据
    UPROPERTY(NotVisible, Transient)
    bool bIsDebug;
    
	UPROPERTY(VisibleInstanceOnly, Transient, BlueprintReadWrite, Meta = (EditCondition = bIsDebug, EditConditionHides))
    float32 DelayTimeNow;
    ///--- 运行时数据
    
	//是否默认激活刷怪器
	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "是否激活")
	bool		bIsActive = true;

	//延迟执行
	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "延迟时间")
	float32 DelayTime;

	//延迟执行
	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName="全局容量")
	float32 GlobalSpawnCapacity;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "在玩家多少范围内生怪")
	float32 SpawnWithPlayDistance = 10000;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "阶段")
	TArray<FNeonAIProcessFlowTableRow> FlowObjects;

    //UPROPERTY(Config, AdvancedDisplay, Meta = (EditCondition = true, EditConditionHides))
	//TSoftClassPtr<UNeonAIFlexPatrolComponent> MoveToPatrolComponentClass;

	UPROPERTY(Config, AdvancedDisplay, DisplayName = "设置修饰类型", Meta = (EditCondition = true, EditConditionHides))
	TSoftClassPtr<UScriptNeonAIProcessModifierFunction> ConstModifierFunctionClass;


    // void ResetCurrentState(AScriptNeonAIProcessPOIActor POIActor)
    // {
    // }

    UScriptNeonAIProcessPOI()
    {
#if EDITOR
        CheckAssets_Internal();
#endif // EDITOR
    }

#if EDITOR
    void ProcessMonsterFunction(FNeonAIProcessMonsterGroupTableRow& LocalMonsterGroup,float32& LocalSpawnKeepTimeMax)
    {
        CheckGameplayTagContainer(LocalMonsterGroup.SpawnableTagContainers);

        int32 LocalTotalCapacityAll = 0;
        for (FNeonAIProcessMonster& LocalMonster : LocalMonsterGroup.MonsterObjects)
        {
            NeonAISpawn::CheckAndFixIntValue(LocalMonster._QuantityRangeMin, LocalMonster.QuantityRangeMin, LocalMonster._QuantityRangeMax, LocalMonster.QuantityRangeMax);
            if (LocalMonster.NumModifier == nullptr && ConstModifierFunctionClass.IsValid())
            {
                LocalMonster.NumModifier = NewObject(GetTransientPackage(), ConstModifierFunctionClass.Get());
            }
            LocalSpawnKeepTimeMax = Math::Max(LocalSpawnKeepTimeMax, LocalMonster.SpawnKeepTime);

            if(LocalMonster.CountMethod == ECountMethod::QuantityRange)
            {
                LocalTotalCapacityAll += LocalMonster.MonsterWeigth * LocalMonster.QuantityRangeMax;
            }

            CheckGameplayTagContainer(LocalMonster.SpawnableTagContainers);
        }
        if(LocalMonsterGroup.TotalCapacity < LocalTotalCapacityAll)
        {
            LocalMonsterGroup.TotalCapacity = LocalTotalCapacityAll;
        }
    };


    UFUNCTION(BlueprintOverride)
    void CheckAssets()
    {
        CheckAssets_Internal();
    }
    
    void CheckAssets_Internal()
    {
        for (FNeonAIProcessFlowTableRow& LocalFlow : this.FlowObjects)
        {
            if(LocalFlow.FlowName.IsNone())
            {
                LocalFlow.FlowName = n"0";
            }
        	LocalFlow.RunSelectCount = Math::Max(1, LocalFlow.RunSelectCount);

            CheckGameplayTagContainer(LocalFlow.SpawnableTagContainers);

            LocalFlow.AllWeightWeight = 0;
        	for (FNeonAIProcessWaveTableRow& LocalWave : LocalFlow.WaveObjects)
        	{
        		LocalWave.WaveWeight = Math::Max(1.0f, LocalWave.WaveWeight);
                LocalFlow.AllWeightWeight += LocalWave.WaveWeight;

                if (LocalWave.DelayTimeModifier == nullptr && ConstModifierFunctionClass.IsValid())
                {
                    LocalWave.DelayTimeModifier = NewObject(GetTransientPackage(), ConstModifierFunctionClass.Get());
                }
                if (LocalWave.SpawnDelayTimeModifier == nullptr && ConstModifierFunctionClass.IsValid())
                {
                    LocalWave.SpawnDelayTimeModifier = NewObject(GetTransientPackage(), ConstModifierFunctionClass.Get());
                }

                CheckGameplayTagContainer(LocalWave.SpawnableTagContainers);

                LocalWave.AllEntryWeight = 0;
                float32 LocalSpawnKeepTimeMax = 0;
        		for (FNeonAIProcessEntryTableRow& LocalEntry : LocalWave.EntryObjects)
        		{
        			// if (!LocalEntry.MoveToPatrolComponentClass)
        			// {
        			// 	LocalEntry.MoveToPatrolComponentClass = MoveToPatrolComponentClass;
        			// }
        			LocalFlow.TotalCapacity = Math::Max(1, LocalFlow.TotalCapacity);

        		    LocalEntry.SpawnWeight = Math::Max(1.0f, LocalEntry.SpawnWeight);
                    LocalWave.AllEntryWeight += LocalEntry.SpawnWeight;

                    LocalSpawnKeepTimeMax = Math::Max(LocalSpawnKeepTimeMax, LocalEntry.SpawnKeepTime);

                    CheckGameplayTagContainer(LocalEntry.SpawnableTagContainers);

                    TArray<FName> LocalNotDeleteKey;
                    //LocalEntry.MonsterGroupByHandleObjects.Reset();
        			for (FDataTableRowHandle& LocalTableRowHandle : LocalEntry.MonsterGroupHandles)
        			{
        				FNeonAIProcessMonsterGroupTableRow LocalMonsterGroupNew;
        				if (!LocalTableRowHandle.GetRow(LocalMonsterGroupNew))
        				{
        					continue;
        				}
        				//FNeonAIProcessMonsterGroupTableRow& LocalMonsterGroupNew = LocalMonsterGroupPtr;
        				//LocalTableRowSub.ParentEntryTableRow = &LocalEntry;
                        // 2025.8.1 
                        FNeonAIProcessMonsterGroupTableRow& LocalMonsterGroupOld = LocalEntry.MonsterGroupByHandleObjects.FindOrAdd(LocalTableRowHandle.RowName, LocalMonsterGroupNew);
        				// if()
        				// {
                            // lvzx 2025.8.28保持不能修改总容量
                            // LocalMonsterGroupNew.TotalCapacity = LocalMonsterGroupOld.TotalCapacity;
                            // LocalMonsterGroupNew.SpawnableTags = LocalMonsterGroupOld.SpawnableTags;
                            // LocalMonsterGroupNew.SpawnableTagContainers = LocalMonsterGroupOld.SpawnableTagContainers;
        					int32 LocalMonsterObjectsLengthMin = Math::Min(LocalMonsterGroupOld.MonsterObjects.Num(), LocalMonsterGroupNew.MonsterObjects.Num());
        					for (int32 Index = 0; Index < LocalMonsterObjectsLengthMin; Index++)
        					{
        						FNeonAIProcessMonster& LocalMonsterOld = LocalMonsterGroupOld.MonsterObjects[Index];
        						FNeonAIProcessMonster& LocalMonsterNew = LocalMonsterGroupNew.MonsterObjects[Index];
        						LocalMonsterNew.NumModifier = LocalMonsterOld.NumModifier;
        						LocalMonsterNew.QuantityRangeMin = LocalMonsterOld.QuantityRangeMin;
        						LocalMonsterNew.QuantityRangeMax = LocalMonsterOld.QuantityRangeMax;
        						LocalMonsterNew.SpawnableTags = LocalMonsterOld.SpawnableTags;
        					}
        					LocalEntry.MonsterGroupByHandleObjects.Add(LocalTableRowHandle.RowName, LocalMonsterGroupNew);
                            LocalNotDeleteKey.AddUnique(LocalTableRowHandle.RowName);
        				// }
        				// else
        				// {
        				// 	LocalEntry.MonsterGroupByHandleObjects.Remove(LocalTableRowHandle.RowName);
        				// }
                        
                        //LocalEntry.MonsterGroupByHandleObjects.Add(LocalTableRowHandle.RowName, LocalMonsterGroupNew);

        				//ResetCurrentProcessTableRow(/*LocalEntry,*/ LocalTableRowSub);
        				//LocalEntry.MonsterGroupByHandleObjects.Add(LocalTableRowSub);
        			}
                    for(TMapIterator<FName, FNeonAIProcessMonsterGroupTableRow>& LocalByHandleObject : LocalEntry.MonsterGroupByHandleObjects)
                    {
                        if(!LocalNotDeleteKey.Contains(LocalByHandleObject.GetKey()))
                        {
                            LocalByHandleObject.RemoveCurrent();
                        }
                    }

        			//TArray<FNeonAIProcessMonsterGroupTableRow> MonsterGroupHandleObjects;
        			//LocalEntry.MonsterGroupByHandleObjects.GenerateValueArray(MonsterGroupHandleObjects);

        			//auto ProcessMonsterFunction = [&]

        			//TArrayView<FNeonAIProcessMonsterGroupTableRow> AllMonsterGroupObjects(MonsterGroupHandleObjects, );
        			//for (FNeonAIProcessMonsterGroupTableRow& LocalMonsterGroup : MonsterGroupHandleObjects)
        			for (auto& LocalMonsterGroupTuple : LocalEntry.MonsterGroupByHandleObjects)
        			{
        				FNeonAIProcessMonsterGroupTableRow& LocalMonsterGroup = LocalMonsterGroupTuple.GetValue();
        				ProcessMonsterFunction(LocalMonsterGroup, LocalSpawnKeepTimeMax);
        			}
                    //LocalEntry.MonsterGroupObjects.Append(LocalEntry.MonsterGroupObjects);
        			for (FNeonAIProcessMonsterGroupTableRow& LocalMonsterGroup : LocalEntry.MonsterGroupObjects)
        			{
        				ProcessMonsterFunction(LocalMonsterGroup, LocalSpawnKeepTimeMax);
        			}

        			LocalEntry.CacheMonsterGroupObjects.Reset();
        			LocalEntry.MonsterGroupByHandleObjects.GetValues(LocalEntry.CacheMonsterGroupObjects);
        			LocalEntry.CacheMonsterGroupObjects.Append(LocalEntry.MonsterGroupObjects);
        		}
                for (FNeonAIProcessEntryTableRow& LocalEntry : LocalWave.EntryObjects)
        		{
                    //显示百分比
                    LocalEntry.SpawnWeightPercent = LocalEntry.SpawnWeight / LocalWave.AllEntryWeight * 100;
                }
                LocalWave.SpawnDelayTimeMin = Math::Max(LocalSpawnKeepTimeMax, LocalWave.SpawnDelayTimeMin);
                LocalWave.SpawnDelayTimeMax = Math::Max(LocalSpawnKeepTimeMax, LocalWave.SpawnDelayTimeMax);
                NeonAISpawn::CheckAndFixFloatValue(LocalWave._SpawnDelayTimeMin, LocalWave.SpawnDelayTimeMin, LocalWave._SpawnDelayTimeMax, LocalWave.SpawnDelayTimeMax);
                NeonAISpawn::CheckAndFixFloatValue(LocalWave._DelayTimeMin, LocalWave.DelayTimeMin, LocalWave._DelayTimeMax, LocalWave.DelayTimeMax);

        	}
            for (FNeonAIProcessWaveTableRow& LocalWave : LocalFlow.WaveObjects)
        	{
                //显示百分比
                LocalWave.WaveWeightPercent = LocalWave.WaveWeight / LocalFlow.AllWeightWeight * 100;
            }
        }
    }
    
    
#endif // EDITOR

    void CheckGameplayTagContainer(FGameplayTagContainerArray& LocalSpawnableTagContainers)
    {
        LocalSpawnableTagContainers.AllSpawnableTagWeight = 0;
        for(FGameplayTagContainerWithWeight& LocalTag : LocalSpawnableTagContainers.SpawnableTagContainers)
        {
            LocalTag.SpawnWeight = Math::Max(1.0f, LocalTag.SpawnWeight);
            LocalSpawnableTagContainers.AllSpawnableTagWeight += LocalTag.SpawnWeight;
        }
        for(FGameplayTagContainerWithWeight& LocalTag : LocalSpawnableTagContainers.SpawnableTagContainers)
        {
            //显示百分比
            LocalTag.SpawnWeightPercent = LocalTag.SpawnWeight / LocalSpawnableTagContainers.AllSpawnableTagWeight * 100;
        }
    }
};

UCLASS(Blueprintable)
class AScriptNeonAIProcessPOIActor : ANeonAIProcessPOIActor
{
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
    bool bIsDebug;
    
	//是否默认激活刷怪器
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	bool		bIsActive = false;

	//是否在暂停状态
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Spawn")
	bool		bIsPause = false;

	//延迟执行
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	float32 DelayTime;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	int32 TotalCapacity = 10000;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	TMap<EGameDifficultyLevel, UScriptNeonAIProcessPOI> DifficultyProcessDatas;

    //领地配置
    UPROPERTY(EditDefaultsOnly)
    TArray<FNeonAITerritoryConfig> TerritoryConfigs;


	//当前运行参考时间线
	UPROPERTY(VisibleInstanceOnly, Transient, Category = "Spawn", Meta = (EditCondition = bIsDebug, EditConditionHides))
	double CurrentTime = 0;

	//当前运行的难度
	UPROPERTY(EditInstanceOnly, Transient, Category = "Spawn", Meta = (EditCondition = bIsDebug, EditConditionHides))
	EGameDifficultyLevel CurrentDifficultyLevel;

	//当前运行的数据
	UPROPERTY(VisibleInstanceOnly, Transient, Category = "Spawn", Meta = (EditCondition = bIsDebug, EditConditionHides))
	UScriptNeonAIProcessPOI ProcessData = nullptr;
    
	//当前运行的数据
	// UPROPERTY(VisibleInstanceOnly, Transient, Category = "Spawn")
	// UScriptNeonAIProcessPOI ProcessDataSrc = nullptr;

	// UPROPERTY(Transient)
	// FGameplayTagContainer AllReferenceSpawnableTags;

	// AISpawn系统
	//UPROPERTY(NotVisible, Transient, Category = "Spawn", Meta = (EditCondition = bIsDebug, EditConditionHides))
	UNeonAISpawnSubsystem AISpawnSubsystem;

	// UPROPERTY(Transient)
	// TArray<AActor> CurrentSpawnables;

	UPROPERTY(VisibleInstanceOnly, Transient, BlueprintReadWrite, Category = "Spawn", Meta = (EditCondition = bIsDebug, EditConditionHides))
    int32 TotalCapacityNow;

	UPROPERTY(VisibleInstanceOnly, Transient, BlueprintReadWrite, Category = "Spawn", Meta = (EditCondition = bIsDebug, EditConditionHides))
	float32 DelayTimeNow;

	UPROPERTY(VisibleInstanceOnly, Transient, BlueprintReadWrite, Category = "Spawn", Meta = (EditCondition = bIsDebug, EditConditionHides))
	TMap<ACharacter, FOnCharacterDeathParam> DeadTotalCapacity;

//     UPROPERTY(EditAnywhere, BlueprintReadOnly, Instanced, EditInline, Category = Spawn, Meta = (DisplayName="关卡设置"))
// TArray<TObjectPtr<UNeonAIProcessEntry1111111>> Test111111111;
//     UPROPERTY(EditAnywhere, BlueprintReadOnly, Instanced, EditInline, Category = Spawn, Meta = (DisplayName="关卡设置"))
// TArray<TObjectPtr<UNeonAIProcessEntry>> Test00;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {

        if (AISpawnSubsystem == nullptr)
        {
            AISpawnSubsystem = UNeonAISpawnSubsystem::Get();
        }
        if (HasAuthority())
        {
            CurrentDifficultyLevel = Neon::GetGameDifficultyLevel();
        }
        else
        {
            CurrentDifficultyLevel = Neon::GetGameDifficultyLevel();
        }

        if (bIsActive)
        {
            SetActiveInternal(true);
        }
    }

    
    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {
    }

    
	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaSeconds)
	{
        DealTrackableProcessPOI(float32(DeltaSeconds));
	}

    UFUNCTION(BlueprintOverride)
    bool IsActive() const
    {
        return this.bIsActive;
    }

    UFUNCTION(BlueprintOverride)
    void SetActive(bool bActive)
    {
        Log("[lvzx] ANeonAIProcessPOIActor::SetActive bActive:" + bActive + " ActorId=" + ActorId);
        if (this.bIsActive != bActive)
        {
        	SetActiveInternal(bActive);
        }
    }

    void SetActiveInternal(bool bActive)
    {
        const bool bRoleAuthority = HasAuthority();

        Log("[lvzx] ANeonAIProcessPOIActor::SetActiveInternal bActive:" + bActive + " ActorId=" + ActorId + " bRoleAuthority:" + bRoleAuthority);
        
        // if(!bActive)
        // {
        //     //lvzx 2025.08.26 临时解决, 打开就不能关闭
        //     return;
        // }
        if (!bRoleAuthority)
        {
            return;
        }

        UWorld World = GetWorld();
        if (World == nullptr)
        {
            return;
        }

        TotalCapacityNow = 0;
        
        if (!DifficultyProcessDatas.IsEmpty())
        {
            EGameDifficultyLevel LocalNewDifficultyLevel = Neon::GetGameDifficultyLevel();
            if(!IsValid(ProcessData) || LocalNewDifficultyLevel != CurrentDifficultyLevel)
            {
                CurrentDifficultyLevel = LocalNewDifficultyLevel;
                UScriptNeonAIProcessPOI LocalProcessData;
                if (!DifficultyProcessDatas.Find(CurrentDifficultyLevel, LocalProcessData))
                {
                    Error("[lvzx] ANeonAIProcessPOIActor: Not Found DifficultyLevel "+ CurrentDifficultyLevel + " class type!");

                    int32 RandomIndex = Math::RandHelper(DifficultyProcessDatas.Num());
                    for (auto LocalIt : DifficultyProcessDatas)
                    {
                        if(RandomIndex >= 0)
                        {
                            LocalProcessData = LocalIt.GetValue();
                            --RandomIndex;
                        }
                        else
                        {
                            break;
                        }
                    }
                }
                if (LocalProcessData != nullptr)
                {
                    //ProcessDataSrc = LocalProcessData.Get();
                    ProcessData = Cast<UScriptNeonAIProcessPOI>(LocalProcessData.GetDuplicated(this));
                    //verify(ProcessData);
                }
            }
        }

        CurrentTime = 0;
        //World->GetNumPlayerControllers();

        //CurrentSpawnPoints.Reset();
        //CurrentSpawnAreaes.Reset();
        //CurrentSpawnTroops.Reset();
        ////CurrentSpawnables.Reset();

        //只有配置表才刷新数据
        if (IsValid(ProcessData))
        {
            Log("[lvzx] ANeonAIProcessPOIActor: CurrentProcessPOI ProcessData Name=" + ProcessData.GetFullName() + " ActorId=" + ActorId);
            //把引用关系换成实际运行的数据
            //for (const FGameplayTag& LocalTag : ProcessData->SpawnableTags)
            //{
            //	ANeonAIProcessPOIActor::GetAllActorsOfClassWithTag<TArray, ANeonAISpawnPoint>(World, LocalTag.GetTagName(), CurrentSpawnPoints, false);
            //	ANeonAIProcessPOIActor::GetAllActorsOfClassWithTag<TArray, ANeonAISpawnArea>(World, LocalTag.GetTagName(), CurrentSpawnAreaes, false);
            //	ANeonAIProcessPOIActor::GetAllActorsOfClassWithTag<TArray, ANeonAISpawnTroop>(World, LocalTag.GetTagName(), CurrentSpawnTroops, false);
            //}

            //ProcessData->CacheFlowObjects.Empty();
            //ProcessData->FlowTableRows->GetAllRows

            ResetCurrentProcessPOI();
        }

        this.bIsActive = bActive;
    }

	UFUNCTION(BlueprintOverride)
	void SetFlowActive(FName FlowName, bool bNewActive)
	{
        if (!IsValid(ProcessData) || !HasAuthority())
        {
            return;
        }
        // if (ProcessData.FlowTableRows && !ProcessData->FlowTableRows->GetRowMap().IsEmpty() && ::StaticStruct<FNeonAIProcessFlowTableRow>() != ProcessData->FlowTableRows->RowStruct)
        // {
        //     for (const TPair<FName, uint8*>& LocalPair : ProcessData->FlowTableRows->GetRowMap())
        //     {
        //         const FName& LocalTableRowName = LocalPair.Key;
        //         FNeonAIProcessFlowTableRow& LocalTableRow = *(FNeonAIProcessFlowTableRow*)(LocalPair.Value);
        //         if (LocalTableRowName == FlowName || LocalTableRow.FlowName == FlowName)
        //         {
        //             LocalTableRow.bIsActive = bNewActive;
        //         }
        //     }	
        // }
        /*
        for (const UNeonAIProcessFlow* LocalObject : ProcessData->FlowObjects)
        {
            DealTrackableProcess(DeltaTime, LocalObject);
        }
        */
        for (FNeonAIProcessFlowTableRow& LocalObject : ProcessData.FlowObjects)
        {
            if (LocalObject.FlowName == FlowName)
            {
                LocalObject.bIsActive = bNewActive;
            }
        }
	}

    //+++ 重置有关操作

    void ResetCurrentProcessPOI()
    {
        //无有效数据或无权限
        if (!IsValid(ProcessData) || !HasAuthority())
        {
            return;
        }
        
        Log("[lvzx] ANeonAIProcessPOIActor::ResetCurrentProcessPOI ActorId=" + ActorId);
        
        DelayTimeNow = DelayTime;
        //if(POIActor)
        {
            // if (ProcessData.FlowTableRows != nullptr)
            // {
            //     TArray<FName> OutRowNames;
            //     DataTable::GetRowNames(ProcessData.FlowTableRows, OutRowNames);
            //     for (FName LocalTableRowName : OutRowNames)
            //     {
            //         FNeonAIProcessFlowTableRow LocalTableRow;
            //         FNeonAIProcessFlowTableRow LocalTableRowSrc;
            //         ProcessData.FlowTableRows.FindRow(LocalTableRowName, LocalTableRow);
            //         ProcessDataSrc.FlowTableRows.FindRow(LocalTableRowName, LocalTableRowSrc)
            //         this.ResetCurrentProcessTableRow(LocalTableRow, LocalTableRowSrc);
            //     }
            // }
            /*
            for (const UNeonAIProcessFlow* LocalObject : this->FlowObjects)
            {
                ResetCurrentProcess(LocalObject);
            }
            */
            ProcessData.bIsDebug = this.bIsDebug;
            int32 FlowObjectsLength = ProcessData.FlowObjects.Num();
            for (int32 Index = 0; Index < FlowObjectsLength; Index++)
            {
                FNeonAIProcessFlowTableRow& LocalFlow = ProcessData.FlowObjects[Index];
                //const FNeonAIProcessFlowTableRow& LocalFlowSrc = ProcessDataSrc.FlowObjects[Index];
                this.ResetCurrentProcessFlow(LocalFlow);

                int32 WaveObjectsLength = LocalFlow.WaveObjects.Num();
                for (int32 Jndex = 0; Jndex < WaveObjectsLength; Jndex++)
                {
                    FNeonAIProcessWaveTableRow& LocalWave = LocalFlow.WaveObjects[Jndex];

                    this.ResetCurrentProcessWave(LocalWave);

                    int32 EntryObjectsLength = LocalWave.EntryObjects.Num();
                    for (int32 Kndex = 0; Kndex < EntryObjectsLength; Kndex++)
                    {
                        FNeonAIProcessEntryTableRow& LocalEntry = LocalWave.EntryObjects[Kndex];

                        this.ResetCurrentProcessEntry(LocalEntry);
                        this.ResetCurrentProcessEntryCache(LocalEntry);

                        for (int32 Lndex = 0; Lndex < LocalEntry.CacheMonsterGroupObjects.Num(); Lndex++)
                        {
                            FNeonAIProcessMonsterGroupTableRow& LocalMonsterGroup = LocalEntry.CacheMonsterGroupObjects[Lndex];

                            this.ResetCurrentProcessMonsterGroup(LocalFlow,LocalWave,LocalEntry, LocalMonsterGroup);
                        }
                        // for (TMapIterator<FName, FNeonAIProcessMonsterGroupTableRow>& LocalMonsterGroupTuple : LocalEntry.MonsterGroupByHandleObjects)
                        // {
                        //     FNeonAIProcessMonsterGroupTableRow& LocalMonsterGroup = LocalMonsterGroupTuple.GetValue();
                        //     FNeonAIProcessMonsterGroupTableRow LocalMonsterGroupSrc;
                        //     if(LocalEntrySrc.MonsterGroupByHandleObjects.Find(LocalMonsterGroupTuple.GetKey(), LocalMonsterGroupSrc))
                        //     {
                        //         this.ResetCurrentProcessMonsterGroup(LocalFlow,LocalWave,LocalEntry, LocalMonsterGroup, LocalMonsterGroupSrc);
                        //     }
                        // }
                        // for (int32 Lndex = 0; Lndex < LocalEntry.MonsterGroupObjects.Num(); Lndex++)
                        // {
                        //     FNeonAIProcessMonsterGroupTableRow& LocalMonsterGroup = LocalEntry.MonsterGroupObjects[Lndex];
                        //     const FNeonAIProcessMonsterGroupTableRow& LocalMonsterGroupSrc = LocalEntrySrc.MonsterGroupObjects[Lndex];

                        //     this.ResetCurrentProcessMonsterGroup(LocalFlow,LocalWave,LocalEntry, LocalMonsterGroup, LocalMonsterGroupSrc);
                        // }
                    }
                }
            }
        }
    }


    void ResetCurrentProcessFlow(FNeonAIProcessFlowTableRow& LocalFlow)
    {  
        LocalFlow.bIsDebug = this.bIsDebug;

        LocalFlow.DelayTimeNow = LocalFlow.DelayTime;
		LocalFlow.RunSelectCountNow = LocalFlow.RunSelectCount;
		//LocalFlow.SelectWaveTableRow = nullptr;
		LocalFlow.CacheWaveTableRowNameIndex = -1;
        LocalFlow.TotalCapacityNow = 0;
        
		LocalFlow.AllWeightWeight = 0;
		for (const FNeonAIProcessWaveTableRow& LocalWave : LocalFlow.WaveObjects)
		{
			LocalFlow.AllWeightWeight += LocalWave.WaveWeight;
		}
        for (FNeonAIProcessWaveTableRow& LocalWave : LocalFlow.WaveObjects)
		{
			LocalWave.WaveWeightPercent = LocalWave.WaveWeight / LocalFlow.AllWeightWeight;
		}
    }

    void ResetCurrentProcessWave(FNeonAIProcessWaveTableRow& LocalWave)
    {
        LocalWave.bIsDebug = this.bIsDebug;
        
        LocalWave.SelectEntryTableRowIndex = -1;

        LocalWave.AllEntryWeight = 0;
		for (const FNeonAIProcessEntryTableRow& LocalEntry : LocalWave.EntryObjects)
		{
			LocalWave.AllEntryWeight += LocalEntry.SpawnWeight;
		}
        for (FNeonAIProcessEntryTableRow& LocalEntry : LocalWave.EntryObjects)
		{
			LocalEntry.SpawnWeightPercent = LocalEntry.SpawnWeight / LocalWave.AllEntryWeight;
		}
    }

    
    void ResetCurrentProcessEntry(FNeonAIProcessEntryTableRow& LocalEntry)
    {
        LocalEntry.bIsDebug = this.bIsDebug;
        
        //LocalEntry.TotalCapacityNow = LocalEntry.TotalCapacity;

        LocalEntry.SelectMonsterGroupTableRowIndex = -1;
    }

    void ResetCurrentProcessEntryCache(FNeonAIProcessEntryTableRow& LocalEntry)
    {        
        LocalEntry.CacheMonsterGroupObjects.Reset();
		LocalEntry.MonsterGroupByHandleObjects.GetValues(LocalEntry.CacheMonsterGroupObjects);
		LocalEntry.CacheMonsterGroupObjects.Append(LocalEntry.MonsterGroupObjects);
    }

    void UpdateCurrentModifierWave(FNeonAIProcessWaveTableRow& LocalWave, int32 PlayerCount)
	{
        float32 LocalDelayTime = Math::RandRange(LocalWave.DelayTimeMin, LocalWave.DelayTimeMax);
		if (LocalWave.DelayTimeModifier != nullptr)
		{
			LocalWave.CurrentDelayTimeModifier = LocalDelayTime * LocalWave.DelayTimeModifier.ReturnModifierFunction(PlayerCount);
		}
		else
		{
			LocalWave.CurrentDelayTimeModifier = LocalDelayTime;
		}
        float32 SpawnDelayTime = Math::RandRange(LocalWave.SpawnDelayTimeMin, LocalWave.SpawnDelayTimeMax);
		if (LocalWave.SpawnDelayTimeModifier != nullptr)
		{
			LocalWave.CurrentSpawnDelayTimeModifier = SpawnDelayTime * LocalWave.SpawnDelayTimeModifier.ReturnModifierFunction(PlayerCount);
		}
		else
		{
			LocalWave.CurrentSpawnDelayTimeModifier = SpawnDelayTime;
		}
    }

    
    void ResetCurrentProcessMonsterGroup(FNeonAIProcessFlowTableRow& LocalFlow,
                                        FNeonAIProcessWaveTableRow& LocalWave,
                                        FNeonAIProcessEntryTableRow& LocalEntry, 
                                        FNeonAIProcessMonsterGroupTableRow& LocalMonsterGroup)
	{
        LocalMonsterGroup.bIsDebug = this.bIsDebug;

        float32 NewAllGeneratingWeight = 0;
        
        int32 MonsterObjectsLength = LocalMonsterGroup.MonsterObjects.Num();
        for (int32 Mndex = 0; Mndex < MonsterObjectsLength; Mndex++)
        {
            FNeonAIProcessMonster& LocalMonster = LocalMonsterGroup.MonsterObjects[Mndex];
            
            LocalMonster.bIsDebug = this.bIsDebug;

            //AllReferenceSpawnableTags.AppendTags(LocalMonster.SpawnableTags);
            //LocalMonster.ResetCurrentState();
            FGameplayTagContainer SpawnableTags = LocalMonster.SpawnableTags;
            
            if (SpawnableTags.IsEmpty())
            {
                SpawnableTags = LocalMonsterGroup.SpawnableTags;
                if (SpawnableTags.IsEmpty())
                {
                    SpawnableTags = LocalEntry.SpawnableTags;
                    if (SpawnableTags.IsEmpty())
                    {
                        SpawnableTags = LocalWave.SpawnableTags;
                        if (SpawnableTags.IsEmpty())
                        {
                            SpawnableTags = LocalFlow.SpawnableTags;
                        }
                    }
                }
            }

            // FGameplayTagContainerArray SpawnableTagContainers = LocalMonster.SpawnableTagContainers;
            
            // if (SpawnableTagContainers.SpawnableTagContainers.IsEmpty())
            // {
            //     SpawnableTagContainers = LocalMonsterGroup.SpawnableTagContainers;
            //     if (SpawnableTagContainers.SpawnableTagContainers.IsEmpty())
            //     {
            //         SpawnableTagContainers = LocalEntry.SpawnableTagContainers;
            //         if (SpawnableTagContainers.SpawnableTagContainers.IsEmpty())
            //         {
            //             SpawnableTagContainers = LocalWave.SpawnableTagContainers;
            //             if (SpawnableTagContainers.SpawnableTagContainers.IsEmpty())
            //             {
            //                 SpawnableTagContainers = LocalFlow.SpawnableTagContainers;
            //             }
            //         }
            //     }
            // }
            LocalMonster.CurrentSpawnables.Reset();
            //if(!SpawnableTagContainers.SpawnableTagContainers.IsEmpty())
            if(!SpawnableTags.IsEmpty())
            {
                UWorld World = GetWorld();
                if (World != nullptr)
                {
                    //TArray<AActor> CurrentSpawnablesNotPtr;
                    for (const FGameplayTag& LocalTag : SpawnableTags.GameplayTags)
                    {
                        //ANeonAIProcessPOIActor::GetAllActorsOfClassWithTag<TArray, TWeakObjectPtr>(World, LocalTag.GetTagName(), LocalMonster.CurrentSpawnPoints, false);
                        //ANeonAIProcessPOIActor::GetAllActorsOfClassWithTag<TArray, TWeakObjectPtr>(World, LocalTag.GetTagName(), LocalMonster.CurrentSpawnAreaes, false);
                        //ANeonAIProcessPOIActor::GetAllActorsOfClassWithTag<TArray, TWeakObjectPtr>(World, LocalTag.GetTagName(), LocalMonster.CurrentSpawnTroops, false);
                        
                        NeonAISpawn::GetAllActorsWithInterfaceAndTag(World, UNeonAISpawnableInterface.Get(), LocalTag.GetTagName(), LocalMonster.CurrentSpawnables, false);
                    }
                    // for(AActor LocalActorPtr : CurrentSpawnablesNotPtr)
                    // {
                    //     LocalMonster.CurrentSpawnables.Add(LocalActorPtr);
                    // }
                    
                    // // LocalMonster.CurrentSpawnableContainers.Reset();

                    // // SpawnableTagContainers.AllSpawnableTagWeight = 0;
                    // // //把引用关系换成实际运行的数据
                    // // for(const FGameplayTagContainerWithWeight& LocalSpawnableTags : SpawnableTagContainers.SpawnableTagContainers)
                    // // {
                    // //     FCurrentSpawnableContainer LocalSpawnableContainer;
                    // //     //LocalSpawnableContainer.CurrentSpawnables.Reset();
                    // //     for (const FGameplayTag& LocalTag : LocalSpawnableTags.SpawnableTags.GameplayTags)
                    // //     {
                    // //         //ANeonAIProcessPOIActor::GetAllActorsOfClassWithTag<TArray, TWeakObjectPtr>(World, LocalTag.GetTagName(), LocalMonster.CurrentSpawnPoints, false);
                    // //         //ANeonAIProcessPOIActor::GetAllActorsOfClassWithTag<TArray, TWeakObjectPtr>(World, LocalTag.GetTagName(), LocalMonster.CurrentSpawnAreaes, false);
                    // //         //ANeonAIProcessPOIActor::GetAllActorsOfClassWithTag<TArray, TWeakObjectPtr>(World, LocalTag.GetTagName(), LocalMonster.CurrentSpawnTroops, false);
                            
                    // //         NeonAISpawn::GetAllActorsWithInterfaceAndTag(World, UNeonAISpawnableInterface.Get(), LocalTag.GetTagName(), LocalSpawnableContainer.CurrentSpawnables, false);
                    // //     }
                        
                    // //     // for(AActor LocalActor : OutActors)
                    // //     // {
                    // //     //     LocalMonster.CurrentSpawnableContainers.Add(LocalActor);
                    // //     // }
                    // //     if(!LocalSpawnableContainer.CurrentSpawnables.IsEmpty())
                    // //     {
                    // //         SpawnableTagContainers.AllSpawnableTagWeight += LocalSpawnableTags.SpawnWeight;
                    // //         LocalSpawnableContainer.SpawnWeightPercent = LocalSpawnableTags.SpawnWeight;
                    // //         LocalMonster.CurrentSpawnableContainers.Add(LocalSpawnableContainer); //添加有效的数据
                    // //     }
                    // // }

                    // // for(FCurrentSpawnableContainer& LocalSpawnableContainer : LocalMonster.CurrentSpawnableContainers)
                    // // {
                    // //     LocalSpawnableContainer.SpawnWeightPercent = LocalSpawnableContainer.SpawnWeightPercent / SpawnableTagContainers.AllSpawnableTagWeight;
                    // // }

                    //TArray<TWeakObjectPtr<ANeonAISpawnTroop>> weakActors;
                    //TArray<TWeakObjectPtr<AActor>> weakActors;
                    //ProcessNestedTemplate(weakActors);
                }
            }
            
            NewAllGeneratingWeight += LocalMonster.GeneratingWeight;
        }

        LocalMonsterGroup.TotalCapacityNow = 0;
		LocalMonsterGroup.AllGeneratingWeight = NewAllGeneratingWeight;
    }

    void UpdateCurrentModifierMonster(FNeonAIProcessMonster& LocalMonster, int32 PlayerCount, int32 LocalTotalCapacity, float32 OtherSpawnKeepTime)
    {
        int32 QuantityRange = Math::RandRange(LocalMonster.QuantityRangeMin, LocalMonster.QuantityRangeMax);
        if (LocalMonster.NumModifier != nullptr)
        {
            LocalMonster.CurrentNumModifier = int32(QuantityRange * LocalMonster.NumModifier.ReturnModifierFunction(PlayerCount));
        }
        else
        {
            LocalMonster.CurrentNumModifier = QuantityRange;
        }

        if (LocalMonster.CountMethod == ECountMethod::WithWeigth)
        {
            //int32 LocalCount = int32(LocalTotalCapacity / LocalMonster.MonsterWeigth);
            int32 LocalCount = Math::IntegerDivisionTrunc(LocalTotalCapacity, LocalMonster.MonsterWeigth);
            if (LocalCount < 1)
            {
                LocalCount = 1;
            }
            LocalMonster.SpawnKeepTimes.SetNum(LocalCount);
        }
        else
        {
            LocalMonster.SpawnKeepTimes.SetNum(LocalMonster.CurrentNumModifier);
        }
        float32 LocalSpawnKeepTime = LocalMonster.SpawnKeepTime > 0.0f ? LocalMonster.SpawnKeepTime : OtherSpawnKeepTime;
        for (int32 Index = 0; Index < LocalMonster.SpawnKeepTimes.Num(); Index++)
        {
            LocalMonster.SpawnKeepTimes[Index] = Math::RandRange(0.0f, LocalSpawnKeepTime);
        }
    }
 
    //--- 重置有关操作

    bool TestUpdateTotalCapacity(FNeonAIProcessMonsterGroupTableRow& LocalMonsterGroup, FNeonAIProcessMonster& LocalMonster, bool bUpdateValue)
    {
        int32 LocalTotalCapacity = LocalMonsterGroup.TotalCapacityNow + LocalMonster.MonsterWeigth;
        if (LocalTotalCapacity <= LocalMonsterGroup.TotalCapacity)
        {
            if (bUpdateValue)
            {
                LocalMonsterGroup.TotalCapacityNow = LocalTotalCapacity;
            }
            Verbose("[lvzx] ANeonAIProcessPOIActor::TestUpdateTotalCapacity ActorId=" + ActorId 
            + " bUpdateValue=" + bUpdateValue 
            + " LocalMonsterGroup.TotalCapacityNow/TotalCapacity=" + LocalMonsterGroup.TotalCapacityNow + "/" + LocalMonsterGroup.TotalCapacity
            + " Actor=" + this);
            return true;
        }
        return false;
    }

    bool TestUpdateTotalCapacity(FNeonAIProcessFlowTableRow& LocalFlow, FNeonAIProcessMonster& LocalMonster, bool bUpdateValue)
    {
        int32 LocalTotalCapacity = LocalFlow.TotalCapacityNow + LocalMonster.MonsterWeigth;
        if (LocalTotalCapacity <= LocalFlow.TotalCapacity)
        {
            if (bUpdateValue)
            {
                LocalFlow.TotalCapacityNow = LocalTotalCapacity;
            }
            Verbose("[lvzx] ANeonAIProcessPOIActor::TestUpdateTotalCapacity ActorId=" + ActorId 
            + " bUpdateValue=" + bUpdateValue 
            + " LocalFlow.TotalCapacityNow/TotalCapacity=" + LocalFlow.TotalCapacityNow + "/" + LocalFlow.TotalCapacity
            + " Actor=" + this);
            return true;
        }
        return false;
    }

    bool TestUpdateTotalCapacity(FNeonAIProcessMonster& LocalMonster, bool bUpdateValue)
    {
        int32 LocalTotalCapacity = TotalCapacityNow + LocalMonster.MonsterWeigth;
        if (LocalTotalCapacity <= TotalCapacity)
        {
            if (bUpdateValue)
            {
                TotalCapacityNow = LocalTotalCapacity;
                if (LocalTotalCapacity >= TotalCapacity)
                {
                    return false; 
                }
            }
            Verbose("[lvzx] ANeonAIProcessPOIActor::TestUpdateTotalCapacity ActorId=" + ActorId 
            + " bUpdateValue=" + bUpdateValue 
            + " POIActor.TotalCapacityNow/TotalCapacity=" + TotalCapacityNow + "/" + TotalCapacity
            + " Actor=" + this);
            return true;
        }
        return false;
    }

    bool TestUpdateTotalCapacityAll(FNeonAIProcessFlowTableRow& LocalFlow, FNeonAIProcessMonsterGroupTableRow& LocalMonsterGroup, FNeonAIProcessMonster& LocalMonster, bool bUpdateValue)
    {
        bool bIsCanChange = true;
        if(bUpdateValue)
        {
            bIsCanChange = TestUpdateTotalCapacity(LocalMonsterGroup, LocalMonster, false);
            if(bIsCanChange)
            {
                bIsCanChange = TestUpdateTotalCapacity(LocalFlow, LocalMonster, false);
            }
            if(bIsCanChange)
            {
                bIsCanChange = TestUpdateTotalCapacity(LocalMonster, false);
            }
        }
        if(bIsCanChange)
        {
            return TestUpdateTotalCapacity(LocalMonsterGroup, LocalMonster, bUpdateValue) && TestUpdateTotalCapacity(LocalFlow, LocalMonster, bUpdateValue) && TestUpdateTotalCapacity(LocalMonster, bUpdateValue);
        }
        return false;
    }

    UFUNCTION()
    void OnSpawnedAIDeadUpdateTotalCapacity(ACharacter Character)
    {
        //如果ProcessData回收有关结构的引用全都被回收的
        //无有效数据或无权限
        if (!IsValid(ProcessData) || !HasAuthority() || !IsValid(Character))
        {
            return;
        }
        //这里的代码非常危险，随时崩溃的， 无法判断指针是否被回收，后续需要更正
        FOnCharacterDeathParam LocalValue;
        if(DeadTotalCapacity.RemoveAndCopyValue(Character, LocalValue))
        {
            FNeonAIProcessFlowTableRow& LocalFlowPtr = ProcessData.FlowObjects[LocalValue.SelectFlowTableRowIndex];
            FNeonAIProcessWaveTableRow& LocalWavePtr = LocalFlowPtr.WaveObjects[LocalValue.CacheWaveTableRowNameIndex];
            FNeonAIProcessEntryTableRow& LocalEntryPtr = LocalWavePtr.EntryObjects[LocalValue.SelectEntryTableRowIndex];
            FNeonAIProcessMonsterGroupTableRow& LocalMonsterGroupPtr = LocalEntryPtr.CacheMonsterGroupObjects[LocalValue.SelectMonsterGroupTableRowIndex];
            int32 LocalMonsterWeigth = LocalValue.SelectMonsterWeigth;

            this.TotalCapacityNow = Math::Max(this.TotalCapacityNow - LocalMonsterWeigth, 0);
            LocalFlowPtr.TotalCapacityNow = Math::Max(LocalFlowPtr.TotalCapacityNow - LocalMonsterWeigth, 0);
            LocalMonsterGroupPtr.TotalCapacityNow = Math::Max(LocalMonsterGroupPtr.TotalCapacityNow - LocalMonsterWeigth, 0);

            Verbose("[lvzx] ANeonAIProcessPOIActor::OnSpawnedAIDeadUpdateTotalCapacity ActorId=" + ActorId
            + " TotalCapacityNow/TotalCapacity=" + TotalCapacityNow + "/" +TotalCapacity 
            + " LocalFlowPtr.TotalCapacityNow/TotalCapacity=" + LocalFlowPtr.TotalCapacityNow + "/" + LocalFlowPtr.TotalCapacity
            + " LocalMonsterGroupPtr.TotalCapacityNow/TotalCapacity=" + LocalMonsterGroupPtr.TotalCapacityNow + "/" + LocalMonsterGroupPtr.TotalCapacity
            + " DeadTotalCapacity=" + DeadTotalCapacity.Num()
            + " Actor=" + this);
        }
    }

    UFUNCTION()
    void OnAICharacterDestroy(AActor Character)
    {
        OnSpawnedAIDeadUpdateTotalCapacity(Cast<ACharacter>(Character));
    }
    
    void DealTrackableProcessPOI(float32 DeltaTime)
    {
        if (DeltaTime < 0)
        {
            //无有效数据或无权限
            if (!IsValid(ProcessData) || !HasAuthority())
            {
                return;
            }
            ProcessData.DelayTimeNow = ProcessData.DelayTime;
        }
        else
        {
            if (!IsActive() || this.bIsPause)//现阶段可以在这里判断暂停, 根据逻辑需要调整到下面
            {
                return;
            }

            //无有效数据或无权限
            if (!IsValid(ProcessData) || !HasAuthority())
            {
                return;
            }

            CurrentTime += DeltaTime;

            if (CurrentTime <= this.DelayTime)
            {
                return;
            }

            //当前DA配置表暂停(方便策划单独调戏DA用)
            if (!ProcessData.bIsActive)
            {
                return;
            }

            //延迟到了才执行
            //if (ProcessData->DelayTimeNow >= 0)
            //{
            //	ProcessData->DelayTimeNow -= DeltaTime;
            //	if (ProcessData->DelayTimeNow < 0)
            //	{
            //		//ProcessData->DelayTimeNow = ProcessData->DelayTime;
            //	}
            //	else
            //	{
            //		return;
            //	}
            //}	
            if (!NeonAISpawn::UpdateTickTimePassed(DeltaTime, ProcessData.DelayTimeNow))
            {
                return;
            }
        }
        
        int32 FlowObjectsLength = ProcessData.FlowObjects.Num();
        for (int32 Index = 0; Index < FlowObjectsLength; Index++)
        {
            FNeonAIProcessFlowTableRow& LocalFlow = ProcessData.FlowObjects[Index];
            //const FNeonAIProcessFlowTableRow& LocalFlowSrc = ProcessDataSrc.FlowObjects[Index];
            if(!LocalFlow.bIsActive)
            {
                continue;
            }

            if (!NeonAISpawn::UpdateTickTimePassed(DeltaTime, LocalFlow.DelayTimeNow))
            {
                continue;
            }

            if (!NeonAISpawn::UpdateTickTimePassed(DeltaTime, LocalFlow.LoopIntervalNow))
            {
                continue;
            }

            bool bLocalTimeOver = false;
            if (LocalFlow.WaveObjects.IsValidIndex(LocalFlow.CacheWaveTableRowNameIndex))
            {
                FNeonAIProcessWaveTableRow& LocalWave = LocalFlow.WaveObjects[LocalFlow.CacheWaveTableRowNameIndex];
                //const FNeonAIProcessWaveTableRow& LocalWaveSrc = LocalFlowSrc.WaveObjects[LocalFlow.CacheWaveTableRowNameIndex];
                //看看wave的时间到了没,到了再次随机
                if (!NeonAISpawn::UpdateTickTimePassed(DeltaTime, LocalWave.CurrentDelayTimeModifier) )
                {
                    continue;
                }
                if(NeonAISpawn::UpdateTickTime(DeltaTime, LocalWave.CurrentSpawnDelayTimeModifier))
                {
                    if (LocalWave.EntryObjects.IsValidIndex(LocalWave.SelectEntryTableRowIndex))
                    {
                        FNeonAIProcessEntryTableRow& LocalEntry = LocalWave.EntryObjects[LocalWave.SelectEntryTableRowIndex];
                        //const FNeonAIProcessEntryTableRow& LocalEntrySrc = LocalWaveSrc.EntryObjects[LocalWave.SelectEntryTableRowIndex];
                   
                        ResetCurrentProcessEntry(LocalEntry);
                        bLocalTimeOver = true; 
                        
                        Verbose("[lvzx] ANeonAIProcessPOIActor::DealTrackableProcessPOI ActorId=" + ActorId + "Re Select Entry !");
                    }
                }
            }
            else
            {
                bLocalTimeOver = true;//第一次没有数据必须初始化
            }
            if(bLocalTimeOver)
            {
                switch (LocalFlow.RunSelectType)
                {
                case ESelectGroupType::Random:
                {
                    if (LocalFlow.RunSelectCountNow > 0)
                    {
                        LocalFlow.RunSelectCountNow = LocalFlow.RunSelectCountNow - 1;

                        //if (LocalFlow.CacheWaveTableRowNames.Num() != LocalFlow->GetRowMap().Num())
                        //{
                        //	NA_LOG(Log, TEXT("[lvzx] Count Difference! LocalFlow.CacheWaveTableRowNames.Num() != LocalFlows->GetRowMap().Num()"));
                        //}
                        if (!LocalFlow.WaveObjects.IsEmpty())
                        {
                            int32 LocalRandomWaveIndex = 0;	
                            if (LocalFlow.WaveObjects.Num() > 1)
                            {
                                float TestGeneratingWeight = Math::FRand();
                                for (; LocalRandomWaveIndex < LocalFlow.WaveObjects.Num(); LocalRandomWaveIndex++)
                                {
                                    const FNeonAIProcessWaveTableRow& LocalWave = LocalFlow.WaveObjects[LocalRandomWaveIndex];
                                    float LocalGeneratingWeight = LocalWave.WaveWeightPercent;//LocalWave.WaveWeight / LocalFlow.AllWeightWeight;
                                    //verify(LocalGeneratingWeight <= 1);
                                    if (LocalGeneratingWeight > 1)
                                    {
                                        Error("[lvzx] ANeonAISpawnPOIActor::DealTrackableProcessPOI Wave LocalGeneratingWeight > 1 : " + LocalGeneratingWeight);
                                    }
                                    //符合权重百分比就刷怪
                                    if (LocalGeneratingWeight >= TestGeneratingWeight)
                                    {
                                        break;
                                    }
                                    else
                                    {
                                        TestGeneratingWeight = TestGeneratingWeight - LocalGeneratingWeight;
                                        Verbose("[lvzx] ANeonAISpawnPOIActor::DealTrackableProcessPOI Wave LocalGeneratingWeight : " + LocalGeneratingWeight);
                                    }
                                }
                            }
                            if (LocalFlow.WaveObjects.IsValidIndex(LocalRandomWaveIndex))
                            {
                                LocalFlow.CacheWaveTableRowNameIndex = LocalRandomWaveIndex;
                            }
                            else
                            {
                                LocalFlow.CacheWaveTableRowNameIndex = Math::RandHelper(LocalFlow.WaveObjects.Num());
                            }
                        }
                        
                        Verbose("[lvzx] ANeonAIProcessPOIActor::DealTrackableProcessPOI ActorId=" + ActorId + "Re Select Random=" + LocalFlow.CacheWaveTableRowNameIndex);
                    }
                    else
                    {
                        LocalFlow.CacheWaveTableRowNameIndex = -1;
                        
                        Verbose("[lvzx] ANeonAIProcessPOIActor::DealTrackableProcessPOI ActorId=" + ActorId + "Re Select Random End!");
                    }
                    break;
                }
                case ESelectGroupType::Order:
                {
                    if (LocalFlow.CacheWaveTableRowNameIndex < LocalFlow.WaveObjects.Num())
                    {
                        LocalFlow.CacheWaveTableRowNameIndex++;
                    }
                    Verbose("[lvzx] ANeonAIProcessPOIActor::DealTrackableProcessPOI ActorId=" + ActorId + "Re Select Order="+ LocalFlow.CacheWaveTableRowNameIndex + " Length=" + LocalFlow.WaveObjects.Num());
                    break;
                }
                case ESelectGroupType::Loop:
                {
                    LocalFlow.CacheWaveTableRowNameIndex = LocalFlow.CacheWaveTableRowNameIndex + 1;
                    if(LocalFlow.CacheWaveTableRowNameIndex >= LocalFlow.WaveObjects.Num())
                    {
                        LocalFlow.LoopIntervalNow = LocalFlow.LoopInterval;
                    }
                    LocalFlow.CacheWaveTableRowNameIndex = LocalFlow.CacheWaveTableRowNameIndex % LocalFlow.WaveObjects.Num();
                    
                    Verbose("[lvzx] ANeonAIProcessPOIActor::DealTrackableProcessPOI ActorId=" + ActorId + "Re Select Loop="+ LocalFlow.CacheWaveTableRowNameIndex + " Length=" + LocalFlow.WaveObjects.Num());
                    break;
                }
                }
                //初始化有关, 选定刷怪类型
                if (LocalFlow.WaveObjects.IsValidIndex(LocalFlow.CacheWaveTableRowNameIndex))
                {
                    FNeonAIProcessWaveTableRow& SelectWaveTableRow = LocalFlow.WaveObjects[LocalFlow.CacheWaveTableRowNameIndex];
                    FNeonAIProcessWaveTableRow& LocalWave = SelectWaveTableRow;
                    if (!LocalWave.EntryObjects.IsEmpty())
                    {
                        int32 LocalRandomEntryIndex = 0;	
                        if (LocalWave.EntryObjects.Num() > 1)
                        {
                            float TestGeneratingWeight = Math::FRand();
                            for (; LocalRandomEntryIndex < LocalWave.EntryObjects.Num(); LocalRandomEntryIndex++)
                            {
                                const FNeonAIProcessEntryTableRow& LocalEntry = LocalWave.EntryObjects[LocalRandomEntryIndex];
                                float LocalGeneratingWeight = LocalEntry.SpawnWeightPercent;//LocalEntry.SpawnWeight / LocalWave.AllEntryWeight;
                                //verify(LocalGeneratingWeight <= 1);
                                if (LocalGeneratingWeight > 1)
                                {
                                    Error("[lvzx] ANeonAISpawnPOIActor::DealTrackableProcessPOI Entry LocalGeneratingWeight > 1 : " + LocalGeneratingWeight);
                                }
                                //符合权重百分比就刷怪
                                if (LocalGeneratingWeight >= TestGeneratingWeight)
                                {
                                    break;
                                }
                                else
                                {
                                    TestGeneratingWeight = TestGeneratingWeight - LocalGeneratingWeight;
                                    Verbose("[lvzx] ANeonAISpawnPOIActor::DealTrackableProcessPOI Entry LocalGeneratingWeight : " + LocalGeneratingWeight);
                                }
                            }
                        }
                        if (LocalWave.EntryObjects.IsValidIndex(LocalRandomEntryIndex))
                        {
                            SelectWaveTableRow.SelectEntryTableRowIndex = LocalRandomEntryIndex;
                        }
                        else
                        {
                            SelectWaveTableRow.SelectEntryTableRowIndex = Math::RandHelper(SelectWaveTableRow.EntryObjects.Num());
                        }
                    }
                    
                    Verbose("[lvzx] ANeonAIProcessPOIActor::DealTrackableProcessPOI ActorId=" + ActorId + "CacheWaveTableRowNameIndex="+ LocalFlow.CacheWaveTableRowNameIndex);

                    if (SelectWaveTableRow.EntryObjects.IsValidIndex(SelectWaveTableRow.SelectEntryTableRowIndex))
                    {
                        FNeonAIProcessEntryTableRow& SelectEntryTableRow = SelectWaveTableRow.EntryObjects[SelectWaveTableRow.SelectEntryTableRowIndex];
                        
                        SelectEntryTableRow.SelectMonsterGroupTableRowIndex = Math::RandHelper(SelectEntryTableRow.CacheMonsterGroupObjects.Num());

                        if (SelectEntryTableRow.CacheMonsterGroupObjects.IsValidIndex(SelectEntryTableRow.SelectMonsterGroupTableRowIndex))
                        {
                            FNeonAIProcessMonsterGroupTableRow& SelectMonsterGroupTableRow = SelectEntryTableRow.CacheMonsterGroupObjects[SelectEntryTableRow.SelectMonsterGroupTableRowIndex];
                            
                            FNeonAIProcessEntryTableRow& LocalEntry = SelectEntryTableRow;
                            FNeonAIProcessMonsterGroupTableRow& LocalMonsterGroup = SelectMonsterGroupTableRow;
                            int32 LocalEntryModifierPlayerCount = 1;
                            for (FNeonAIProcessMonster& LocalMonster : LocalMonsterGroup.MonsterObjects)
                            {
                                int32 LocalTotalCapacityMax = Math::Min(LocalFlow.TotalCapacity, LocalMonsterGroup.TotalCapacity);
                                //LocalMonster.ResetCurrentState(/*LocalEntryTableRow.SpawnDelayTime,*/);
                                
                                // TArray<AActor> CurrentSpawnablesNotPtr;
                                // for(TObjectPtr<AActor> LocalActorPtr : LocalMonster.CurrentSpawnables)
                                // {
                                //     CurrentSpawnablesNotPtr.Add(LocalActorPtr);
                                // }
                                int32 LocalMonsterModifierPlayerCount = GetModifierPlayerCount(LocalMonster.CurrentSpawnables, ProcessData.SpawnWithPlayDistance);
                                UpdateCurrentModifierMonster(LocalMonster, LocalMonsterModifierPlayerCount, LocalTotalCapacityMax, LocalEntry.SpawnKeepTime);
                                LocalEntryModifierPlayerCount = Math::Max(LocalEntryModifierPlayerCount, LocalMonsterModifierPlayerCount);
                            }
                            UpdateCurrentModifierWave(SelectWaveTableRow, LocalEntryModifierPlayerCount);
                        }
                    }
                }
                else
                {
                    //LocalFlow.CacheWaveTableRowNameIndex = nullptr;
                }
            }
            if (LocalFlow.WaveObjects.IsValidIndex(LocalFlow.CacheWaveTableRowNameIndex))
            {
                FNeonAIProcessWaveTableRow& SelectWaveTableRow = LocalFlow.WaveObjects[LocalFlow.CacheWaveTableRowNameIndex];
                if (!NeonAISpawn::UpdateTickTimePassed(DeltaTime, SelectWaveTableRow.CurrentDelayTimeModifier) )
                {
                    continue;
                }
                //if (LocalTableRow.SelectWaveTableRow && LocalTableRow.SelectWaveTableRow->SelectEntryTableRow && LocalTableRow.SelectWaveTableRow->SelectEntryTableRow->SelectMonsterGroupTableRow)
                if(SelectWaveTableRow.EntryObjects.IsValidIndex(SelectWaveTableRow.SelectEntryTableRowIndex))
                {
                    FNeonAIProcessEntryTableRow& SelectEntryTableRow = SelectWaveTableRow.EntryObjects[SelectWaveTableRow.SelectEntryTableRowIndex];
                    if (SelectEntryTableRow.CacheMonsterGroupObjects.IsValidIndex(SelectEntryTableRow.SelectMonsterGroupTableRowIndex))
                    {
                        FNeonAIProcessMonsterGroupTableRow& SelectMonsterGroupTableRow = SelectEntryTableRow.CacheMonsterGroupObjects[SelectEntryTableRow.SelectMonsterGroupTableRowIndex];
                        DealTrackableProcessTableRow(DeltaTime, Index,LocalFlow, SelectWaveTableRow, SelectEntryTableRow, SelectMonsterGroupTableRow);
                    }
                }
            }
        }
    }

    bool ComputerGameplayTagContainerWithWeights(FGameplayTagContainerArray& LocalSpawnableTagContainers, FGameplayTagContainer& OutContainer)
    {
        LocalSpawnableTagContainers.AllSpawnableTagWeight = 0;
        for(FGameplayTagContainerWithWeight& LocalTag : LocalSpawnableTagContainers.SpawnableTagContainers)
        {
            LocalSpawnableTagContainers.AllSpawnableTagWeight += LocalTag.SpawnWeight;
        }
        if (!LocalSpawnableTagContainers.SpawnableTagContainers.IsEmpty())
        {
            int32 LocalRandomWaveIndex = 0;	
            if (LocalSpawnableTagContainers.SpawnableTagContainers.Num() > 1)
            {
                float TestGeneratingWeight = Math::FRand();
                for (; LocalRandomWaveIndex < LocalSpawnableTagContainers.SpawnableTagContainers.Num(); LocalRandomWaveIndex++)
                {
                    const FGameplayTagContainerWithWeight& LocalTag = LocalSpawnableTagContainers.SpawnableTagContainers[LocalRandomWaveIndex];
                    float LocalGeneratingWeight = LocalTag.SpawnWeight / LocalSpawnableTagContainers.AllSpawnableTagWeight;
                    //verify(LocalGeneratingWeight <= 1);
                    if (LocalGeneratingWeight > 1)
                    {
                        Error("[lvzx] ANeonAISpawnPOIActor::ComputerGameplayTagContainerWithWeights LocalGeneratingWeight > 1 : " + LocalGeneratingWeight);
                    }
                    //符合权重百分比就刷怪
                    if (LocalGeneratingWeight >= TestGeneratingWeight)
                    {
                        break;
                    }
                    else
                    {
                        TestGeneratingWeight = TestGeneratingWeight - LocalGeneratingWeight;
                        Verbose("[lvzx] ANeonAISpawnPOIActor::ComputerGameplayTagContainerWithWeights LocalGeneratingWeight : " + LocalGeneratingWeight);
                    }
                }
            }
            if (LocalSpawnableTagContainers.SpawnableTagContainers.IsValidIndex(LocalRandomWaveIndex))
            {
            }
            else
            {
                LocalRandomWaveIndex = Math::RandHelper(LocalSpawnableTagContainers.SpawnableTagContainers.Num());
            }
            OutContainer = LocalSpawnableTagContainers.SpawnableTagContainers[LocalRandomWaveIndex].SpawnableTags;
            return true;
        }
        return false;
    }

    void DealTrackableProcessTableRow(float32 DeltaTime, int32 FlowIndex, FNeonAIProcessFlowTableRow& LocalFlow, FNeonAIProcessWaveTableRow& SelectWaveTableRow, FNeonAIProcessEntryTableRow& LocalEntryTableRow, FNeonAIProcessMonsterGroupTableRow& LocalMonsterGroupTableRow)
    {
        bool AllMonsterResult = !LocalMonsterGroupTableRow.MonsterObjects.IsEmpty();

        for (FNeonAIProcessMonster& LocalMonster : LocalMonsterGroupTableRow.MonsterObjects)
        {
            bool bNewMonsterResult = false;//DealTrackableProcessTableRow(DeltaTime, LocalEntryTableRow, LocalMonsterGroupTableRow, LocalMonster);

            FNeonAISpawnResult Result;
            if (LocalMonster.CountMethod == ECountMethod::QuantityRange)
            {
                if (LocalMonster.CurrentNumModifier > 0)
                {
                    if (TestUpdateTotalCapacityAll(LocalFlow, LocalMonsterGroupTableRow, LocalMonster, false))
                    {
                        for(int32 Index = LocalMonster.SpawnKeepTimes.Num() - 1; Index >= 0; --Index)
                        {
                            if (NeonAISpawn::UpdateTickTimePassed(DeltaTime, LocalMonster.SpawnKeepTimes[Index]))
                            {
                                if (TestUpdateTotalCapacityAll(LocalFlow, LocalMonsterGroupTableRow, LocalMonster, false))
                                {
                                    Result = SpawnAIActorWithSpawnable(LocalEntryTableRow, LocalMonsterGroupTableRow, LocalMonster);
                                    if (Result.SpawnSuccess && Result.Pawn != nullptr)
                                    {
                                        LocalMonster.SpawnKeepTimes.RemoveAtSwap(Index);
                                        LocalMonster.CurrentNumModifier = LocalMonster.CurrentNumModifier - 1;
                                        if (!TestUpdateTotalCapacityAll(LocalFlow, LocalMonsterGroupTableRow, LocalMonster, true))
                                        {
                                            //刷满了
                                            break;
                                        }
                                        if (LocalMonster.CurrentNumModifier <= 0)
                                        {
                                            //数量不足了
                                            break;
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
            else if (LocalMonster.CountMethod == ECountMethod::WithWeigth)
            {
                if (TestUpdateTotalCapacityAll(LocalFlow, LocalMonsterGroupTableRow, LocalMonster, false))
                {
                    for(int32 Index = LocalMonster.SpawnKeepTimes.Num() - 1; Index >= 0; --Index)
                    {
                        //float32& It = LocalMonster.SpawnKeepTimes[Index];
                        if (NeonAISpawn::UpdateTickTimePassed(DeltaTime, LocalMonster.SpawnKeepTimes[Index]))
                        {
                            if (TestUpdateTotalCapacityAll(LocalFlow, LocalMonsterGroupTableRow, LocalMonster, false))
                            {
                                float32 TestGeneratingWeight = Math::FRand();
                                float32 LocalGeneratingWeight = LocalMonster.GeneratingWeight / LocalMonsterGroupTableRow.AllGeneratingWeight;
                                //verify(LocalGeneratingWeight <= 1);
                                if (LocalGeneratingWeight > 1)
                                {
                                    Error("[lvzx] ANeonAIProcessPOIActor::DealTrackableProcessTableRow LocalGeneratingWeight > 1 : " + LocalGeneratingWeight);
                                }
                                //符合权重百分比就刷怪
                                if (LocalGeneratingWeight >= TestGeneratingWeight)
                                {
                                    Result = SpawnAIActorWithSpawnable(LocalEntryTableRow, LocalMonsterGroupTableRow, LocalMonster);
                                    if (Result.SpawnSuccess && Result.Pawn != nullptr)
                                    {
                                        LocalMonster.SpawnKeepTimes.RemoveAtSwap(Index);
                                        //It.RemoveCurrentSwap();
                                        if (!TestUpdateTotalCapacityAll(LocalFlow, LocalMonsterGroupTableRow, LocalMonster, true))
                                        {
                                            //刷满了
                                            break;
                                        }
                                    }
                                }
                                else
                                {
                                    TestGeneratingWeight = TestGeneratingWeight - LocalGeneratingWeight;
                                    Verbose("[lvzx] ANeonAISpawnPOIActor::DealTrackableProcessTableRow LocalGeneratingWeight : " + LocalGeneratingWeight);
                                }
                            }
                        }
                    }
                }
            }
            if (Result.SpawnSuccess && Result.Pawn != nullptr)
            {
                //LocalMonster.ResetCurrentState(GetModifierPlayerCount(), /*LocalMonsterGroupTableRow.CurrentNumModifier, 0,*/ LocalEntryTableRow.SpawnKeepTime);
                //return true;

                ANeonAICharacter AICharacter = Cast<ANeonAICharacter>(Result.Pawn);
                if (AICharacter != nullptr)
                {
                    // FNeonAIProcessEntryTableRow LocalEntryPtr = &LocalEntryTableRow;
                    // const FNeonAIProcessMonsterGroupTableRow* LocalMonsterGroupPtr = &LocalMonsterGroupTableRow;
                    FOnCharacterDeathParam DeathParam;
                    DeathParam.SelectFlowTableRowIndex = FlowIndex;
                    DeathParam.CacheWaveTableRowNameIndex = LocalFlow.CacheWaveTableRowNameIndex;
                    DeathParam.SelectEntryTableRowIndex = SelectWaveTableRow.SelectEntryTableRowIndex;
                    DeathParam.SelectMonsterGroupTableRowIndex = LocalEntryTableRow.SelectMonsterGroupTableRowIndex;
                    DeathParam.SelectMonsterWeigth = LocalMonster.MonsterWeigth;
                    DeadTotalCapacity.Add(AICharacter, DeathParam);
                    AICharacter.OnCharacterDeath.AddUFunction(this, n"OnSpawnedAIDeadUpdateTotalCapacity");
                    AICharacter.OnDestroyed.AddUFunction(this, n"OnAICharacterDestroy");
                    
                    
                    Verbose("[lvzx] ANeonAIProcessPOIActor::DealTrackableProcessTableRow SpawnAIActorMonster ActorId=" + ActorId 
                    + " FlowIndex="+ FlowIndex 
                    + " CacheWaveTableRowNameIndex="+ LocalFlow.CacheWaveTableRowNameIndex 
                    + " SelectEntryTableRowIndex="+ SelectWaveTableRow.SelectEntryTableRowIndex 
                    + " SelectMonsterGroupTableRowIndex="+ LocalEntryTableRow.SelectMonsterGroupTableRowIndex
                    + " SelectMonsterWeigth="+ LocalMonster.MonsterWeigth
                    + " Pawn=" + Result.Pawn
                    + " DeadTotalCapacity=" + DeadTotalCapacity.Num()
                    + " Actor=" + this
                    );
                    //FScriptDelegate Delegate;
                    //Delegate.
                    //Delegate.BindUFunction([this](ACharacter* Character) {
                    //	UE_LOG(LogTemp, Warning, TEXT("Lambda called with %d"), Param);
                    //	});
                    //AICharacter->OnCharacterDeath.Add(Delegate);
                }
            }

            AllMonsterResult = AllMonsterResult || bNewMonsterResult;
        }
        //刷出一只怪都算成功
        // if (DeltaTime > 0 && AllMonsterResult) 
        // {
        //     //LocalEntryTableRow.ResetCurrentState(GetModifierPlayerCount());
        // }
    }

    // void DealTrackableProcessWave(float DeltaTime, FNeonAIProcessWaveTableRow& LocalTableRow)
    // {
    //     //UDataTable* LocalTableRows = LocalTableRow.EntryTableRows;
    //     //if (!LocalTableRows || LocalTableRows->GetRowMap().IsEmpty() || ::StaticStruct<FNeonAIProcessEntryTableRow>() != LocalTableRows->RowStruct)
    //     //{
    //     //	return;
    //     //}
    // }

    // void DealTrackableProcessEntry(float DeltaTime, FNeonAIProcessEntryTableRow& LocalTableRow)
    // {
    //     //UDataTable* LocalTableRows = LocalTableRow.MonsterGroupTableRows;
    //     //if (!LocalTableRows || LocalTableRows->GetRowMap().IsEmpty() || ::StaticStruct<FNeonAIProcessMonsterGroupTableRow>() != LocalTableRows->RowStruct)
    //     //{
    //     //	return;
    //     //}
    // }

    
    FNeonAISpawnResult SpawnAIActorWithSpawnable(const FNeonAIProcessEntryTableRow& LocalEntry, const FNeonAIProcessMonsterGroupTableRow& LocalMonsterGroup, const FNeonAIProcessMonster& LocalMonster)
    {
        FNeonAISpawnResult Result;
        Verbose("[lvzx] ANeonAIProcessPOIActor::SpawnAIActorWithSpawnable LocalMonster=" + LocalMonster.MonsterType.GetTagName().ToString());
        if (!LocalMonster.CurrentSpawnables.IsEmpty())
        {
            int32 RandomIndex = Math::RandHelper(LocalMonster.CurrentSpawnables.Num());
            AActor RandomActor = LocalMonster.CurrentSpawnables[RandomIndex];
            if(RandomActor != nullptr)
            {
                ANeonAISpawnPoint LocalSpawnPoint = Cast<ANeonAISpawnPoint>(RandomActor);
                if (LocalSpawnPoint != nullptr)
                {
                    Result = DealTrackableSpawnPoints(LocalEntry, LocalMonster, LocalSpawnPoint);
                }
                else
                {
                    ANeonAISpawnArea LocalSpawnArea = Cast<ANeonAISpawnArea>(RandomActor);
                    if (LocalSpawnArea != nullptr)
                    {
                        Result = DealTrackableSpawnAreaes(LocalEntry, LocalMonster, LocalSpawnArea);
                    }
                    else
                    { 
                        ANeonAISpawnTroop LocalSpawnTroop = Cast<ANeonAISpawnTroop>(RandomActor);
                        if (LocalSpawnTroop != nullptr)
                        {
                            Result = DealTrackableSpawnTroop(LocalEntry, LocalMonster, LocalSpawnTroop);
                        }
                    }
                }
                
                if (LocalEntry.bHasEffect && Result.SpawnSuccess && Result.Pawn != nullptr)
                {
                    //CommonSpawnFeedDoUpdateFeedingCapacity(LocalMonster.CurrentSpawnables);
                    CommonSpawnFeedDoUpdateFeedingCapacity(RandomActor);
                }
            }
        }
        else
        {
            Log("[lvzx] ANeonAIProcessPOIActor::SpawnAIActorWithSpawnable CurrentSpawnables is Empty! LocalMonster=" + LocalMonster.MonsterType.GetTagName().ToString());
        }
        return Result;
    }


    FNeonAISpawnResult DealTrackableSpawnPoints(const FNeonAIProcessEntryTableRow& LocalEntry, const FNeonAIProcessMonster& LocalProcessMonster, ANeonAISpawnPoint SpawnPoint)
    {
        FNeonAISpawnResult Result;

        //const TArray<TWeakObjectPtr<ANeonAISpawnPoint>>& LocalSpawnPoints = LocalProcessMonster.CurrentSpawnPoints;

        //int32 PointsLength = LocalSpawnPoints.Num();
        //if (PointsLength)
        //{
            //int32 RandomPointIndex = FMath::RandHelper(PointsLength);

            //ANeonAISpawnPoint* SpawnPoint = LocalSpawnPoints[RandomPointIndex].Get();
            if (SpawnPoint != nullptr)
            {
                if (SpawnPoint.K2_IsActive())
                {
                    FNavAgentProperties AgentProperties;
                    if (AISpawnSubsystem != nullptr)
                    {
                        AgentProperties = AISpawnSubsystem.GetNavAgentPropertiesRefBySpawnTag(LocalProcessMonster.MonsterType);
                    }
                    FTransform RandomTransform = SpawnPoint.GetActorTransform();
                    //const FAIActorData& LocalActorData = LocalSpawnData.ActorData;
                    RandomTransform.SetLocation(SpawnPoint.GetSpawnRandomLocationOffset(AgentProperties));
                    RandomTransform.SetRotation(FQuat(SpawnPoint.GetSpawnRandomDeflection()));
                    Result = SpawnAIActor(LocalEntry, LocalProcessMonster, RandomTransform, SpawnPoint);
                }
                else
                {
                    //NA_LOG(Log, TEXT("[lvzx] ANeonAIProcessPOIActor::DealTrackableSpawnPoints Execute_IsActive failed!"));
                }
            }
        //}
        return Result;
    }

    FNeonAISpawnResult DealTrackableSpawnAreaes(const FNeonAIProcessEntryTableRow& LocalEntry, const FNeonAIProcessMonster& LocalProcessMonster, ANeonAISpawnArea SpawnVolume)
    {
        FNeonAISpawnResult Result;

        //const TArray<TWeakObjectPtr<ANeonAISpawnArea>>& LocalSpawnAreaes = LocalProcessMonster.CurrentSpawnAreaes;

        //if (!LocalSpawnAreaes.IsEmpty())
        //{
            /*UNavigationSystemV1* NavSystem = UNavigationSystemV1::GetCurrent(World);
            if (NavSystem)//在区域计算了
            {*/
            //int32 RandomAreaIndex = FMath::RandHelper(LocalSpawnAreaes.Num());
            //ANeonAISpawnArea* SpawnVolume = LocalSpawnAreaes[RandomAreaIndex].Get();
            if (SpawnVolume != nullptr)
            {
                if (SpawnVolume.K2_IsActive()/* || SpawnVolume->IsActive()*/)
                {
                    FVector OutValidPoints = SpawnVolume.GetActorLocation();

                    FNavAgentProperties AgentProperties;
                    if (AISpawnSubsystem != nullptr)
                    {
                        AgentProperties = AISpawnSubsystem.GetNavAgentPropertiesRefBySpawnTag(LocalProcessMonster.MonsterType);
                    }

                    FRotator Rotation(0.0f, Math::RandRange(0.0f, 360.0f), 0.0f);
                    FTransform RandomTransform(Rotation, OutValidPoints);
                    if (SpawnVolume.GetAreaValidRandomPoints(OutValidPoints, AgentProperties))
                    {
                        //导航检测成功用里面的值，否则用外面就是盒子本身的最大边界位置随机
                    }
                    RandomTransform.SetLocation(OutValidPoints);
                    Result = SpawnAIActor(LocalEntry, LocalProcessMonster, RandomTransform, SpawnVolume);
                }
                else
                {
                    Log("[lvzx] ANeonAIProcessPOIActor::DealTrackableSpawnAreaes Execute_IsActive failed!");
                }
            }
            /*}*/
        //}

        return Result;
    }

    FNeonAISpawnResult DealTrackableSpawnTroop(const FNeonAIProcessEntryTableRow& LocalEntry, const FNeonAIProcessMonster& LocalProcessMonster, ANeonAISpawnTroop SpawnTroop)
    {
        FNeonAISpawnResult Result;

        //const TArray<TObjectPtr<ANeonAISpawnTroop>>& LocalSpawnTroops =
        //	LocalActorData.SpawnInTroops.IsEmpty() ? (LocalEntryState->CurrentSpawnTroops.IsEmpty() ? this->CurrentSpawnTroops : LocalEntryState->CurrentSpawnTroops) : LocalActorData.CurrentSpawnTroops;

        //if (!LocalSpawnTroops.IsEmpty())
        //{
        //	int32 RandomTroopIndex = FMath::RandHelper(LocalSpawnTroops.Num());
        //	ANeonAISpawnTroop* SpawnTroop = LocalSpawnTroops[RandomTroopIndex];
            if (SpawnTroop != nullptr)
            {
                if (SpawnTroop.K2_IsActive())
                {
                    FTransform FirstTransform = SpawnTroop.GetPathLocation(0);
                    FVector RandomOffset = FirstTransform.GetLocation() + SpawnTroop.GetRandomOffsetLocation();
                    FirstTransform.SetLocation(RandomOffset);
                    Result = SpawnAIActor(LocalEntry, LocalProcessMonster, FirstTransform, SpawnTroop);
                    if (Result.SpawnSuccess && Result.Pawn != nullptr)
                    {
                        //Result.Pawn->SetOwner(SpawnTroop);
                        //SpawnTroop->GetAllChildActors();
                        ANeonAICharacter AICharacter = Cast<ANeonAICharacter>(Result.Pawn);
                        if (AICharacter != nullptr)
                        {
                            //SpawnTroop->AddAICharacter(Result.Pawn); //2025.5.8 改为组件挂在POI信息
                            ////AICharacter.OnCharacterDeath.AddUFunction(SpawnTroop, n"OnSpawnedAIDead");
                        }
                    }
                }
                else
                {
                    Log("[lvzx] ANeonAIProcessPOIActor::DealTrackableSpawnTroop Execute_IsActive failed!");
                }
            }
        //}

        return Result;
    }

    FNeonAISpawnResult SpawnAIActor(const FNeonAIProcessEntryTableRow& LocalEntry, const FNeonAIProcessMonster& LocalProcessMonster, const FTransform& Transform, AActor Spawnable)
    {
        FNeonAISpawnResult Result;
        if (AISpawnSubsystem != nullptr)
        {
            FGameplayTag OverrideTag;
            const UNeonAIBehaviorSettings BehaviorSettings = UNeonAIBehaviorSettings.GetDefaultObject();
            if (BehaviorSettings != nullptr)
            {
                if (LocalEntry.Behavior == EBehavior::MoveToArea)
                {
                    OverrideTag = BehaviorSettings.BehaviorPatrolToAreaTag;
                }
                else if(LocalEntry.Behavior == EBehavior::ForceFight)
                {
                    OverrideTag = BehaviorSettings.BehaviorForceCombatTag;
                }
                else if (LocalEntry.Behavior == EBehavior::ForceCombat)
                {
                    OverrideTag = BehaviorSettings.BehaviorForceCombatTag;
                }
                else if (LocalEntry.Behavior == EBehavior::Custom)
                {
                    OverrideTag = LocalEntry.OverrideBehavior;
                }
            }
            Result = AISpawnSubsystem.SpawnAI(LocalProcessMonster.MonsterType, Transform, /*LocalProcessMonster.AIModifier, */OverrideTag);
            if (Result.SpawnSuccess && Result.Pawn != nullptr)
            {
                //给POI生成的怪物增加标记
                UNeonAIPOIActorComponent POIActorComponent = UNeonAIPOIActorComponent::Create(Result.Pawn, FName("POIActorComponent"));
                //Cast<UNeonAIPOIActorComponent>(NewObject(Result.PawnResult.Pawn, UNeonAIPOIActorComponent.Get(), FName("POIActorComponent")));
                //checkf(POIActorComponent, TEXT("[lvzx] POIActorComponent is null pointer!"));
                if (POIActorComponent != nullptr)
                {
                    POIActorComponent.POIActor = this;
                    POIActorComponent.EntryState = nullptr;
                    POIActorComponent.ProcessPOI = ProcessData;
                    POIActorComponent.SpawnableActorObject = Spawnable;
                    POIActorComponent.POIActor = this;
                    //POIActorComponent.RegisterComponent();
                }

                if (LocalEntry.Behavior == EBehavior::MoveToArea)
                {
                    /*
                    if (LocalEntry.MoveToPatrolComponentClass.IsValid() && !Result.Pawn.GetComponentByClass(UNeonAIFlexPatrolComponent.Get()))
                    {
                        LocalEntry.MoveToPatrolComponentClass.LoadAsync(FOnSoftClassLoaded(n"OnLoadedMoveToPatrolComponent"));
                        UNeonAIFlexPatrolComponent FlexPatrolComponent = NewObject(Result.Pawn, LocalEntry.MoveToPatrolComponentClass.Get(), FName("NeonAIFlexPatrolComponent"));
                        if (FlexPatrolComponent)
                        {
                            //FlexPatrolComponent->RegisterComponent();
                        }
                    }
                    */
                }
            }
        }
        return Result;
    }

    UFUNCTION()
	void OnLoadedMoveToPatrolComponent(UObject LoadedObject)
	{
    }

    

    AScriptNeonAIProcessPOIActor()
    {
#if EDITOR
        CheckAssets_Internal(true);
#endif // EDITOR
    }

#if EDITOR

	// UFUNCTION(BlueprintOverride)
	// void ConstructionScript()
	// {
    //     if(IsEditable())
    //     {
    //         CheckAssets(true);
    //     }
	// }

	UFUNCTION(BlueprintOverride)
	FGameplayTagContainer CheckAssets(bool IsPostLoad)
	{
        return CheckAssets_Internal(IsPostLoad);
    }

    FGameplayTagContainer CheckAssets_Internal(bool IsPostLoad)
	{
        FGameplayTagContainer AllReferenceSpawnableTags;

        bool bIsSelectedNew = false;//IsSelectedInEditor();
        if (!bIsSelectedNew)
        {
            CurrentDifficultyLevel = EGameDifficultyLevel::None;
        }

        for (const auto& LocalProcessDataPair : DifficultyProcessDatas)
        {
            if (CurrentDifficultyLevel != EGameDifficultyLevel::None && CurrentDifficultyLevel != LocalProcessDataPair.GetKey())
            {
                continue;
            }
            UScriptNeonAIProcessPOI LocalProcessData = LocalProcessDataPair.GetValue();
            if (LocalProcessData != nullptr)
            {
                //LocalProcessData->ResetCurrentState(this);
                for (FNeonAIProcessFlowTableRow& LocalFlow : LocalProcessData.FlowObjects)
                {
                    AllReferenceSpawnableTags.AppendTags(LocalFlow.SpawnableTags);
                    for (FNeonAIProcessWaveTableRow& LocalWave : LocalFlow.WaveObjects)
                    {
                        AllReferenceSpawnableTags.AppendTags(LocalWave.SpawnableTags);
                        for (FNeonAIProcessEntryTableRow& LocalEntry : LocalWave.EntryObjects)
                        {
                            AllReferenceSpawnableTags.AppendTags(LocalEntry.SpawnableTags);
                            for (FNeonAIProcessMonsterGroupTableRow& LocalMonsterGroup : LocalEntry.CacheMonsterGroupObjects)
                            {
                                AllReferenceSpawnableTags.AppendTags(LocalMonsterGroup.SpawnableTags);
                                for (const FNeonAIProcessMonster& LocalMonster : LocalMonsterGroup.MonsterObjects)
                                {
                                    AllReferenceSpawnableTags.AppendTags(LocalMonster.SpawnableTags);
                                }
                            }
                        }
                    }
                }
            }
        }

        return AllReferenceSpawnableTags;
	}

#endif EDITOR
}

