delegate void FPCGInitDelegate();
delegate void FPCGCompleteDelegate();

struct FPostPOISpawnInfo
{
    int32 POI_ID = 0;

    int32 TaskID = 0; // 为0则不是任务POI。

    FVector Position = FVector::ZeroVector;

    float YawRotation = 0.f;

    float Radius = 0.f;

    FName PointName = NAME_None;

    TArray<FGameplayTag> POITags;
}

struct FPOIArray
{
    TArray<FPostPOISpawnInfo> Array;
}

class UNeonPCGSpawnSubsystem : UScriptWorldSubsystem
{
    // 静态数据初始化完成。
    bool bPCGInit = false;

    FPCGInitDelegate PCGInitDelegate;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config")
	int GlobalSeed = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config")
	int32 ModeMapDifficultID = -1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config")
	UPCGLevelGlobalConfig LevelGlobalConfig;


    // PCG地图生成完成（模拟动态生成）。
    bool bPCGComplete = false;

    FPCGCompleteDelegate PCGCompleteDelegate;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Process")
	TMap<int32, FPOIArray> AllPOIProcessInfo;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Process")
    TMap<int32, FInt32ArrayStruct> AllTaskID2POIID;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Process")
	int32 TaskLineID = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Process")
	TSet<int32> AllMainTaskID;

	UPROPERTY(BlueprintReadOnly, Category = "Process")
	TSet<int32> AllLeaveTaskID;


    private ANeonAISpawnLevelActor PCGLevelActor;

    FGameplayTag GetMonsterThemeTag()
    {
        if (!LevelGlobalConfig.IsNull_() && !LevelGlobalConfig.PCGMapConfig.IsNull_())
        {
            FGameplayTagContainer InTags = LevelGlobalConfig.PCGMapConfig.MonsterThemeTags;

            int32 TagCount = InTags.Num();
            if (TagCount > 0)
            {
                float32 RandomValue = ScatterUtil::Rand01Seed(GlobalSeed);
                int32 RandomIndex = int32(RandomValue * TagCount);
                
                if (RandomIndex >= TagCount)
                    RandomIndex = TagCount - 1;

                Log("UNeonPCGSpawnSubsystem::GetMonsterThemeTag With Seed:"  + GlobalSeed + " TagCount:"  + TagCount + " RandomIndex:" + RandomIndex + " GameplayTag:" + InTags.GameplayTags[RandomIndex]);
                return InTags.GameplayTags[RandomIndex];
            }
        }

        Warning("UNeonPCGSpawnSubsystem::GetMonsterThemeTag failed check LevelGlobalConfig PCGMapConfig PCGMapTags");
        return FGameplayTag();
    }

    void RegisterPCGLevelActor(ANeonAISpawnLevelActor InActor)
    {
        if (!IsValid(InActor))
        {
            Error("UNeonPCGSpawnSubsystem::RegisterPCGLevelActor if (!IsValid(InActor))");
            return;
        }

        PCGLevelActor               = InActor;
        GlobalSeed                  = PCGLevelActor.GlobalSeed;
        ModeMapDifficultID          = PCGLevelActor.ModeMapDifficultID;
        UPointScatterMgr::Get().GetPCGLevelGlobalConfig(ModeMapDifficultID, LevelGlobalConfig);

        bPCGInit                    = true;
        PCGInitDelegate.ExecuteIfBound();

        // 模拟后续动态生成，应该绑定ANeonAISpawnLevelActor生成完毕回调。
        OnPCGSpawnComplete();
    }

    void OnPCGSpawnComplete()
    {
        if (!IsValid(PCGLevelActor))
        {
            Error("UNeonPCGSpawnSubsystem::OnPCGSpawnComplete if (!IsValid(PCGLevelActor))");
            return;
        }

        AllTaskID2POIID             = PCGLevelActor.AllTaskID2POIID;
        TaskLineID                  = PCGLevelActor.TaskLineID;
        AllMainTaskID               = PCGLevelActor.AllMainTaskID;
        AllLeaveTaskID              = PCGLevelActor.AllLeaveTaskID;

        for (auto ScatterPOI : PCGLevelActor.PointStream)
        {
            FPostPOISpawnInfo Temp;
            FPOIInfo POIInfo;
            if (!UPointScatterMgr::Get().FindPOIInfo(FName(String::Conv_IntToString(ScatterPOI.POI_ID)),POIInfo))
            {
                Error(f"UNeonPCGSpawnSubsystem::OnPCGSpawnComplete Can't Find Row From DT_AllPOIInfo That POIID is {String::Conv_IntToString(ScatterPOI.POI_ID)}");
                continue;
            }

            Temp.POI_ID             = ScatterPOI.POI_ID;
            Temp.TaskID             = POIInfo.TaskID;
            Temp.Position           = ScatterPOI.Position;
            Temp.YawRotation        = ScatterPOI.YawRotation;
            Temp.Radius             = POIInfo.NetRadius;
            Temp.PointName          = FName(POIInfo.POIName.ToString());
            Temp.POITags            = ScatterPOI.POITags;

            AllPOIProcessInfo.FindOrAdd(Temp.POI_ID).Array.Add(Temp);
        }

        Log(f"UNeonPCGSpawnSubsystem::OnPCGSpawnComplete PCGSpawnComplete With Seed {String::Conv_IntToString(GlobalSeed)} And ModeMapDifficultID {String::Conv_IntToString(ModeMapDifficultID)}");

        bPCGComplete                = true;
        PCGCompleteDelegate.ExecuteIfBound();
    }
}
