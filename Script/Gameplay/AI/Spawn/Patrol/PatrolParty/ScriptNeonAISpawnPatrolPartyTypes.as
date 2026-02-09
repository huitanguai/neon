

USTRUCT()
struct FPatrolPartyData //: public FTableRowBase
{

	//UPROPERTY(EditAnywhere, BlueprintReadWrite)
	//TArray<FPatrolSpawnData> PatrolSpawnDatas;

	//概率权重的映射
	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName="随机选权重", meta = (ClampMin = "1", UIMin = "1"))
	float32 PatrolSelectgWeight = 1;

	UPROPERTY(VisibleAnywhere, Transient, DisplayName="----预估百分比", meta=(Units="%"))
    float32 PatrolSelectWeightPercent = 0;

    // UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName="怪物映射", meta=(RowType = "/Script/Angelscript.NeonAIProcessMonsterGroupTableRow"))//
	// FDataTableRowHandle MonsterGroupHandles;

	// UPROPERTY(VisibleAnywhere, BlueprintReadWrite, DisplayName="怪物映射参考值", Meta=(EditCondition=false))
	// FNeonAIProcessMonsterGroupTableRow MonsterGroupByHandleObjects;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName="怪物模板映射", Meta = (RowType = "/Script/Angelscript.POIGeneralTableRow"))
	FDataTableRowHandle Template;

    //only for show use data get from Template
    UPROPERTY(VisibleAnywhere, BlueprintReadWrite, DisplayName = "模板信息", Meta = (EditCondition = true, EditConditionHides))
	TArray<FPOIEntry> EntryList;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    int32 LevelOffset = 0;

	//UPROPERTY(EditAnywhere, BlueprintReadWrite)
};


UCLASS(Abstract, DefaultToInstanced, EditInlineNew)
class UScriptNeonAISpawnPatrolPartyData : UNeonAISpawnPatrolPartyData
{
	//是否开启调试，生成怪物就会有球球
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bIsDebug;

	//基础热力值
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "热力值", DisplayName = "基础热力值")
	float BaseHeatValue = .0f;

	//热力值阈值
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "热力值", DisplayName = "热力值阈值, 热力值增长到>=此值 触发刷怪")
	float MaxHeatValue = 60.0f;

	//热力值增长基础速度 单位/秒
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "热力值", DisplayName = "热力值基础增速， 单位秒")
	float HeatValueIncreaseSpeed = 1.0f;

	//怪物数据，每一个序列代表是每队玩家数量的怪物组，怪物组的Data内能多组怪物随机
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FPatrolPartyData> PatrolDatas;

	//身边有大距离内的玩家不能生成
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float32 IgnoreAnyPlayerDistance = 1000;

	//游荡到玩家身边的偏移
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float32 PatrolPositionOffset = 100;

	//小于两个玩家的间隔距离为一队
	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "玩家打组距离")
	float32 PlayerDistanceInterval = 1000;

	//出怪密集度半径
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "1", UIMin = "1"))
	float32 SpawnMonsterRadius = 500;

	//生成距离最小值
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "1", UIMin = "1"))
	float32 DistanceFromPlayersMin = 5000;

	//生成距离最大值
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "1", UIMin = "1"))
	float32 DistanceFromPlayersMax = 5100;

    float32 _DistanceFromPlayersMin, _DistanceFromPlayersMax;

    float32 PatrolSelectgWeightAll = 0;

    void ResetMonsterGroupByHandleObjects()
    {
        float32 AllGeneratingWeight = 0;
        for(FPatrolPartyData& PatrolData : PatrolDatas)
        {
            //PatrolData.MonsterGroupByHandleObjects.Reset();
            AllGeneratingWeight = AllGeneratingWeight + PatrolData.PatrolSelectgWeight;

            FPOIGeneralTableRow LocalGeneralTableRow;
            if (!PatrolData.Template.GetRow(LocalGeneralTableRow))
            {
                Warning("UScriptNeonAISpawnPatrolData.ResetMonsterGroupByHandleObjects Failed to get template row from data table");
                continue;
            }

            // 清空现有 EntryList
            PatrolData.EntryList.Reset();

            // 复制数据表行中的 EntryList
            for (int32 i = 0; i < LocalGeneralTableRow.EntryList.Num(); i++)
            {
                LocalGeneralTableRow.EntryList[i].NumRange.EnsureValid();
                LocalGeneralTableRow.EntryList[i].SpawnKeepTime.EnsureValid();
                PatrolData.EntryList.Add(LocalGeneralTableRow.EntryList[i]);
            }
        }
        PatrolSelectgWeightAll = AllGeneratingWeight;
        for(FPatrolPartyData& PatrolData : PatrolDatas)
        {
            PatrolData.PatrolSelectWeightPercent = PatrolData.PatrolSelectgWeight * 100 / AllGeneratingWeight;
        }
    }

#if EDITOR
	UFUNCTION(BlueprintOverride)
	void OnPostEditChangeProperty()
	{
        ResetMonsterGroupByHandleObjects();
        NeonAISpawn::CheckAndFixFloatValue(_DistanceFromPlayersMin, DistanceFromPlayersMin, _DistanceFromPlayersMax, DistanceFromPlayersMax);

		SpawnMonsterRadius = Math::Min(SpawnMonsterRadius, DistanceFromPlayersMax - DistanceFromPlayersMin);
	}
#endif // EDITOR
}

UCLASS(Abstract)
class UScriptNeonAISpawnPatrolSettingData : UNeonAISpawnPatrolPartySettingData
{

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Instanced, NoClear)
	TMap<EGameDifficultyLevel, UScriptNeonAISpawnPatrolPartyData> SpawnPatrolDatas;
}

struct FOnPatrolCharacterDeathParam
{
    //UPROPERTY(VisibleInstanceOnly, Transient, BlueprintReadWrite)
    int32 PatrolDataIndex;
    //int32 MonsterWeigth;
	FVector PatrolPartyLocation;
}
