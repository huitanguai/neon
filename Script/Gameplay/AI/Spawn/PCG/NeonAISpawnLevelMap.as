UCLASS(Abstract)
class ANeonAISpawnLevelInstance : AScriptNeonAISpawnLevelInstance
{
}

// ============================================================================
// Config structs
// ============================================================================
struct FPCGPOITabInfo
{
    UPROPERTY()
    int32 Id = -1;

    UPROPERTY()
    FString Name = "";

	UPROPERTY()
    FString Tag = "";


	UPROPERTY()
    float X = 0.0;

	UPROPERTY()
    float Y = 0.0;

	UPROPERTY()
    float Z = 0.0;

	UPROPERTY()
    float Pitch = 0.0;

	UPROPERTY()
    float Yaw = 0.0;

   	UPROPERTY()
    float Roll = 0.0;
}

struct FScatterPOIInfo
{
	UPROPERTY()
	FScatterPoint ScatterPoint; // PointScatterLibrary.h 定义的结构体

	UPROPERTY()
	FPOIInfo POIInfo; // NeonGame\Task\TaskStateTreeType.h defined
}

USTRUCT()
struct FPCGSpawnInfo
{
	TArray<FPCGPOITabInfo> POISpawnList = TArray<FPCGPOITabInfo>();
	void Empty()
	{
		POISpawnList.Empty();
	};

	void Add(FPCGPOITabInfo a)
	{
		POISpawnList.Add(a);
	}
};

USTRUCT()
struct FPCGScatterSpawnInfo
{
	TArray<FScatterPOIInfo> POISpawnList = TArray<FScatterPOIInfo>();
	void Empty()
	{
		POISpawnList.Empty();
	};

	void Add(FScatterPOIInfo a)
	{
		POISpawnList.Add(a);
	}
};

const int MAX_LEVEL_NUM = 6;

ELevelInstanceHierachy StringToEnum(const FString& EnumString)
{
    TMap<FString, ELevelInstanceHierachy> EnumMap;
	EnumMap.Add("XXL", ELevelInstanceHierachy::XXLlevel);      
    EnumMap.Add("XL", ELevelInstanceHierachy::XLlevel);
    EnumMap.Add("L", ELevelInstanceHierachy::Llevel);
    EnumMap.Add("M", ELevelInstanceHierachy::Mlevel);
    EnumMap.Add("S", ELevelInstanceHierachy::Slevel);
    EnumMap.Add("XS", ELevelInstanceHierachy::XSlevel);
	ELevelInstanceHierachy FoundValue = ELevelInstanceHierachy::XXLlevel;
	EnumMap.Find(EnumString, FoundValue);
	return FoundValue;
}

UCLASS(Abstract, DefaultToInstanced, EditInlineNew)
class UNeonAISpawnMapData : UPrimaryDataAsset
{
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Spawn, Meta = (DisplayName="关卡模板"))
	TSubclassOf<ANeonAISpawnLevelInstance> LevelMapInst;// = ANeonAISpawnLevelInstance.Get()

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Spawn, Meta = (NoCreate, DisplayName="覆盖模板的关卡", DisableLevelInstancePropertyOverride))
    TSoftObjectPtr<UWorld> LevelMap;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Spawn, Meta = (NoCreate, DisplayName="POI地形Patch"))
    TSoftObjectPtr<UTexture2D> POILandscapePatch;

	//UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Spawn, Meta = (NoCreate, DisplayName="POI地形缩放"))
    FVector POILandscapePatchScale = FVector(1.0, 1.0, 1.0); //固定

	//UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Spawn, Meta = (NoCreate, DisplayName="POI地形PatchZ轴偏移"))
    float POILandscape_PatchZOffset = 0;

	//UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Spawn, Meta = (NoCreate, DisplayName="POI地形_Zero in Encoding"))
    float POILandscape_ZeroInEncoding = .5; //固定

	//UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Spawn, Meta = (NoCreate, DisplayName="POI地形_WorldSpaceEncodingScale"))
    float POILandscape_WorldSpaceEncodingScale = 10200; //固定

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Spawn, Meta = (NoCreate, DisplayName="POI真实尺寸半径"))
    float POILandscape_NetRadius = 10000; //poi的真实尺寸。在等级一样的情况下，poi越小，则让fall off也就是衔接区域越大，取得更加真实的地形融合效果。

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Spawn, Meta = (NoCreate, DisplayName="POI等级"))
	ELevelInstanceHierachy LevelInstanceHierachy;

}

UCLASS(Abstract)
class UNeonAISpawnLevelData : UScriptNeonAISpawnLevelData
{

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Instanced, EditInline, Category = Spawn, Meta = (DisplayName="关卡设置"))
	TMap<FString, UNeonAISpawnMapData> LevelMaps;

	TArray<int> POILandscape_UnscaledPatchCovergeArray;
	TArray<float> POILandscape_PriorityArray;
}

// ============================================================================
// Main
// ============================================================================
UCLASS(Abstract)
class ANeonAISpawnLevelActor : AScriptNeonAISpawnLevelActor
{
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn")
    UNeonAISpawnLevelData CurrentSpawnLevelData;
	
	//当前运行的难度
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Spawn")
	EGameDifficultyLevel CurrentDifficultyLevel;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config")
	int GlobalSeed = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config")
	int32 ModeMapDifficultID = -1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config")
	UPCGLevelGlobalConfig LevelGlobalConfig;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Process")
	TArray<FScatterPoint> PointStream;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Process")
    TMap<int32, FInt32ArrayStruct> AllTaskID2POIID; // 任务ID -> POIID 列表	

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Process")
	int32 TaskLineID = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Process")
	TSet<int32> AllMainTaskID;

	UPROPERTY(BlueprintReadOnly, Category = "Process")
	TSet<int32> AllLeaveTaskID;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	TMap<int32, TSubclassOf<AActor>> PostPOIPatch;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	TArray<FString> POILocationCSVPaths;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Spawn, Meta = (DisplayName="关卡模板"))
	TSubclassOf<ANeonAISpawnLevelInstance> LevelMapInst; 

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	TObjectPtr<AActor> BP_Scatter;

	// 按这里枚举刷ELevelInstanceHierachy.
	TArray< FPCGSpawnInfo> SpawnPOIList = TArray< FPCGSpawnInfo>();

	// ScatterUsing 
	TArray< FPCGScatterSpawnInfo> ScatterSpawnPOIList =  TArray< FPCGScatterSpawnInfo>();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn")
	UVoxelLevelInstanceTool VoxelLITool;

	int32 CurrentSpawnIndex = 0;

	UFUNCTION(BlueprintOverride)
	void PostInitializeComponents()
	{
		auto PCGSpawnSubsystem = UNeonPCGSpawnSubsystem::Get();
		if (IsValid(PCGSpawnSubsystem))
		{
			PCGSpawnSubsystem.RegisterPCGLevelActor(this);
		}
	}
	
	UFUNCTION(BlueprintOverride, CallInEditor)
	void SetGlobalSeed(int Seed)
	{
		GlobalSeed = Seed;
	}
	
	UFUNCTION(BlueprintOverride, CallInEditor)
	void SetModeMapDifficultID(int32 Difficulty)
	{
		ModeMapDifficultID = Difficulty;
	}

	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		if(HasAuthority())
		{
 			//LoadLevels();
		}	
	}
    
	UFUNCTION(BlueprintOverride)
	void EndPlay(EEndPlayReason EndPlayReason)
	{
	}
	
	UFUNCTION(BlueprintCallable, Category = "Scatter")
	TArray<int32> SelectPOI(UPCGMapScatterConfig PCGMapScatterConfig, TArray<FPOIInfo> AllSelectablePoints, int32 Seed)
	{
		TArray<int32> Result;
		TArray<int32> GlobalOccupiedUniqueIDs;

		AllTaskID2POIID.Empty();
		AllMainTaskID.Empty();
		AllLeaveTaskID.Empty();

		// --- [阶段 1: 初始化与资源摸底] ---
		Log(f"=== SelectPOI 深度调试模式 [开始] - Seed: {Seed} ===");
		
		if (!IsValid(PCGMapScatterConfig) || AllSelectablePoints.IsEmpty())
		{
			Error(f"SelectPOI: 基础输入无效 (Config或Points为空)");
			return Result;
		}

		// 统计地图原始资源分布
		TMap<FGameplayTag, int32> MapResourceStats;
		for (const auto& POI : AllSelectablePoints) 
		{
			MapResourceStats.FindOrAdd(POI.POITag)++;
		}
		Log(f"  [资源摸底] 地图总物理点数: {AllSelectablePoints.Num()}");
		for (auto It : MapResourceStats) 
		{  
			Log(f"    * {It.GetKey().ToString()}: {String::Conv_IntToString(It.GetValue())}个");
		}

		FRandomStream Stream(Seed);

		// --- [阶段 2: 任务链选择与主线占用锁定] ---
		TArray<FTaskLineDesc_ST> TaskLines;
		PCGMapScatterConfig.TaskLineGroup.GetRows(TaskLines);
		if (TaskLines.IsEmpty()) 
		{  
			Error(f"SelectPOI: 任务链配置表为空！"); 
			return Result;
		}

		TMap<int32, int32> TaskID2POIID;
		for (auto It : AllSelectablePoints) 
		{  
			if (It.TaskID > 0) 
			{
				TaskID2POIID.Add(It.TaskID, It.ID);
			}
		}

		int32 RandomTaskLineIndex = Stream.RandRange(0, TaskLines.Num() - 1);
		FTaskLineDesc_ST SelectedTaskLine = TaskLines[RandomTaskLineIndex];
		TaskLineID = SelectedTaskLine.ID;

		// 解析主线任务 (DependenceLine)
		for (auto It : SelectedTaskLine.DependenceLine)
		{
			TArray<FString> IDs; It.ParseIntoArray(IDs, ",", false);
			for (auto SID : IDs) 
			{
				int32 TID = Neon::AToI(SID);
				if (TaskID2POIID.Contains(TID)) 
				{  
					AllMainTaskID.Add(TID);
					int32 POIID = TaskID2POIID[TID];
					Result.Add(POIID);
					GlobalOccupiedUniqueIDs.Add(POIID);
					AllTaskID2POIID.FindOrAdd(TID).Int32Array.Add(POIID);
				}
			}
		}
		// 解析撤离点 (EndTask)
		for (auto TID : SelectedTaskLine.EndTask)
		{
			if (TaskID2POIID.Contains(TID)) 
			{  
				AllMainTaskID.Add(TID); 
				AllLeaveTaskID.Add(TID);
				int32 POIID = TaskID2POIID[TID];
				Result.Add(POIID);
				GlobalOccupiedUniqueIDs.Add(POIID);
				AllTaskID2POIID.FindOrAdd(TID).Int32Array.Add(POIID);
			}
		}
		int32 TaskResultCount = Result.Num();
		Log(f"  [任务链] 选中索引: {RandomTaskLineIndex}, 锁定物理点: {TaskResultCount}");

		// --- [阶段 3: 配置预处理与层级审计] ---
		TArray<FTagAndCount> SortedConfigs;
		TMap<FGameplayTag, int32> RemainingQuotas;
		TMap<FGameplayTag, int32> InitialQuotas;

		for (auto& Config : PCGMapScatterConfig.GameplayPOITagAndCount)
		{
			if (Config.SpawnPointTag.IsValid() && Config.Count > 0)
			{
				SortedConfigs.Add(Config);
				RemainingQuotas.Add(Config.SpawnPointTag, Config.Count);
				InitialQuotas.Add(Config.SpawnPointTag, Config.Count);
			}
		}

		// 审计：子父配额冲突预警
		for (const auto& ParentItem : SortedConfigs)
		{
			int32 DirectChildrenSum = 0;
			for (const auto& ChildItem : SortedConfigs)
			{
				if (ChildItem.SpawnPointTag != ParentItem.SpawnPointTag && ChildItem.SpawnPointTag.MatchesTag(ParentItem.SpawnPointTag))
				{
					if (ChildItem.SpawnPointTag.RequestDirectParent() == ParentItem.SpawnPointTag)
					{
						DirectChildrenSum += ChildItem.Count;
					}	
				}
			}
			if (DirectChildrenSum > ParentItem.Count)
			{
				Warning(f"SelectPOI [配额预警]: 父Tag {ParentItem.SpawnPointTag.ToString()}({ParentItem.Count}) < 子级配额总和({DirectChildrenSum})。");
			}
		}

		// 深度优先排序 (叶子优先)，确保具体配置先抢占名额
		UPointScatterLibrary::Get().SortTagAndCountArray(SortedConfigs, true);

		// --- [阶段 4: 核心采样循环] ---
        Log(f"  [采样开始]");
        for (const auto& Config : SortedConfigs)
        {
            FGameplayTag TargetTag = Config.SpawnPointTag;
            
            // A. 筛选候选池
            TArray<FPOIInfo> Candidates;
            for (const auto& POI : AllSelectablePoints)
            {
                // 筛选逻辑：不匹配标签 OR 已被全局占用 -> 跳过
                if (!POI.POITag.MatchesTag(TargetTag))
				{
					continue;
				}

				// 如果是需要唯一的点且已被占用，则剔除
				if (GlobalOccupiedUniqueIDs.Contains(POI.ID))
				{
					continue;
				}

                Candidates.Add(POI);
            }

            Log(f"    >>> 处理 [{TargetTag.ToString()}] (目标:{Config.Count}, 候选:{Candidates.Num()})");

            if (Candidates.IsEmpty()) 
			{
				continue;
			}

            // B. 洗牌
            for (int32 i = Candidates.Num() - 1; i > 0; i--) 
			{  
				Candidates.Swap(i, Stream.RandRange(0, i));
			}

            int32 SelectedForTag = 0;
            int32 CurrentIndex = 0;

            // C. 采样循环
            while (SelectedForTag < Config.Count && !Candidates.IsEmpty() && IsQuotaAvailable(TargetTag, RemainingQuotas))
            {
                int32 SafeIndex = CurrentIndex % Candidates.Num();
                const FPOIInfo& Picked = Candidates[SafeIndex];

                bool bIsNonRepeatable = false;
				// 如果是需要唯一的点且已被占用，则剔除
				for (auto NonRepeatableTag : PCGMapScatterConfig.NonRepeatablePOITags)
				{
					if (Picked.POITag.MatchesTag(NonRepeatableTag))
					{
						bIsNonRepeatable = true;
						break;
					}
				}

                // 执行添加
                Result.Add(Picked.ID);
                SelectedForTag++;
				if (Picked.TaskID > 0)
				{
					AllTaskID2POIID.FindOrAdd(Picked.TaskID).Int32Array.Add(Picked.ID);
				}

                // 扣减层级配额
                FGameplayTagContainer Ancestors = TargetTag.GetGameplayTagParents();
                for (const FGameplayTag& PTag : Ancestors.GameplayTags)
                {
                    if (RemainingQuotas.Contains(PTag)) 
					{
						RemainingQuotas[PTag]--;
					}
                }

                if (bIsNonRepeatable)
                {
                    GlobalOccupiedUniqueIDs.Add(Picked.ID);
                    Candidates.RemoveAtSwap(SafeIndex);
                }
                else
                {
                    CurrentIndex++;
                }
            }
        }

		Modify();

		// --- [阶段 5: 结果汇总汇总] ---
		int32 GameplayCount = Result.Num() - TaskResultCount;
		TArray<FString> IDStrings; 
		for(int ID : Result)
		{
			IDStrings.Add(String::Conv_IntToString(ID));
		}

		FString IDResultString = String::JoinStringArray(IDStrings,",");
		Log(f"=== SelectPOI 执行汇总 ===");
		Log(f"  > 总数: {Result.Num()} (主线: {TaskResultCount}, 散布: {GameplayCount})");
		Log(f"  > 序列: [{IDResultString}]");
		Log(f"=== SelectPOI [结束] ===");

		return Result;
	}

    /** 检查指定标签及其在配置中定义的祖先是否仍有配额 */
    bool IsQuotaAvailable(const FGameplayTag& TargetTag, const TMap<FGameplayTag, int32>& RemainingQuotas) const
    {
        // 1. 检查当前标签是否有余量
        if (RemainingQuotas[TargetTag] <= 0)
        {
            return false;
        }

        // 2. 检查所有父级标签
        FGameplayTagContainer Parents = TargetTag.GetGameplayTagParents();
        for (const FGameplayTag& ParentTag : Parents.GameplayTags)
        {
            // 只有当父级标签出现在配置列表中时，才受其配额限制
            if (RemainingQuotas.Contains(ParentTag) && RemainingQuotas[ParentTag] <= 0)
            {
                return false;
            }
        }

        return true;
    }

	UFUNCTION(BlueprintOverride, CallInEditor)
	void SetPOILocationCSVPath(const FString& CSVPath)
	{
		POILocationCSVPaths.Add(CSVPath);
		FString CSVPathGood = CSVPath.Replace("_POIlocation_bad", "_POIlocation_good");
		POILocationCSVPaths.Add(CSVPathGood);
	}

	UFUNCTION(BlueprintOverride, CallInEditor)
	void SpawnLevels()
	{	
		//------------------ 清理旧的 ------------------	
		#if EDITOR
		{
			TArray<AActor> OutActors;
			Gameplay::GetAllActorsOfClass(ANeonAISpawnLevelInstance.Get(), OutActors);
			for(AActor LocalOldLevelInstance : OutActors)
			{
				LocalOldLevelInstance.DestroyActor();
			}

			Gameplay::GetAllActorsWithTag(FName("POIPatch"), OutActors);
			for(AActor POIPatch : OutActors)
			{
				POIPatch.DestroyActor();
			}
		}
		#endif

        CurrentDifficultyLevel = Neon::GetGameDifficultyLevel();
		UWorld LocalWorld = GetWorld();
		if (LocalWorld == nullptr)
		{
			return;
		}

		if(CurrentSpawnLevelData == nullptr)
		{
			return;
		}

		//637m	378m	315m	165m	93m	 46m
		CurrentSpawnLevelData.POILandscape_UnscaledPatchCovergeArray.Empty();
		CurrentSpawnLevelData.POILandscape_UnscaledPatchCovergeArray.Add(63700);
		CurrentSpawnLevelData.POILandscape_UnscaledPatchCovergeArray.Add(37800);
		CurrentSpawnLevelData.POILandscape_UnscaledPatchCovergeArray.Add(31500);
		CurrentSpawnLevelData.POILandscape_UnscaledPatchCovergeArray.Add(16500);
		CurrentSpawnLevelData.POILandscape_UnscaledPatchCovergeArray.Add(9300); 
		CurrentSpawnLevelData.POILandscape_UnscaledPatchCovergeArray.Add(4600);		

		//POILandscape_Priority = 1000; // XXL 1000; XL 1010, L 1020; M 1030; S 1040; xs 1050
		CurrentSpawnLevelData.POILandscape_PriorityArray.Empty();
		CurrentSpawnLevelData.POILandscape_PriorityArray.Add(1000);
		CurrentSpawnLevelData.POILandscape_PriorityArray.Add(1010);
		CurrentSpawnLevelData.POILandscape_PriorityArray.Add(1020);
		CurrentSpawnLevelData.POILandscape_PriorityArray.Add(1030);
		CurrentSpawnLevelData.POILandscape_PriorityArray.Add(1040);
		CurrentSpawnLevelData.POILandscape_PriorityArray.Add(1050);

		TArray<AActor> OutActors;
		Gameplay::GetAllActorsWithTag(FName("POIPlus"), OutActors);
		const int LocalMinCount = Math::Min(OutActors.Num(), CurrentSpawnLevelData.LevelMaps.Num());

		TArray<FPCGPOITabInfo> POIList = TArray<FPCGPOITabInfo>();

		FinalScatterPoint.Empty();
		GeneratePOIScatter();
		int POINum = FinalScatterPoint.Num();
		Print(f"{POINum = }");
		SpawnLevelsUsingScatter();
		Modify();

		ALyraWorldSettings LyraWorldSettings = Cast<ALyraWorldSettings>(LocalWorld.GetWorldSettings());
		if (LyraWorldSettings == nullptr)
		{
			return;
		}
		LyraWorldSettings.SetModeMapDifficultID(ModeMapDifficultID);

		return;
	}

	UFUNCTION(BlueprintOverride, CallInEditor)
	void SpawnSecondLevels()
	{
		if(CurrentSpawnIndex >= MAX_LEVEL_NUM)
		{
			return;
		}
		Print("SpawnSecondLevels");
		
		ProcessScatterPOILevelInstance(ScatterSpawnPOIList[CurrentSpawnIndex].POISpawnList);
		CurrentSpawnIndex = CurrentSpawnIndex + 1;
	
	}

	void ProcessScatterPOILevelInstance(TArray<FScatterPOIInfo> POIList)
	{
		int SpawnNum = POIList.Num();
		Print(f"{SpawnNum=} ProcessScatterPOILevelInstance");
		for(FScatterPOIInfo POIInfo: POIList)
		{
			FString POI_Name = POIInfo.POIInfo.POIName.ToString();
			int32 POI_ID = POIInfo.POIInfo.ID;
			FString POI_Label = FString::Format("%s_%d", POI_Name, POI_ID);
			ELevelInstanceHierachy LevelInstanceHierachy = POIInfo.POIInfo.Hierachy;

			FVector2D POILandscape_UnscaledPatchCoverge = FVector2D(CurrentSpawnLevelData.POILandscape_UnscaledPatchCovergeArray[LevelInstanceHierachy],
						CurrentSpawnLevelData.POILandscape_UnscaledPatchCovergeArray[LevelInstanceHierachy]);
						
			float POILandscape_Priority = CurrentSpawnLevelData.POILandscape_PriorityArray[LevelInstanceHierachy];
			FVector Location = POIInfo.ScatterPoint.Position;
			FCollisionQueryParams Params;
			float TotalHeight = 0;
			float TotalTrace = 0;
			float MinHeight = BIG_NUMBER;
			FVector MinZLocation = Location;

			// 根据绝对半径大小来打射线找合适的高度
			float NetRadius = POIInfo.POIInfo.NetRadius;

			const int32 SepNum = 12;
			for(int i = 0; i < SepNum; i++)
			{
				TArray<FHitResult> Hits;
				float Angle = 2.f * PI / 12 * i;
				FVector Length = FVector(Math::Sin(Angle), Math::Cos(Angle), 0) * NetRadius;
				FVector Start = Location + FVector(0, 0, 10000) + FVector(Math::Sin(Angle), Math::Cos(Angle), 0) * NetRadius;
				FVector End = Start + FVector(0, 0, -600000);
				
				if (System::LineTraceMultiByChannel(Hits, Start, End, ECollisionChannel::ECC_Visibility, Params))
				{
					int HitsNum = Hits.Num();
					for(auto & Hit : Hits)
					{
						FString HitName = Hit.GetActor().GetName().ToString();
						if(!HitName.StartsWith("Landscape"))
						{
							Print(f"{POI_Name=} {HitName=} {HitsNum=} Continue");
							continue;
						}
						FVector HitLocaltion = Hit.Location;
						TotalTrace += 1;
						TotalHeight += Hit.Location.Z;
						
						Print(f"{POI_Name=} {HitName=} {HitsNum=} {Start=} {End=} {Location=} {NetRadius=} {Length=} {HitLocaltion=}");
						MinHeight = Math::Min(Hit.Location.Z, MinHeight);
						if(Hit.Location.Z > MinZLocation.Z)
						{
							MinZLocation = Hit.Location;
						}
					}
				}	
			}
			// fallback 防/0
			if(TotalTrace == 0)
			{
				FHitResult Hit;
				FVector Start = Location + FVector(0, 0, 10000);
				FVector End = Start + FVector(0, 0, -60000);
				if (System::LineTraceSingleByChannel(Hit, Start, End, ECollisionChannel::ECC_Visibility, Params))
				{
					TotalTrace += 1;
					TotalHeight += Hit.Location.Z;
					MinHeight = Math::Min(Hit.Location.Z, MinHeight);
					if(Hit.Location.Z > MinZLocation.Z)
					{
						MinZLocation = Hit.Location;
					}
				}	
			}

			// Print(f"{POI_Name=}{MinHeight=}");
			float AvgHeight = TotalHeight / TotalTrace;
			Location = FVector(POIInfo.ScatterPoint.Position.X, POIInfo.ScatterPoint.Position.Y, AvgHeight);
			// Location = MinZLocation;
			FRotator Rotator = FRotator(0, POIInfo.ScatterPoint.YawRotation, 0);
			AActor LocalSpawnActor = SpawnActor(LevelMapInst, Location, Rotator, NAME_None, true);
			ANeonAISpawnLevelInstance LocalLevelInstance = Cast<ANeonAISpawnLevelInstance>(LocalSpawnActor);

			bool bLandscapePOI = POIInfo.ScatterPoint.Grades.Contains(7); // from point scattter library.cpp

			if(LocalLevelInstance != nullptr)
			{
			#if EDITOR
				{
					LocalLevelInstance.SetLevelMap(POIInfo.POIInfo.POISoftPtr);
					LocalLevelInstance.SetActorLabel(POI_Name);
					if(bLandscapePOI)
					{
						LocalLevelInstance.Tags.Add(FName("LandscapePOI"));
					}
				}
			#endif
				FinishSpawningActor(LocalLevelInstance);
			
			#if EDITOR
				// 修改LandscapePatch
				ULandscapeTexturePatch LandscapeTexturePatch = Cast<ULandscapeTexturePatch>(LocalLevelInstance.GetComponentByClass(ULandscapeTexturePatch.Get()));
				if(! POIInfo.POIInfo.POIHmap.IsValid())
				{
					auto _NoWarningTip = POIInfo.POIInfo.POIHmap.ToSoftObjectPath().TryLoad();
				}
				
				if(LandscapeTexturePatch != nullptr && POIInfo.POIInfo.POIHmap.IsValid())
				{
					Print(f"{POI_Name=} Find Landscape Patch");
					LandscapeTexturePatch.SetWorldScale3D(FVector(1.0, 1.0, 1.0));
					LandscapeTexturePatch.SetRelativeLocation(FVector(0, 0, 0));
					LandscapeTexturePatch.SetUnscaledCoverage(POILandscape_UnscaledPatchCoverge);
					FLandscapeTexturePatchEncodingSettings HeightEncodingSettings = LandscapeTexturePatch.HeightEncodingSettings;
					HeightEncodingSettings.ZeroInEncoding = 0.5;
					HeightEncodingSettings.WorldSpaceEncodingScale = 10200;
					LandscapeTexturePatch.SetHeightEncodingSettings(HeightEncodingSettings);


					float falloffFromNetRadius = CurrentSpawnLevelData.POILandscape_UnscaledPatchCovergeArray[LevelInstanceHierachy]/ 2.f - POIInfo.ScatterPoint.Radius;
					LandscapeTexturePatch.SetFalloff(falloffFromNetRadius);

					LandscapeTexturePatch.SetPriority(POILandscape_Priority);

					LandscapeTexturePatch.SetHeightTextureAsset(POIInfo.POIInfo.POIHmap.Get());
					Print("Test Name: "+ POIInfo.POIInfo.POIHmap.Get().GetName());	
				}
				
			#endif
			}

			// Post Patch ,  部分POI 有特殊逻辑， 比如Boss POI 的四根腿
			for( TMapIterator<int32, TSubclassOf<AActor>>& PostPOIPatchPair :PostPOIPatch)
			{
				
				if(POI_ID == PostPOIPatchPair.GetKey())
				{
					Print(f"{POI_ID=} xxxxxxxxxxx");
					Print(PostPOIPatchPair.GetValue().Get().GetName().ToString());
					AActor bp_actor = SpawnActor(PostPOIPatchPair.GetValue());
					bp_actor.AttachToActor(LocalSpawnActor,NAME_None,EAttachmentRule::KeepRelative);
					bp_actor.Tags.Add(FName("POIPatch"));
				}
			}
		}
	}

	UFUNCTION(CallInEditor)
	void CleanLevels()
	{
		#if EDITOR
		{
			TArray<AActor> OutActors;
			Gameplay::GetAllActorsOfClass(ANeonAISpawnLevelInstance.Get(), OutActors);
			for(AActor LocalOldLevelInstance : OutActors)
			{
				LocalOldLevelInstance.DestroyActor();
			}

			Gameplay::GetAllActorsWithTag(FName("POIPatch"), OutActors);
			for(AActor POIPatch : OutActors)
			{
				POIPatch.DestroyActor();
			}
		}
		#endif	
	}

	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaSeconds)
	{
	}

	void SpawnLevelsUsingScatter()
	{
		int POINum = FinalScatterPoint.Num();
		TArray<FPOIInfo> POIInfoList = TArray<FPOIInfo>();
		FString Path = "/NeonBaseGame/PCG/ToolsHoudini/DT_AllPOIInfo";
		UObject TempTableObject = LoadObject(this, Path);
		if(TempTableObject != nullptr)
		{
			UDataTable DataTable = Cast<UDataTable>(TempTableObject);
			DataTable.GetAllRows(POIInfoList);
		}

		ScatterSpawnPOIList.Empty();
		CurrentSpawnIndex = 0;
		// 按ELevelInstanceHierachy 这个顺序刷
		for(int i=0; i < MAX_LEVEL_NUM; i++)
		{
			ScatterSpawnPOIList.Add(FPCGScatterSpawnInfo());
			ScatterSpawnPOIList[i].Empty();
		}
		Print(f"{POINum=} SpawnLevelsUsingScatter! ");
		for(int i=0; i < POINum; i++)
		{
			int POI_ID = FinalScatterPoint[i].POI_ID;
			FPOIInfo POI_Info; 
			bool bFound = false;
			for(const FPOIInfo & Info : POIInfoList)
			{
				if(Info.ID == POI_ID)
				{
					POI_Info = Info;
					bFound = true;
					break;
				}
			}
			if(!bFound)
			{
				continue;
			}
			FString POI_Name = POI_Info.POIName.ToString();
			
			ELevelInstanceHierachy Level = POI_Info.Hierachy;

			FScatterPOIInfo ScatterPOIInfo;
			ScatterPOIInfo.ScatterPoint = FinalScatterPoint[i];
			ScatterPOIInfo.POIInfo = POI_Info;
			Print(f"{POI_Name=} {Level=} Found! ");
			ScatterSpawnPOIList[Level].Add(ScatterPOIInfo);

		}

		if(IsVoxelWorld())
		{
			VoxelLITool = NewObject(this,UVoxelLevelInstanceTool);
			VoxelLITool.Init(GetWorld(),ScatterSpawnPOIList,LevelMapInst,CurrentSpawnLevelData);
			VoxelLITool.Gen1_VoxelHeightMap();
		}
		else
		{
			ProcessScatterPOILevelInstance(ScatterSpawnPOIList[CurrentSpawnIndex].POISpawnList);
		}
		



		CurrentSpawnIndex = CurrentSpawnIndex + 1;
	}

	UFUNCTION(BlueprintEvent, CallInEditor)
	void GeneratePOIScatter()
	{
	}


// ============================================================================
// Weather/Fog/Sky Tools
// ============================================================================
	UFUNCTION(BlueprintEvent, CallInEditor, Category = "Tools")
	void Spawn1_Sky()
	{
		UWorld LocalWorld = GetWorld();
		if (LocalWorld == nullptr)
		{
			return;
		}
		if(IsValid(this.LevelGlobalConfig))
			SpawnSkyTool::Spawn(LocalWorld,this.LevelGlobalConfig,GlobalSeed);
		else
			SpawnSkyTool::Spawn(LocalWorld);
	}

	UFUNCTION(BlueprintEvent, CallInEditor, Category = "Tools")
	void Spawn2_Weather()
	{
		UWorld LocalWorld = GetWorld();
		if (LocalWorld == nullptr)
		{
			return;
		}
		if(IsValid(this.LevelGlobalConfig))
			SpawnWeatherTool::Spawn(LocalWorld,this.LevelGlobalConfig,GlobalSeed);
		else
			SpawnWeatherTool::Spawn(LocalWorld);
	}

	UFUNCTION(BlueprintEvent, CallInEditor, Category = "Tools")
	void Spawn3_Fog()
	{
		UWorld LocalWorld = GetWorld();
		if (LocalWorld == nullptr)
		{
			return;
		}
		if(IsValid(this.LevelGlobalConfig))
		{
			SpawnFogTool::Spawn(LocalWorld,this.LevelGlobalConfig,GlobalSeed);
		}
		else
		{
			SpawnFogTool::Spawn(LocalWorld);
		}
		
	}
    //--------------------
	UFUNCTION(BlueprintEvent)
	void Spawn_Sky(UPCGLevelGlobalConfig& PCGLevelGlobalConfig)
	{
		UWorld LocalWorld = GetWorld();
		if (LocalWorld == nullptr)
		{
			return;
		}
		SpawnSkyTool::Spawn(LocalWorld,PCGLevelGlobalConfig,GlobalSeed);
	}

	UFUNCTION(BlueprintEvent)
	void Spawn_Weather(UPCGLevelGlobalConfig& PCGLevelGlobalConfig)
	{
		UWorld LocalWorld = GetWorld();
		if (LocalWorld == nullptr)
		{
			return;
		}
		SpawnWeatherTool::Spawn(LocalWorld,PCGLevelGlobalConfig,GlobalSeed);
	}

	UFUNCTION(BlueprintEvent)
	void Spawn_Fog(UPCGLevelGlobalConfig& PCGLevelGlobalConfig)
	{
		UWorld LocalWorld = GetWorld();
		if (LocalWorld == nullptr)
		{
			return;
		}
		SpawnFogTool::Spawn(LocalWorld,PCGLevelGlobalConfig,GlobalSeed);
	}

	// ---------------------------------------
	// 主线任务对应的 POI ID 列表（供蓝图读取）
	UFUNCTION(BlueprintCallable, Category = "Process")
	void GetMainTaskPOIIDs(TArray<int32>& OutPOIIDs) const
	{
		OutPOIIDs.Empty();
		TSet<int32> UniquePOIIDs;

		for (auto TaskID : AllMainTaskID)
		{
			if (!AllTaskID2POIID.Contains(TaskID))
			{
				continue;
			}

			const FInt32ArrayStruct& POIList = AllTaskID2POIID[TaskID];
			for (int32 POIID : POIList.Int32Array)
			{
				UniquePOIIDs.Add(POIID);
			}
		}

		for (int32 POIID : UniquePOIIDs)
		{
			OutPOIIDs.Add(POIID);
		}

		TArray<FString> IDStrings; 
		for(int ID : OutPOIIDs)
		{
			IDStrings.Add(String::Conv_IntToString(ID));
		}
		FString StrMainTaskID = String::JoinStringArray(IDStrings,",");
		Log(f"GetMainTaskPOIIDs: 共计 {OutPOIIDs.Num()} 个 POI ID分别是: {StrMainTaskID}");
	}

	// ---------------------------------------
	// Debug Draw Scatter Points
	UFUNCTION(BlueprintCallable, Category = "Scatter")
	void DrawDebugCircleByTags(
		const TArray<FScatterPoint>& InPoints,
		float BoundaryRadius
	)
	{
		if (InPoints.Num() == 0)
		{
			return;
		}

		auto Subsys = UPointScatterLibrary::Get();
		Subsys.ClearScatterDebugCircles();

		// 边界圈
		Subsys.DebugDrawScatterPoints(
			FVector(0, 0, 0),
			150.f,
			BoundaryRadius,
			300.f,
			FColor(150, 150, 150)
		);

		// 名字显示（保留 ID）
		TArray<FScatterPoint> NamePoints;
		NamePoints.Reserve(InPoints.Num());
		for (const FScatterPoint& P : InPoints)
		{
			FScatterPoint Copy = P;
			Copy.PointName = FName(f"{Copy.PointName.ToString()}\n{Copy.POI_ID}");
			NamePoints.Add(Copy);
		}

		Subsys.DebugDrawScatterPointsName(
			NamePoints,
			400.f,
			0.f,
			0.0f,
			1000.0f,
			FColor(255, 255, 255)
		);

		const FGameplayTag GameplayTag  = FGameplayTag::RequestGameplayTag(n"POI.Gameplay");
		const FGameplayTag LandscapeTag = FGameplayTag::RequestGameplayTag(n"POI.Landscape");

		// 逐点绘制
		for (const FScatterPoint& P : InPoints)
		{
			FColor Color = FColor(150, 150, 150); // 默认灰

			if (P.Grades.Contains(int32(EScatterGrade::Auxiliary)))
			{
				Color = FColor(150, 150, 150);
			}
			else
			{
				bool bIsLandscape = false;
				bool bIsGameplay = false;

				for (const FGameplayTag& Tag : P.POITags)
				{
					if (Tag.MatchesTag(LandscapeTag)) { bIsLandscape = true; break; }
					if (Tag.MatchesTag(GameplayTag))  { bIsGameplay = true; }
				}

				if (bIsLandscape)
				{
					Color = FColor(20, 200, 54);   // 绿
				}
				else if (bIsGameplay)
				{
					Color = FColor(200, 100, 100);   // 红
				}
			}

			Subsys.DebugDrawScatterPoints(
				P.Position,
				150.f,
				P.Radius,
				300.f,
				Color
			);

			const bool bIsFixed = P.Grades.Contains(int32(EScatterGrade::Fixed));
			if (bIsFixed)
			{
				Subsys.DebugDrawScatterPoints(
					P.Position,
					100.f,
					P.Radius * 0.2f,
					200.f,
					FColor(200, 200, 200)
				);
			}

			const bool bIsValid = !P.Grades.Contains(int32(EScatterGrade::Invalid));
			if (!bIsValid)
			{
				Subsys.DebugDrawScatterPoints(
					P.Position,
					100.f,
					P.Radius * 0.9f,
					300.f,
					FColor(255, 0, 0)
				);
			}

			const bool bSpecial = P.Grades.Contains(int32(EScatterGrade::Special));
			if (bSpecial)
			{
				Subsys.DebugDrawScatterPoints(
					P.Position,
					100.f,
					P.Radius * 0.3f,
					300.f,
					FColor(255, 255, 0)
				);
			}

			// 方向线
			float32 YawRad = Math::DegreesToRadians(P.YawRotation);
			FVector Dir = FVector(Math::Cos(YawRad), Math::Sin(YawRad), 0.f);
			System::DrawDebugLine(
				P.Position,
				P.Position + Dir * P.Radius,
				FLinearColor(Color.R / 255.f, Color.G / 255.f, Color.B / 255.f, 1.f),
				1000.0f,
				200
			);
		}
	}

	// support voxel ----------------------------------------------------------  start -
	UFUNCTION(BlueprintCallable)
	void BP_SpawnLevels() 
	{
		//------------------ 清理旧的 ------------------	
		#if EDITOR
		{
			TArray<AActor> OutActors;
			Gameplay::GetAllActorsOfClass(ANeonAISpawnLevelInstance.Get(), OutActors);
			for(AActor LocalOldLevelInstance : OutActors)
			{
				LocalOldLevelInstance.DestroyActor();
			}

			Gameplay::GetAllActorsWithTag(FName("POIPatch"), OutActors);
			for(AActor POIPatch : OutActors)
			{
				POIPatch.DestroyActor();
			}
		}
		#endif

        CurrentDifficultyLevel = Neon::GetGameDifficultyLevel();
		UWorld LocalWorld = GetWorld();
		if (LocalWorld == nullptr)
		{
			return;
		}

		if(CurrentSpawnLevelData == nullptr)
		{
			return;
		}

		//637m	378m	315m	165m	93m	 46m
		CurrentSpawnLevelData.POILandscape_UnscaledPatchCovergeArray.Empty();
		CurrentSpawnLevelData.POILandscape_UnscaledPatchCovergeArray.Add(63700);
		CurrentSpawnLevelData.POILandscape_UnscaledPatchCovergeArray.Add(37800);
		CurrentSpawnLevelData.POILandscape_UnscaledPatchCovergeArray.Add(31500);
		CurrentSpawnLevelData.POILandscape_UnscaledPatchCovergeArray.Add(16500);
		CurrentSpawnLevelData.POILandscape_UnscaledPatchCovergeArray.Add(9300); 
		CurrentSpawnLevelData.POILandscape_UnscaledPatchCovergeArray.Add(4600);		

		//POILandscape_Priority = 1000; // XXL 1000; XL 1010, L 1020; M 1030; S 1040; xs 1050
		CurrentSpawnLevelData.POILandscape_PriorityArray.Empty();
		CurrentSpawnLevelData.POILandscape_PriorityArray.Add(1000);
		CurrentSpawnLevelData.POILandscape_PriorityArray.Add(1010);
		CurrentSpawnLevelData.POILandscape_PriorityArray.Add(1020);
		CurrentSpawnLevelData.POILandscape_PriorityArray.Add(1030);
		CurrentSpawnLevelData.POILandscape_PriorityArray.Add(1040);
		CurrentSpawnLevelData.POILandscape_PriorityArray.Add(1050);

		TArray<AActor> OutActors;
		Gameplay::GetAllActorsWithTag(FName("POIPlus"), OutActors);
		const int LocalMinCount = Math::Min(OutActors.Num(), CurrentSpawnLevelData.LevelMaps.Num());

		TArray<FPCGPOITabInfo> POIList = TArray<FPCGPOITabInfo>();

		FinalScatterPoint.Empty();
		GeneratePOIScatter();
		int POINum = FinalScatterPoint.Num();
		Print("POINum=" + f"{POINum = }");
		SpawnLevelsUsingScatter();

		ALyraWorldSettings LyraWorldSettings = Cast<ALyraWorldSettings>(LocalWorld.GetWorldSettings());
		if (LyraWorldSettings == nullptr)
		{
			return;
		}
		LyraWorldSettings.SetModeMapDifficultID(ModeMapDifficultID);

		return;
	}  

	bool IsVoxelWorld()
	{
		UWorld LocalWorld = GetWorld();
		if (!IsValid(LocalWorld))
		{
			return false;
		}
		TArray<AActor> FoundActors;
		Gameplay::GetAllActorsOfClass(AVoxelWorld, FoundActors);
		
		if(FoundActors.Num()>0)
			return true;
		return false;
	}

	UFUNCTION(BlueprintEvent, CallInEditor, Category = "Tools")
	void Spawn4()
	{
		if(IsValid(VoxelLITool))
			VoxelLITool.Gen2();
	}

	UFUNCTION(BlueprintCallable)
	void BP_Update()
	{
		if(IsValid(VoxelLITool))
			VoxelLITool.Gen2();
	}

	UFUNCTION(BlueprintCallable)
	void BP_ReInit()
	{
		if(IsValid(VoxelLITool))
			VoxelLITool.ReInit();
	}
	// support voxel ----------------------------------------------------------  end -

}