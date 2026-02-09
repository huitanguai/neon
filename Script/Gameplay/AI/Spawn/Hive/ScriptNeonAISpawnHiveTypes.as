
USTRUCT(Blueprintable)
struct FNeonAIPercentTime
{
    UPROPERTY(EditAnywhere, Meta=(ClampMin = 0), DisplayName = "最大时间")
    float32 TimeMax = 1;

    UPROPERTY(VisibleInstanceOnly, Transient, Meta=(ClampMin = 0), DisplayName = "运行时间")
    float32 TimeNow = 0;

    FNeonAIPercentTime(float32 NewTimeMax)
    {
        TimeMax = NewTimeMax;
    }

    FNeonAIPercentTime(float32 NewTimeMax, float32 NewTimeNow)
    {
        TimeMax = NewTimeMax;
        TimeNow = NewTimeNow;
    }

    void Reset()
    {
        TimeNow = 0.0f;
    }

    void Clamp()
    {
        TimeNow = Math::Clamp(TimeNow, 0.0f, TimeMax);
    }

    void TickInc(FTimerHandle LocalHandle)
    {
        float32 LocalTimerElapsedTime = System::GetTimerElapsedTimeHandle(LocalHandle);
        TickInc(LocalTimerElapsedTime);
    }

    void TickInc(float32 DeltaTime)
    {
        if(TimeNow <= TimeMax)
        {
            TimeNow += DeltaTime;
        }
    }
    
    void TickDec(FTimerHandle LocalHandle)
    {
        float32 LocalTimerElapsedTime = System::GetTimerElapsedTimeHandle(LocalHandle);
        TickDec(LocalTimerElapsedTime);
    }

    void TickDec(float32 DeltaTime)
    {
        if(TimeNow >= 0)
        {
            TimeNow -= DeltaTime;
        }
    }

    bool IsVaild()
    {
        return TimeNow >= 0.0f && TimeNow <= TimeMax;
    }

    float32 GetPercent()
    {
        return TimeMax == 0.0f ? 1.0f : TimeNow / TimeMax; 
    }
    
    float32 GetPercentClamp()
    {
        float32 LocalPercent = GetPercent();
        return Math::Clamp(LocalPercent, 0.0f, 1.0f); 
    }
}

USTRUCT(Blueprintable)
struct FHiveBodyMaskStage
{
	// 当本体剩余生命百分比小于等于该值时，进入该阶段（0~1）
	UPROPERTY(EditAnywhere, Meta=(ClampMin = 0, ClampMax = 1), DisplayName = "剩余生命百分比阈值")
	float32 HealthPercentThreshold = 1.0f;

	// 对应材质中的 MaskID（0 表示完全损坏，1 表示未受损）
	UPROPERTY(EditAnywhere, DisplayName = "MaskID")
	int32 MaskId = 0;
}

event void FHiveBodyExplosionEvent(ANeonAISpawnHiveActor HiveActor);
event void FHiveEyeExplosionEvent(UNeonAISpawnHiveComponent HiveComponent);

UCLASS(Abstract, DefaultToInstanced, EditInlineNew)
class UScriptNeonAISpawnHiveEggData : UNeonSpawnHiveEggData
{
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (Categories = "AI.Type"), DisplayName = "怪物类型")
	FGameplayTag SpawnTag;
    
    UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName="怪物初始行为")
	EBehavior Behavior = EBehavior::ForceFight;

    UPROPERTY(NotVisible, Transient, Meta=(ClampMin = 1), DisplayName = "怪物存活权重")
    int32 MonsterWeigth = 1;

    UPROPERTY(EditAnywhere, Meta=(ClampMin = 1), DisplayName = "怪物出生几率")
    float32 GeneratingWeight = 1;
    
	UPROPERTY(VisibleAnywhere, Transient, DisplayName="----预估百分比", meta=(Units="%"))
    float32 GeneratingWeightPercent = 0;

	UPROPERTY(NotVisible, Transient, BlueprintReadWrite, DisplayName = "单蛋多胞胎数量")
	int32 SpawnCount = 1;

    UPROPERTY(EditAnywhere, Meta=(ClampMin = 0,ClampMax=1.5), DisplayName = "蛋的大小")
    float32 MonsterEggScale = 1;

    UPROPERTY(EditAnywhere, DisplayName = "飞蛋速度倍率曲线")
    UCurveFloat EggFlySpeedScaleCurve;

    UPROPERTY(EditAnywhere, DisplayName = "飞蛋重力倍率曲线")
    UCurveFloat EggFlyGravityScaleCurve;
};

struct FScriptNeonAISpawnHiveDamageType
{
    //伤害计算衰减系数
	UPROPERTY(EditAnywhere, DisplayName = "减伤系数")
    float32 DamageScale = 1;

    //伤害类型集合
	UPROPERTY(EditAnywhere, meta = (Categories = "Damage"), DisplayName = "伤害类型集合")
    FGameplayTagContainer DamageTypeContainer;

    uint32 GetTypeHash()
    {
        return 0;
    }
};

UCLASS(Abstract, DefaultToInstanced, EditInlineNew)
class UScriptNeonAISpawnHiveEyeData : UNeonSpawnHiveData
{
    float32 AllGeneratingWeight;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Instanced, NoClear, DisplayName = "出蛋怪物数据")
    TArray<UScriptNeonAISpawnHiveEggData> SpawnHiveEggDatas;
    
    //眼睛弱点的生命
	UPROPERTY(EditAnywhere, DisplayName = "眼珠生命")
    float32 Heath = 10;	
    
    //伤害类型计算衰减系数集合
	UPROPERTY(EditAnywhere, DisplayName = "眼珠衰减系数集合")
    TArray<FScriptNeonAISpawnHiveDamageType> DamageTypeCoefficients;
    
    UPROPERTY(NotVisible, BlueprintReadOnly, DisplayName = "眼珠的怪最大存活数量")
    int32 TotalCapacity = 25;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, DisplayName = "出蛋抛物线范围最小值")
	float32 EggBornRangeMin = 1000;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, DisplayName = "出蛋抛物线范围最大值")
	float32 EggBornRangeMax = 2000;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, DisplayName = "出蛋抛物线角度最小值")
	float32 EggBornAngleMin = -45;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, DisplayName = "出蛋抛物线角度最大值")
	float32 EggBornAngleMax = 45;

#if EDITOR
    float32 _EggBornRangeMin, _EggBornRangeMax, _EggBornAngleMin, _EggBornAngleMax;
#endif

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Meta=(ClampMin = 0), DisplayName = "飞蛋出怪延迟")
    float32 EggBornDelayTime = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Transient, DisplayName = "飞蛋高级属性")
    bool bIsShowAdvanced = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Meta = (EditCondition = bIsShowAdvanced, EditConditionHides), DisplayName = "飞蛋抛物重力")
    float32 EggBornOverrideGravityZ = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Meta = (EditCondition = bIsShowAdvanced, EditConditionHides), DisplayName = "飞蛋抛物弧度")
    float32 EggBornArcParam = 0.7f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Meta = (EditCondition = bIsShowAdvanced, EditConditionHides), DisplayName = "飞蛋初速度")
    float32 EggBornLaunchVelocity = 10;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Meta = (EditCondition = bIsShowAdvanced, EditConditionHides), DisplayName = "蛋的投掷物资产")
    FDataRegistryId EggRegistryId;

    void InitSpawnHiveData()
    {
        AllGeneratingWeight = 0;
        for (UScriptNeonAISpawnHiveEggData LocalEggData : SpawnHiveEggDatas)
        {
            if (IsValid(LocalEggData))
            {
                AllGeneratingWeight += LocalEggData.GeneratingWeight;
            }
        }

        Log("[AScriptNeonAISpawnHiveActor HiveEyeData] AllGeneratingWeight = " +  AllGeneratingWeight);

        if (AllGeneratingWeight <= 0.f)
        {
            Warning("[AScriptNeonAISpawnHiveActor HiveEyeData] No valid GeneratingWeight, skip InitSpawnHiveData.");
            return;
        }

        for (UScriptNeonAISpawnHiveEggData LocalEggData : SpawnHiveEggDatas)
        {
            if (IsValid(LocalEggData))
            {
                LocalEggData.GeneratingWeightPercent = LocalEggData.GeneratingWeight / AllGeneratingWeight;
                Verbose("[AScriptNeonAISpawnHiveActor HiveEyeData] Egg=" +LocalEggData.GetName() + " Weight= " + LocalEggData.GeneratingWeight + " Percent= " + LocalEggData.GeneratingWeightPercent);
            }
        }
    }
}


// 命中弱点颤抖动画集：八方向动画 + 编辑器路径 + 是否走 Skelot + 虫巢蓝图类（空为默认集）
USTRUCT(Blueprintable)
struct FHitWeakPointShakeAnimSet
{
	// 对应虫巢蓝图类，编辑器中直接选择蓝图；空表示默认集
	UPROPERTY(EditAnywhere, Category = "Spawn|Hit")
	TSubclassOf<ANeonAISpawnHiveActor> HiveActorClass;

	// 为 true 时用 Skelot 播放，为 false 时用 HiveSkeletalMesh 传统播放；默认 false
	UPROPERTY(EditAnywhere, Category = "Spawn|Hit")
	bool bUseSkelotAnim = false;

	UPROPERTY(EditAnywhere, Category = "Spawn|Hit")
	TObjectPtr<UAnimSequenceBase> HitWeakPointShakeAnim_Front = nullptr;

	UPROPERTY(EditAnywhere, Category = "Spawn|Hit")
	TObjectPtr<UAnimSequenceBase> HitWeakPointShakeAnim_FrontRight = nullptr;

	UPROPERTY(EditAnywhere, Category = "Spawn|Hit")
	TObjectPtr<UAnimSequenceBase> HitWeakPointShakeAnim_Right = nullptr;

	UPROPERTY(EditAnywhere, Category = "Spawn|Hit")
	TObjectPtr<UAnimSequenceBase> HitWeakPointShakeAnim_BackRight = nullptr;

	UPROPERTY(EditAnywhere, Category = "Spawn|Hit")
	TObjectPtr<UAnimSequenceBase> HitWeakPointShakeAnim_Back = nullptr;

	UPROPERTY(EditAnywhere, Category = "Spawn|Hit")
	TObjectPtr<UAnimSequenceBase> HitWeakPointShakeAnim_BackLeft = nullptr;

	UPROPERTY(EditAnywhere, Category = "Spawn|Hit")
	TObjectPtr<UAnimSequenceBase> HitWeakPointShakeAnim_Left = nullptr;

	UPROPERTY(EditAnywhere, Category = "Spawn|Hit")
	TObjectPtr<UAnimSequenceBase> HitWeakPointShakeAnim_FrontLeft = nullptr;
}

// 命中弱点颤抖动画 Tick 状态管理结构（参考 FHitReactionTickState，用于替代定时器）
USTRUCT(Blueprintable)
struct FHitWeakPointShakeTickState
{
	// 开始播放的世界时间，-1 表示未在播放
	float32 StartTime = -1.0f;

	// 本次播放持续时间
	float32 Duration = 0.0f;

	void Reset()
	{
		StartTime = -1.0f;
		Duration = 0.0f;
	}

	void SetPlaying(float32 CurrentTime, float32 InDuration)
	{
		StartTime = CurrentTime;
		Duration = InDuration;
	}

	bool IsPlaying() const
	{
		return StartTime >= 0.0f && Duration > 0.0f;
	}
}

UCLASS(Abstract)
class UScriptNeonAISpawnHiveBodyData : UNeonSpawnHiveData
{
    UPROPERTY(EditAnywhere, Instanced, NoClear, Meta=(ShowOnlyInnerProperties), DisplayName = "眼珠数据")
    UScriptNeonAISpawnHiveEyeData EyeData;

	UPROPERTY(EditAnywhere, DisplayName = "体格")
    ENeonAIHiveType HiveType;

    //虫巢本体的生命
	UPROPERTY(EditAnywhere, DisplayName = "本体生命")
    float32 Heath = 1000;

	// 根据本体剩余生命百分比切换不同的破损阶段 Mask
	UPROPERTY(EditAnywhere, DisplayName = "本体破损阶段配置")
	TArray<FHiveBodyMaskStage> BodyMaskStages;

	// 是否允许回血时降低 Mask 阶段（回到更完整的阶段）
	UPROPERTY(EditAnywhere, DisplayName = "回血时可降低 Mask 阶段")
	bool bAllowMaskStageUpgradeOnHeal = false;

    //伤害类型计算衰减系数集合
	UPROPERTY(EditAnywhere, DisplayName = "本体衰减系数集合")
    TArray<FScriptNeonAISpawnHiveDamageType> DamageTypeCoefficients;
    
	UPROPERTY(EditAnywhere, DisplayName = "最大存活数量")
    int32 TotalCapacity = 10;

    //玩家接近虫巢多少米内即激活
	UPROPERTY(EditAnywhere, DisplayName = "激活距离")
    float32 ActivationRadius = 1000;

    //玩家离开虫巢多少米以外后关闭
	UPROPERTY(EditAnywhere, DisplayName = "关闭距离")
    float32 DeactivationRadius = 4000;
    
    //激活后向周围传播的虫巢激活范围
	UPROPERTY(EditAnywhere, DisplayName = "传播激活范围")
    float32 SpreadRadius = 4000;
    
    //是否接受激活广播
	UPROPERTY(EditAnywhere, DisplayName = "接受激活广播")
    bool IsSpreadable = false;
    
    UPROPERTY(EditAnywhere, DisplayName = "初始出怪出生延迟")
    float32 SpawnFirstDelayTime = 0;
    
    //首次出怪多少次之前是Idle，之后是ForceFight
    UPROPERTY(EditAnywhere, DisplayName = "初始出怪个数")
    int32 SpawnFirstCount = 1;

    UPROPERTY(EditAnywhere, DisplayName = "首次刷怪间隔延迟")
    float32 SpawnFirstIntervalDelayTime = 0;

    UPROPERTY(EditAnywhere, DisplayName = "刷怪间隔最小值")
    float32 SpawnIntervalRangeMin = 8;
    
    UPROPERTY(EditAnywhere, DisplayName = "刷怪间隔最大值")
    float32 SpawnIntervalRangeMax = 12;

	// 命中弱点颤抖动画集，按 HiveActorClass 匹配当前虫巢类型；无匹配时用 HiveActorClass 为空的默认集
	UPROPERTY(EditAnywhere, Category = "Spawn|Hit")
	TArray<FHitWeakPointShakeAnimSet> HitShakeAnimSets;

#if EDITOR
    float32 _SpawnIntervalRangeMin, _SpawnIntervalRangeMax;
#endif

#if EDITOR
    // 从虫巢蓝图类的 CDO 取 HiveAnimMontage，其所在目录下的 Hit 子目录即为命中颤抖动画扫描路径
    FString GetHitShakeContentPathFromHiveActorClass(TSubclassOf<ANeonAISpawnHiveActor> HiveActorClass)
    {
        if (HiveActorClass == nullptr)
        {
            return "";
        }
        UObject CDO = HiveActorClass.GetDefaultObject();
        AScriptNeonAISpawnHiveActor HiveCDO = Cast<AScriptNeonAISpawnHiveActor>(CDO);
        if (!IsValid(HiveCDO) || !IsValid(HiveCDO.HiveAnimMontage))
        {
            return "";
        }
        UAnimMontage Montage = HiveCDO.HiveAnimMontage;
        FString Path = Montage.GetPathName();
        int32 DotIdx = Path.Find(".");
        FString PackagePath = (DotIdx >= 0) ? Path.Left(DotIdx) : Path;
        FString ParentDir = FPaths::GetPath(PackagePath);
        if (ParentDir.IsEmpty())
        {
            return "";
        }
        return ParentDir + "/Hit";
    }

    UFUNCTION(CallInEditor, Category = "Edit Tools")
    void FillHitShakeAnimsFromPath()
    {
        TArray<FString> IncludeSubstrings;
        TArray<FString> ExcludeSubstrings;
        int32 FilledCount = 0;

        for (int32 k = 0; k < HitShakeAnimSets.Num(); k++)
        {
            FHitWeakPointShakeAnimSet Set = HitShakeAnimSets[k];
            if (Set.HiveActorClass == nullptr)
            {
                continue;
            }
            FString ContentPath = GetHitShakeContentPathFromHiveActorClass(Set.HiveActorClass);
            if (ContentPath.IsEmpty())
            {
                Print("FillHitShakeAnimsFromPath: set[" + k + "] HiveActorClass has no valid HiveAnimMontage, skip (need montage in same folder as Hit).");
                continue;
            }
            TArray<FAssetData> AssetDataList = EUB::FindAssetsByNameFilters(ContentPath, IncludeSubstrings, ExcludeSubstrings);
            for (int32 i = 0; i < AssetDataList.Num(); i++)
            {
                FAssetData AD = AssetDataList[i];
                UObject LoadedObj = AD.GetSoftObjectPath().TryLoad();
                UAnimSequenceBase Anim = Cast<UAnimSequenceBase>(LoadedObj);
                if (!IsValid(Anim))
                {
                    continue;
                }
                FString Name = AD.AssetName.ToString();
                if (Name.EndsWith("_FR")) Set.HitWeakPointShakeAnim_FrontRight = Anim;
                else if (Name.EndsWith("_FL")) Set.HitWeakPointShakeAnim_FrontLeft = Anim;
                else if (Name.EndsWith("_BR")) Set.HitWeakPointShakeAnim_BackRight = Anim;
                else if (Name.EndsWith("_BL")) Set.HitWeakPointShakeAnim_BackLeft = Anim;
                else if (Name.EndsWith("_F")) Set.HitWeakPointShakeAnim_Front = Anim;
                else if (Name.EndsWith("_R")) Set.HitWeakPointShakeAnim_Right = Anim;
                else if (Name.EndsWith("_B")) Set.HitWeakPointShakeAnim_Back = Anim;
                else if (Name.EndsWith("_L")) Set.HitWeakPointShakeAnim_Left = Anim;
            }
            HitShakeAnimSets[k] = Set;
            FilledCount++;
        }

        if (FilledCount == 0)
        {
            Print("FillHitShakeAnimsFromPath: no HitShakeAnimSets entry with valid HiveActorClass and HiveAnimMontage, skip.");
            return;
        }
        Modify();
        Print("FillHitShakeAnimsFromPath done. Filled " + FilledCount + " set(s) from HiveAnimMontage folder/Hit.");
    }

    UFUNCTION(BlueprintOverride)
    void CheckAssets()
    {
        NeonAISpawn::CheckAndFixFloatValue(_SpawnIntervalRangeMin, SpawnIntervalRangeMin, _SpawnIntervalRangeMax, SpawnIntervalRangeMax);
        if(IsValid(EyeData))
        {
            NeonAISpawn::CheckAndFixFloatValue(EyeData._EggBornRangeMin, EyeData.EggBornRangeMin, EyeData._EggBornRangeMax, EyeData.EggBornRangeMax);
            NeonAISpawn::CheckAndFixFloatValue(EyeData._EggBornAngleMin, EyeData.EggBornAngleMin, EyeData._EggBornAngleMax, EyeData.EggBornAngleMax);
            EyeData.EggBornDelayTime = Math::Min(EyeData.EggBornDelayTime, SpawnIntervalRangeMin);

            EyeData.AllGeneratingWeight = 0;
            for (UScriptNeonAISpawnHiveEggData LocalEggData : EyeData.SpawnHiveEggDatas)
            {
                if (IsValid(LocalEggData))
                {
                    EyeData.AllGeneratingWeight += LocalEggData.GeneratingWeight;
                }
            }
            for (UScriptNeonAISpawnHiveEggData LocalEggData : EyeData.SpawnHiveEggDatas)
            {
                if (IsValid(LocalEggData))
                {
                    LocalEggData.GeneratingWeightPercent = LocalEggData.GeneratingWeight / EyeData.AllGeneratingWeight * 100.0f;
                }
            }
        }
        SpawnFirstCount = Math::Min(SpawnFirstCount, TotalCapacity);
        ActivationRadius = Math::Min(ActivationRadius, DeactivationRadius); 
        DeactivationRadius = Math::Max(ActivationRadius, DeactivationRadius);
        CheckHitShakeAnimsAllSet();
    }

    void CheckHitShakeAnimsAllSet()
    {
        for (int32 k = 0; k < HitShakeAnimSets.Num(); k++)
        {
            FHitWeakPointShakeAnimSet Set = HitShakeAnimSets[k];
            TArray<FString> Missing;
            if (!IsValid(Set.HitWeakPointShakeAnim_Front.Get())) Missing.Add("Front");
            if (!IsValid(Set.HitWeakPointShakeAnim_FrontRight.Get())) Missing.Add("FrontRight");
            if (!IsValid(Set.HitWeakPointShakeAnim_Right.Get())) Missing.Add("Right");
            if (!IsValid(Set.HitWeakPointShakeAnim_BackRight.Get())) Missing.Add("BackRight");
            if (!IsValid(Set.HitWeakPointShakeAnim_Back.Get())) Missing.Add("Back");
            if (!IsValid(Set.HitWeakPointShakeAnim_BackLeft.Get())) Missing.Add("BackLeft");
            if (!IsValid(Set.HitWeakPointShakeAnim_Left.Get())) Missing.Add("Left");
            if (!IsValid(Set.HitWeakPointShakeAnim_FrontLeft.Get())) Missing.Add("FrontLeft");
            if (Missing.Num() > 0)
            {
                FString Msg = "HitShake set[" + k + "]: missing direction anims: ";
                for (int32 j = 0; j < Missing.Num(); j++)
                {
                    if (j > 0) Msg += ", ";
                    Msg += Missing[j];
                }
                Print(Msg);
            }
        }
    }
#endif
}

// 命中弱点颤抖动画方向索引：0=前 1=前右 2=右 3=后右 4=后 5=后左 6=左 7=前左
UENUM()
enum EHiveHitShakeDirection
{
	HiveHitShake_Front = 0,
	HiveHitShake_FrontRight = 1,
	HiveHitShake_Right = 2,
	HiveHitShake_BackRight = 3,
	HiveHitShake_Back = 4,
	HiveHitShake_BackLeft = 5,
	HiveHitShake_Left = 6,
	HiveHitShake_FrontLeft = 7
}

UENUM()
enum ELifecycleType  
{
    Idle, Active, Destroyed,
}

USTRUCT(Blueprintable)
struct FOnHiveCharacterDeathParam
{
	UPROPERTY(VisibleInstanceOnly, Transient, BlueprintReadWrite)
    int32 SelectMonsterWeigth;
};

struct FHiveBornEggData
{
    UScriptNeonAISpawnHiveEggData WillBeBornEggData;
    bool bIsSpawnFirst = false;
    float32 EggBornDelayTimeNow = 0.f;
    FTransform GrenadeTransform = FTransform::Identity;

    FHiveBornEggData() {}

    FHiveBornEggData(UScriptNeonAISpawnHiveEggData LocalEggData, bool LocalIsSpawnFirst)
    {
        WillBeBornEggData = LocalEggData;
        bIsSpawnFirst = LocalIsSpawnFirst;
    }
};
