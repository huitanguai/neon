
// 激光灼烧区域管理器
class UNeonScriptBurnAreaMgrComp : UNeonBurnAreaManagerComp
{
    // 是否绘制调试框
    bool bDrawDebug = false;

    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaTime)
    {
        // 客户端或Standalone
        if (Neon::IsClientOrStandalone(GetWorld()))
        {
            UpdateBurnAreasInClient(DeltaTime);
        }
        
        // 权威端
        if(IsValid(GetOwner()) && GetOwner().HasAuthority())
        {
            UpdateBurnAreasInAuth(DeltaTime);
        }
    }

    // 初始化灼烧区域
    UFUNCTION(BlueprintOverride)
    void InitBurnArea(const FVector& Location, const FRotator& Rotation, float RandomScale)
    {
        FNeonSKillBurnArea NewArea;
        NewArea.Location = Location;
        NewArea.Rotation = Rotation;
        NewArea.RandomScale = RandomScale;

        // 随机旋转角度
        NewArea.Rotation.Yaw = Math::RandRange(0.0f, 360.0f);
       
        // 持续时间=特效开始淡出时间+特效淡出时间
        NewArea.RemainingLifetime = BurnConfig.DecalFadeStartDelay+BurnConfig.DecalFadeDuration;

        if (Neon::IsClientOrStandalone(GetWorld()))
        {
            // 客户端表现逻辑: 生成贴花
            LoadSoftDecal(BurnConfig.TrackDecal);
            // 生成特效
            SpawnEffect(NewArea);

            if (bDrawDebug)
            {                            
                // 客户端绘制调试框                                            
                System::DrawDebugCapsule(NewArea.Location,
                                        BurnConfig.DecalSize.Z,
                                        BurnConfig.DecalSize.X*NewArea.RandomScale,
                                        FRotator::ZeroRotator,
                                        FLinearColor::Yellow,
                                        NewArea.RemainingLifetime);
            }
        }

        // 添加到数组
        BurnAreas.Add(NewArea);
    }

    // 更新灼烧区域 InClient
    void UpdateBurnAreasInClient(float DeltaTime)
    {
        // 倒序遍历检测区域
        for (int32 idx=BurnAreas.Num()-1; idx>=0; idx--)
        {
            FNeonSKillBurnArea& BurnArea = BurnAreas[idx];
            BurnArea.RemainingLifetime -= DeltaTime;

            if (IsValid(BurnArea.BurnDecalInst.Get()))
            {
                // 当剩余时间小于等于淡出持续时长, 设置材质实例淡出效果
                float FadeDuration = BurnConfig.DecalFadeDuration * 0.8f;
                if (BurnArea.RemainingLifetime <= FadeDuration)
                {
                    // 进度百分比, 取值由0到1
                    float Progress = 1 - (BurnArea.RemainingLifetime/FadeDuration);
                    
                    // 获取动态材质实例
                    UMaterialInstanceDynamic DynaMI = Cast<UMaterialInstanceDynamic>(BurnArea.BurnDecalInst.Get());
                    if (!IsValid(DynaMI))
                    {
                        DynaMI = BurnArea.BurnDecalInst.Get().CreateDynamicMaterialInstance();
                    }

                    if (IsValid(DynaMI))
                    {
                        float DissolveValue= Math::Lerp(-1.0f, 1.0f, Progress);
                        DynaMI.SetScalarParameterValue(n"dissolve", DissolveValue);
                    }
                }
            }

            if (BurnArea.RemainingLifetime <= 0)
            {
                // 灼烧区域已失效, 移除数组元素
                BurnAreas.RemoveAt(idx);
            }
        }
    }

    void UpdateBurnAreasInAuth(float DeltaTime)
    {
        // 仅在权威端进行伤害检测
        TArray<AActor> BurnAreaActors;
        for (int32 idx=BurnAreas.Num()-1; idx>=0; idx--)
        {
            FNeonSKillBurnArea& BurnArea = BurnAreas[idx];
            BurnArea.RemainingLifetime -= DeltaTime;
            if (BurnArea.RemainingLifetime > 0)
            {
                
                TArray<AActor> CapsuleOverlapActors;
                // 胶囊体形状的区域检测
                System::CapsuleOverlapActorsWithOrientation(BurnArea.Location, 
                                                            BurnConfig.DecalSize.X*BurnArea.RandomScale, 
                                                            BurnConfig.DecalSize.Z, 
                                                            FRotator::ZeroRotator, 
                                                            BurnConfig.ObjectTypes, 
                                                            ANeonCharacterBase, 
                                                            BurnAreaActors, 
                                                            CapsuleOverlapActors);
                // 避免添加重复的检测对象
                for (auto NeonPawn : CapsuleOverlapActors)
                {
                    BurnAreaActors.AddUnique(NeonPawn);
                }
            }
            else
            {
                // 灼烧区域已失效, 移除数组元素
                BurnAreas.RemoveAt(idx);
            }
        }

        // 遍历检测结果
        for (auto OverlapPawn : BurnAreaActors)
        {
            ApplyBurnBuffToTarget(OverlapPawn);
        }
    }

    // 应用Buff
	void ApplyBurnBuffToTarget(AActor Target)
	{
		UNeonBuffManagerSubsystem BuffManager = UNeonBuffManagerSubsystem::Get();
		if (IsValid(BuffManager))
		{
            FBuffContext BuffContext;
            BuffManager.AddBuff(Target, BurnConfig.BurnAreaBuff, BuffContext, GetOwner().Instigator);
		}
	}

    // 加载贴花
    void LoadSoftDecal(TSoftObjectPtr<UMaterialInterface> BurnDecal)
    {
        if (!(BurnDecal.IsNull()))
        {
            if (BurnDecal.IsPending())
            {
                BurnDecal.LoadAsync(FOnSoftObjectLoaded());
            }
        }
    }

    // 生成特效
    void SpawnEffect(FNeonSKillBurnArea& BurnArea)
    {
        // 贴花参数
        FDecalSpawnParameters Parameters;
        Parameters.DecalMaterial = BurnConfig.TrackDecal.Get();
        Parameters.DecalSize = BurnConfig.DecalSize * BurnArea.RandomScale;
        Parameters.DecalFadeStartDelay = BurnConfig.DecalFadeStartDelay;
        Parameters.DecalFadeDuration = BurnConfig.DecalFadeDuration;
        Parameters.LifeSpan = BurnConfig.DecalFadeStartDelay+BurnConfig.DecalFadeDuration;

        // 创建贴花
        UDecalComponent DecalComp = Gameplay::SpawnDecalAtLocation(
            Parameters.DecalMaterial,
            Parameters.DecalSize,
            BurnArea.Location,
            BurnArea.Rotation,
            Parameters.LifeSpan);
        
        if (IsValid(DecalComp))
        {
            // 设置淡出效果
            DecalComp.SetFadeOut(Parameters.DecalFadeStartDelay, Parameters.DecalFadeDuration);
            BurnArea.BurnDecalInst = DecalComp;
        }

        // 创建粒子特效
        auto BurnFireNC = Niagara::SpawnSystemAtLocation(BurnConfig.BurnFireNS.Get(), BurnArea.Location, FRotator::ZeroRotator, FVector(1.0f, 1.0f, 1.0f));
        if (IsValid(BurnFireNC))
        {
            // 粒子的生命周期是材质贴花的 3/4
            BurnFireNC.SetFloatParameter(n"DurationTime", Parameters.LifeSpan*0.75f);
            BurnFireNC.SetFloatParameter(n"Radius", Parameters.DecalSize.X);
            BurnFireNC.SetFloatParameter(n"RandomSeed", BurnConfig.RandomSeed);
            BurnFireNC.SetFloatParameter(n"SpawnCount", BurnConfig.SpawnCount);
        }
    }
}