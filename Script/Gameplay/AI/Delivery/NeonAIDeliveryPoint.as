UCLASS(Abstract)
class ANeonAIDeliveryPointBase : ANeonAIPointBase
{
    
}

// 初始野外布怪点
UCLASS(meta = (DisplayName = "Neon Initialize Monster Deploy Point"))
class ANeonAIDeliveryPoint_InitialMonsterDeploy : ANeonAIDeliveryPointBase
{
    UPROPERTY(EditInstanceOnly, Meta = (DisplayName = "出怪点Tag"))
    FGameplayTag DeployTag;

    UPROPERTY(EditInstanceOnly, Meta = (DisplayName = "TaskItemId"))
    int32 TaskItemId = 0;

    UPROPERTY(EditInstanceOnly, Meta = (DisplayName = "出怪点随机范围"))
    FVector2D SpawnRange = FVector2D(0.f, 500.f);

    UPROPERTY(EditDefaultsOnly)
    bool bDebug = true;

    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {
        // 移除MassAI的ActorSpawned委托
        UNeonMassAIEntitySubsystem MassAIEntitySubsystem = UNeonMassAIEntitySubsystem::Get();
        if (IsValid(MassAIEntitySubsystem))
        {
            MassAIEntitySubsystem.UnbindActorSpawnedDelegate(this, n"OnEntityActorDeployed");
        }
        
        Super::EndPlay(EndPlayReason);
    }

    bool CanRegisterToPointSubsystem() const override
    {
        return Super::CanRegisterToPointSubsystem() && DeployTag.IsValid();
    }

    // 获取布置生成点的生成模板
    bool GetDeployTemplate(const FNeonAIInitialDeployEntry&in DeployEntry, FDataTableRowHandle& OutTemplateRownHnadle, FGameplayTag& OutTerritoryID, int32& OutTemplateIndex, int32& OutTemplateLevelOffset) const
    {
        OutTemplateIndex = -1;
        OutTemplateLevelOffset = 0;
        for (int32 i = 0; i < DeployEntry.TemplateConfigs.Num(); i++)
        {
            const FNeonAIInitialDeployEntryTemplateConfig& TemplateConfig = DeployEntry.TemplateConfigs[i];
            if (!TemplateConfig.SpawnPointTags.HasTagExact(DeployTag))
            {
                continue;
            }

            OutTemplateIndex = i;
            if (TemplateConfig.TemplateItemConfigs.Num() == 0)
            {
                Error(f"ANeonAIDeliveryPoint_InitialMonsterDeploy::GetFinalTemplate {DeployTag : 5}, TemplateConfig.TemplateItemConfigs.Num() == 0 No template configured!");
                break;
            }

            // 计算权重进行随机模板
            float TotablWeight = 0.f;
            for (const FNeonAIInitialDeployEntryTemplateItemConfig& ItemConfig : TemplateConfig.TemplateItemConfigs)
            {
                TotablWeight += ItemConfig.Weight;
            }

            float RandomValue = Math::RandRange(0.f, TotablWeight);
            float CumulativeWeight = 0.f;
            for (const FNeonAIInitialDeployEntryTemplateItemConfig& ItemConfig : TemplateConfig.TemplateItemConfigs)
            {
                CumulativeWeight += ItemConfig.Weight;
                if (RandomValue <= CumulativeWeight)
                {
                    // 获取返回模板
                    OutTemplateRownHnadle = ItemConfig.Template;
                    OutTemplateLevelOffset = ItemConfig.LevelOffset;
                    OutTerritoryID = TemplateConfig.TerritoryID;
                    return true;
                }
            }
        }

        return false;
    }

    void PostRegister() override
    {
        Super::PostRegister();

        // 仅服务器处理
        if (!HasAuthority())
        {
            return;
        }

        if (bDebug)
        {
            Log(f"{GetName()} registered. DeployTag: {DeployTag.ToString()} SpawnRange: {SpawnRange.ToString()}");
        }

        UNeonAIManager AIManager = UNeonAIManager::Get();
        if (!ensure(IsValid(AIManager)))
        {
            Error("ANeonAIDeliveryPoint_InitialMonsterDeploy::PostRegister: 未找到AIManager");
            return;
        }

        UNeonAISpawnSubsystem SpawnSubsystem = UNeonAISpawnSubsystem::Get();
        if (!ensure(IsValid(SpawnSubsystem)))
        {
            Error("ANeonAIDeliveryPoint_InitialMonsterDeploy::PostRegister: 未找到AISpawnSubsystem");
            return;
        }

        FNeonAIInitialDeployEntry DeployEntry;
        if (!AIManager.GetInitialDeployEntryByTag(DeployTag, DeployEntry))
        {
            Error(f"ANeonAIDeliveryPoint_InitialMonsterDeploy::PostRegister: 未找到出怪点Tag: {DeployTag.ToString()}");
            return;
        }

        // // TODO：等待TemplateTags的支持
        // if (DeployEntry.Templates.IsEmpty())
        // {
        //     Error(f"ANeonAIDeliveryPoint_InitialMonsterDeploy::PostRegister: 出怪点Tag: {DeployTag.ToString()} 未配置出怪模板");
        //     return;
        // }

        FGameplayTag TerritoryID;
        int32 TemplateIndex = -1;
        int32 TemplateLevelOffset = 0;
        FDataTableRowHandle TemplatesTableRow;
        if (!GetDeployTemplate(DeployEntry, TemplatesTableRow, TerritoryID, TemplateIndex, TemplateLevelOffset))
        {
            Error(f"ANeonAIDeliveryPoint_InitialMonsterDeploy::PostRegister {DeployTag.ToString()}, 未配置出怪模板");
            return;
        }

        FPOIGeneralTableRow TableRow;
        if (!TemplatesTableRow.GetRow(TableRow))
        {
            Error(f"ANeonAIDeliveryPoint_InitialMonsterDeploy::PostRegister: 出怪点Tag: {DeployTag.ToString()} 未找到出怪模板");
            return;
        }

        if (TableRow.EntryList.IsEmpty())
        {
            Error(f"ANeonAIDeliveryPoint_InitialMonsterDeploy::PostRegister: 出怪点Tag: {DeployTag.ToString()} 出怪模板 未配置出怪实体 描述: {TableRow.Desc}");
            return;
        }

        TotalEntityNum = 0;
        DeployedEntityNum = 0;

        Template = TemplatesTableRow;
        CachedBehaviorTag = DeployEntry.BehaviorTag;
        CachedTemplateLevelOffset = TemplateLevelOffset;
        SavedTerritoryID = TerritoryID;
        bHasValidTemplate = true;
        CachedEntityConfigs.Reset();
        CachedEntityConfigs.SetNum(TableRow.EntryList.Num());
        for (int32 Index = 0; Index < TableRow.EntryList.Num(); Index++)
        {
            FPOIEntry& Entry = TableRow.EntryList[Index];
            CachedEntityConfigs[Index].EntityTag = Entry.MonsterType;
            CachedEntityConfigs[Index].Num = Entry.NumRange.GetRandomIntValue();
            
            if(bDebug) Log(f"ANeonAIDeliveryPoint_InitialMonsterDeploy::PostRegister:Before Apply Difficulty Config 出怪点Tag: {DeployTag.ToString()} 出怪模板: {TemplateIndex} 出怪实体: {Entry.MonsterType.ToString()} 数量: {CachedEntityConfigs[Index].Num}");

            // 应用难度配置表
            FNeonAICharacterConfigTableRow CharacterConfig;
            if (AIManager.GetCharacterConfigTableRow(Entry.MonsterType, CharacterConfig))
            {
                auto GeneralSpawnConfig = SpawnSubsystem.GetGeneralSpawnConfig(CharacterConfig.Size);
                if (GeneralSpawnConfig.SpawnLimitInfo.bEnableSpawn)
                {
                    float OriginNum = CachedEntityConfigs[Index].Num;
                    CachedEntityConfigs[Index].Num = Math::RoundToInt(OriginNum * GeneralSpawnConfig.SpawnNumModifyInfo.NumScale);
                }
                else
                {
                    CachedEntityConfigs[Index].Num = 0;
                    Error(f"ANeonAIDeliveryPoint_InitialMonsterDeploy::PostRegister: 出怪点Tag: {DeployTag.ToString()} 出怪模板: {TemplateIndex} 出怪实体: {Entry.MonsterType.ToString()} 难度表中未启用出怪");
                }
            }
            else
            {
                Error(f"ANeonAIDeliveryPoint_InitialMonsterDeploy::PostRegister: 出怪点Tag: {DeployTag.ToString()} 出怪模板:  {TemplateIndex} 出怪实体: {Entry.MonsterType.ToString()} 未找到角色配置");
            }

            Log(f"ANeonAIDeliveryPoint_InitialMonsterDeploy::PostRegister: 出怪点Tag: {DeployTag.ToString()} 出怪模板:  {TemplateIndex} 出怪实体: {Entry.MonsterType.ToString()} 数量: {CachedEntityConfigs[Index].Num}");

            TotalEntityNum += CachedEntityConfigs[Index].Num;
        }
        Log(f"ANeonAIDeliveryPoint_InitialMonsterDeploy::PostRegister: 出怪点Tag: {DeployTag.ToString()} 出怪模板: {TemplateIndex} 总数量: {TotalEntityNum}");
    }

    // 是否是有效出怪点
    bool IsValidDeployPoint() const
    {
        return DeployTag.IsValid() && bHasValidTemplate;
    }

    // 获取出怪点的位置生成参数
    FNeonAITransformGeneratorParam GetTransformGeneratorParam()
    {
        if (!IsValidDeployPoint())
        {
            return FNeonAITransformGeneratorParam();
        }

        FNeonAITransformGeneratorParam Param;
        Param.Center = GetActorLocation();
        Param.InstigatorLocation = Param.Center;
        Param.MinRadius = SpawnRange.X;
        Param.MaxRadius = SpawnRange.Y;
        if (Param.MinRadius >= Param.MaxRadius)
        {
            Error("ANeonAIDeliveryPoint_InitialMonsterDeploy::GetTransformGeneratorParam: 出怪点随机范围最小值大于最大值");
        }
        Param.PostTransformProcessDelegate.BindUFunction(this, n"OnTransformGenerated");

        Param.AgentParams.SetNum(CachedEntityConfigs.Num());
        int32 AlreadyGeneratedNum = GeneratedTransformNum;
        const bool bHasAlreadyGenerated = AlreadyGeneratedNum > 0;
        TArray<int32> InvalidAgentParamIndices;
        for (int32 Index = 0; Index < Param.AgentParams.Num(); Index++)
        {
            FNeonAITransformGeneratorParam_AgentParam& AgentParam = Param.AgentParams[Index];
            AgentParam.Type = CachedEntityConfigs[Index].EntityTag;
            AgentParam.RequestNum = CachedEntityConfigs[Index].Num;

            if (AlreadyGeneratedNum > 0)
            {
                int32 SubNum = Math::Min(AgentParam.RequestNum, AlreadyGeneratedNum);
                AgentParam.RequestNum -= SubNum;
                AlreadyGeneratedNum -= SubNum;
            }

            if (AgentParam.RequestNum <= 0)
            {
                InvalidAgentParamIndices.Add(Index);
                continue;
            }

            // 会从DataAsset中调用过来，所以需要手动设置World
            auto _World = FAngelscriptGameThreadScopeWorldContext(GetWorld());
            UNeonAISpawnSubsystem NeonAISpawnSubsystem = UNeonAISpawnSubsystem::Get();
            if (ensure(IsValid(NeonAISpawnSubsystem)))
            {
                AgentParam.AgentProperties = NeonAISpawnSubsystem.GetNavAgentPropertiesRefBySpawnTag(AgentParam.Type);
            }
        }

        if (bHasAlreadyGenerated && InvalidAgentParamIndices.Num() > 0)
        {
            for (int32 Index = InvalidAgentParamIndices.Num() - 1; Index >= 0; Index--)
            {
                Param.AgentParams.RemoveAt(InvalidAgentParamIndices[Index]);
            }
        }

        if (bDebug)
        {
            Log(f"ANeonAIDeliveryPoint_InitialMonsterDeploy::GetTransformGeneratorParam: 出怪点{DeployTag.ToString()} 生成参数: ");
            Log(f"Center: {Param.Center.ToString()}");
            Log(f"InstigatorLocation: {Param.InstigatorLocation.ToString()}");
            Log(f"MinRadius: {Param.MinRadius}");
            Log(f"MaxRadius: {Param.MaxRadius}");
            for (const FNeonAITransformGeneratorParam_AgentParam& AgentParam : Param.AgentParams)
            {
                Log(f"AgentParam: {AgentParam.Type.ToString()} 数量: {AgentParam.RequestNum}");
            }
        }
        
        return Param;
    }

    // 当Transform生成时调用
    UFUNCTION()
    bool OnTransformGenerated(FInstancedStruct& Payload)
    {
        GeneratedTransformNum++;
        return true;
    }

    // 是否可以生成Transform
    bool CanGenerateTransform() const
    {
        // TODO: 添加对周边地块WorldPartition检测，避免生成到不可用区域
        return true;
    }

    // 是否完成Transform生成
    bool HasFinishTransformGeneration() const
    {
        return GeneratedTransformNum >= TotalEntityNum;
    }

    // 是否完成部署
    bool HasFinishDeploy() const
    {
        return DeployedEntityNum >= TotalEntityNum;
    }

    UFUNCTION()
    void OnEntityDeployed(const FNeonAIDeliverySpawnResult&in SpawnResult)
    {
        FName SpawnedObjectName = IsValid(SpawnResult.SpawnedObject.Get()) ? SpawnResult.SpawnedObject.Get().GetName() : NAME_None;

        if (!IsValid(SpawnResult.SpawnedObject.Get()))
        {
            Log(f"ANeonAIDeliveryPoint_InitialMonsterDeploy::OnEntityDeployed: 出怪点{DeployTag.ToString()} Type: {SpawnResult.Type.ToString()} Actor: {SpawnedObjectName}");

            if (NeonMassAI::IsValidEntityHandle(SpawnResult.EntityHandle))
            {
                UNeonMassAIEntitySubsystem MassAIEntitySubsystem = UNeonMassAIEntitySubsystem::Get();
                if (ensure(IsValid(MassAIEntitySubsystem)))
                {
                    MassAIEntitySubsystem.BindEntityActorSpawnedDelegate(SpawnResult.EntityHandle, this, n"OnEntityActorDeployed");
                }
            }
        }

        SpawnedMonsters.Add(SpawnResult);
        DeployedEntityNum++;
        Log(f"ANeonAIDeliveryPoint_InitialMonsterDeploy::OnEntityDeployed: 出怪点{DeployTag.ToString()} Type: {SpawnResult.Type.ToString()} Actor: {SpawnedObjectName}");
    }


    UFUNCTION()
    void OnEntityActorDeployed(FMassEntityHandle EntityHandle, AActor DeployedActor)
    {
        Log(f"ANeonAIDeliveryPoint_InitialMonsterDeploy::OnEntityActorDeployed: 出怪点{DeployTag.ToString()} EntityHandle: {NeonMassAI::GetEntityHandleDebugString(EntityHandle)} DeployedActor: {DeployedActor.GetName()}");
    }

    // TODO: 考虑换成DR
    UPROPERTY(VisibleInstanceOnly, Transient, DisplayName="模板", Meta = (RowType = "/Script/Angelscript.POIGeneralTableRow"))
	FDataTableRowHandle Template;

    // 是否有有效模板
    UPROPERTY(Transient, VisibleInstanceOnly)
    bool bHasValidTemplate = false;

    // 缓存的投放实体配置
    UPROPERTY(Transient, VisibleInstanceOnly)
    TArray<FNeonAIDelvieryEntityConfig> CachedEntityConfigs;

    // 缓存的AI行为Tag
    UPROPERTY(Transient, VisibleInstanceOnly)
    FGameplayTag CachedBehaviorTag;

    // 缓存的AI领地Tag
    UPROPERTY(Transient, VisibleInstanceOnly)
    FGameplayTag SavedTerritoryID;

    UPROPERTY(Transient, VisibleInstanceOnly)
    int32 CachedTemplateLevelOffset = 0;

    // 总数量
    UPROPERTY(Transient, VisibleInstanceOnly)
    int32 TotalEntityNum = 0;

    // 已生成的Transform数量
    UPROPERTY(Transient, VisibleInstanceOnly)
    int32 GeneratedTransformNum = 0;

    // 已投放数量
    UPROPERTY(Transient, VisibleInstanceOnly)
    int32 DeployedEntityNum = 0;

    // 存储投放的怪物信息
    UPROPERTY(Transient, VisibleInstanceOnly)
    TArray<FNeonAIDeliverySpawnResult> SpawnedMonsters;
}
