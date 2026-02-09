USTRUCT(Blueprintable)
struct FFloatIntervalAS
{
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interval", meta = (ClampMin = "0"))
    float Min = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interval", meta = (ClampMin = "0"))
    float Max = 1.0f;

    // 缓存的随机值
    UPROPERTY(NotVisible, Transient)
    float Random = -1.0f;

    UPROPERTY(NotVisible, Transient)
    int32 RandomInt = -1;

    FFloatIntervalAS() {}
    FFloatIntervalAS(float InMin, float InMax)
    {
        Min = InMin;
        Max = InMax;
    }

    void RandomValue()
    {
        if(Random < 0.f)
        {
            Random = Math::RandRange(Min, Max);
            RandomInt = Math::FloorToInt(Random);
        }
    }

    /** 生成随机值（并缓存到 Random） */
    float GetRandomValue()
    {
        RandomValue();
        return Random;
    }

    int32 GetRandomIntValue()
    {
        RandomValue();
        return RandomInt;
    }

    float GetLerpValue(float Alpha) const
    {
        return Math::Lerp(Min, Max, Alpha);
    }

    bool Contains(float Value) const
    {
        return (Value >= Min && Value <= Max);
    }

    float Clamp(float Value) const
    {
        return Math::Clamp(Value, Min, Max);
    }

    float GetLength() const
    {
        return Max - Min;
    }

    bool IsValid() const
    {
        return Min <= Max;
    }

    void EnsureValid()
    {
        if (Min > Max)
        {
            float Temp = Min;
            Min = Max;
            Max = Temp;
            Error("Interval values swapped to maintain Min <= Max");
        }
    }

    bool AboveZero()
    {
        RandomValue();
        return Random > 0.f;
    }
};

USTRUCT(Blueprintable)
struct FOnCharacterDeathPOIParam
{
    UPROPERTY(VisibleInstanceOnly, Transient, BlueprintReadWrite)
    FGameplayTag MonsterType;
    
    UPROPERTY(VisibleInstanceOnly, Transient, BlueprintReadWrite)
    int32 CapacityValue;
};

UENUM()
enum EBehavior 
{
	Nothing				UMETA(DisplayName = "Nothing"),
	MoveToArea			UMETA(DisplayName = "MoveToArea"),
	MoveBySpline        UMETA(DisplayName = "MoveBySpline"),
	ForceFight			UMETA(DisplayName = "ForceFight"),
	ForceCombat			UMETA(DisplayName = "ForceCombat"),

	Custom		UMETA(DisplayName = "Custom"),
};

USTRUCT()
struct FGameplayTagContainerWithWeight
{
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float32 SpawnWeight = 1;

	UPROPERTY(VisibleAnywhere, Transient, DisplayName="百分比", meta=(Units="%"))
	float32 SpawnWeightPercent = 0.f;

	//生成点Actor
	UPROPERTY(EditAnywhere, BlueprintReadWrite,meta = (Categories = "Quest,Spawn"))
	FGameplayTagContainer SpawnableTags;
};

USTRUCT()
struct FGameplayTagContainerArray
{
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
    TArray<FGameplayTagContainerWithWeight> SpawnableTagContainers;

    float32 AllSpawnableTagWeight = 0;
};

UENUM()
enum EPOISelectGroupType
{
    //顺序
	Order = 0				UMETA(DisplayName = "Order"),
	//循环
	Loop = 1				UMETA(DisplayName = "Loop"),
};

USTRUCT(Blueprintable)
struct FPOIGeneralTableRow
{
    UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "模板描述")
	FText Desc;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "模板条目")
	TArray<FPOIEntry> EntryList;
};

USTRUCT(Blueprintable)
struct FPOIEntry
{
    UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName="怪物类型",meta = (Categories = "AI.Type"))
	FGameplayTag MonsterType;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName="数量区间")
	FFloatIntervalAS NumRange(10,10);

    //持续时间：平均生成完怪物总时间
	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName="生成时间")
	FFloatIntervalAS SpawnKeepTime(0.2,2.f);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName="条目生成间隔")
	float32 SpawnIntervalTime = 2.f;

    //DT表中不需要配置此项 Wave中配置不会被DT表中覆盖
    UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "怪物出生点", meta = (Categories = "Quest,Spawn"))
    FGameplayTagContainerArray SpawnableTags;
};

USTRUCT(Blueprintable)
struct FPOIWave
{
    UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName="模板", Meta = (RowType = "/Script/Angelscript.POIGeneralTableRow"))
	FDataTableRowHandle Template;

    //only for show use data get from Template
    UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "模板信息", Meta = (EditCondition = true, EditConditionHides))
	TArray<FPOIEntry> EntryList;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName="波次间隔时间")
	float32 WaveIntervalTime = 2.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    int32 LevelOffset = 0;

    //Entry没配用wave出生点配置
    UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "怪物出生点",meta = (Categories = "Quest,Spawn"))
	FGameplayTagContainerArray SpawnableTags;
};

USTRUCT(Blueprintable)
struct FPOIFlow
{
    UPROPERTY(EditAnywhere, BlueprintReadOnly, DisplayName="阶段ID")
	FName FlowName = n"0";

	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "是否激活")
	bool bIsActive = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName="波次激活顺序")
	EPOISelectGroupType RunSelectType = EPOISelectGroupType::Order;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName="Loop间隔", Meta = (EditCondition = "RunSelectType == EPOISelectGroupType::Loop", EditConditionHides))
	FFloatIntervalAS LoopInterval(2.f,2.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName="Loop容量", Meta = (EditCondition = "RunSelectType == EPOISelectGroupType::Loop", EditConditionHides))
	int32 LoopCapacity = 100;

    //怪物生成 Wave | 数组
	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "波次")
	TArray<FPOIWave> WaveList;
};

UCLASS(Blueprintable)
class UScriptAIProcessPOI : UNeonAIProcessPOI
{
	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "是否激活")
	bool bIsActive = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName="怪物初始行为")
	EBehavior Behavior = EBehavior::ForceFight;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "冒烟特效")
	bool bHasEffect = true;

	// 领地ID 
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (GameplayTagFilter = "AI.Territory.ID"))
	FGameplayTag TerritoryID;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "阶段")
	TArray<FPOIFlow> FlowList;
    
    UScriptAIProcessPOI()
    {
#if EDITOR
        CheckAssets_Internal();
#endif
    }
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
#if EDITOR
    UFUNCTION(BlueprintOverride)
    void CheckAssets()
    {
        CheckAssets_Internal();
    }
    void CheckAssets_Internal()
    {
        for (FPOIFlow& LocalFlow : FlowList)
        {
            LocalFlow.LoopInterval.EnsureValid();
            if(LocalFlow.FlowName.IsNone())
            {
                LocalFlow.FlowName = n"0";
            }
            if(LocalFlow.RunSelectType == EPOISelectGroupType::Loop && LocalFlow.WaveList.Num() > 1)
            {
                Error("FlowName:" + LocalFlow.FlowName + " WaveList:" +  LocalFlow.WaveList.Num() + " loop WaveList > 1");
                FString Msg = "FlowName:" + LocalFlow.FlowName + " WaveList:" +  LocalFlow.WaveList.Num() + " loop WaveList > 1";
                FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Msg)); // NT, Editor
                return;
            }
        	for (FPOIWave& LocalWave : LocalFlow.WaveList)
        	{
                CheckGameplayTagContainer(LocalWave.SpawnableTags);
                if(LocalWave.Template.IsNull())
                {
                    Warning("Template is null in FPOIWave");
                    return;
                }
                FPOIGeneralTableRow LocalGeneralTableRow;
                if (!LocalWave.Template.GetRow(LocalGeneralTableRow))
                {
                    Warning("Failed to get template row from data table");
                    return;
                }

                TArray<FGameplayTagContainerArray> SavedSpawnableTags;
                SavedSpawnableTags.SetNum(LocalWave.EntryList.Num());
                for (int32 iTag = 0; iTag < LocalWave.EntryList.Num(); ++iTag)
                {
                    SavedSpawnableTags[iTag] = LocalWave.EntryList[iTag].SpawnableTags;
                    CheckGameplayTagContainer(SavedSpawnableTags[iTag]);
                }

                // 清空现有 EntryList
                LocalWave.EntryList.Reset();
                // 复制数据表行中的 EntryList
                for (int32 i = 0; i < LocalGeneralTableRow.EntryList.Num(); i++)
                {
                    FPOIEntry& TableEntry = LocalGeneralTableRow.EntryList[i];
                    TableEntry.NumRange.EnsureValid();
                    TableEntry.SpawnKeepTime.EnsureValid();
                    if (i < SavedSpawnableTags.Num())
                    {
                        TableEntry.SpawnableTags = SavedSpawnableTags[i];
                    }
                    LocalWave.EntryList.Add(TableEntry);
                }
            }
        }
    }
#endif
};
