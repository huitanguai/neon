// 电流特效结构体
struct FLightningData
{
    // 特效名称
    UPROPERTY()
    FName LightName =  FName("");

    // 源到目标  
    UPROPERTY()
    UNiagaraComponent S2TNiagaraComp = nullptr;

    // 目标到源
    UPROPERTY()
    UNiagaraComponent T2SNiagaraComp = nullptr;
    
    // 常驻特效
    UPROPERTY()
    UNiagaraComponent ResidentNiagaraComp = nullptr;

    // 应激特效
    UPROPERTY()
    UNiagaraComponent HitNiagaraComp = nullptr;

    // 源点
    UPROPERTY()
    FVector SourPoint = FVector::ZeroVector;

    // 目标点
    UPROPERTY()
    FVector TargPoint = FVector::ZeroVector;
    
    // 是否已连接
    bool bLinked = false;

    // 是否已初始化
    bool bInit = false;
}

// 盒体检测结构体（单段电网一个盒体）
struct FDetectBoxData
{
    // 盒体中心点
    UPROPERTY()
    FVector CenterLocation = FVector::ZeroVector;

    // 盒体朝向
    UPROPERTY()
    FRotator Rotation = FRotator::ZeroRotator;

    // 盒体半长（沿电网方向）
    UPROPERTY()
    float HalfLength = 0.0f;

    // 盒体半高（上下覆盖范围）
    UPROPERTY()
    float HalfHeight = 0.0f;

    // 盒体半厚（横向厚度）
    UPROPERTY()
    float HalfThickness = 0.0f;

    // 电网中心线方向（从源到目标）
    UPROPERTY()
    FVector Dir = FVector::ZeroVector;

    // 前序占据标记
    UPROPERTY()
    bool bPrevOccupied = false;

    // 前序占据标记
    UPROPERTY()
    bool bCurrOccupied = false;
}

// 电网连接逻辑
class ANeonSkillElectricFence_AS : ANeonSkillElectricFence
{
    // 电网配置DA
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config")
    UElecFenceConfig FenceConfig;

    // LightData电流实例映射表 Only Client
    TMap<FName, FLightningData> NameToLightData;

    // FDetectBoxData映射表 Only DS
    TMap<FName, FDetectBoxData> NameToDeteBox;

    // 所有电塔均落地标记位
    bool bAllTowerLanded = false;

    // 所有电流连接完毕标记位
    bool bAllLinked = false;

    // 电网技能完成标记位
    bool bHasCompleted = false;
    
    // 电流链接音效播放标记位
    bool bPlayLinkingSound = false;
    
    // 友方进入时抑制电网
    bool bSuppressedByFriendly = false;
    TMap<FName, bool> FriendlySuppressedByLight;
    
    // 第一次抑制时播放回收音效
    bool bHasSuppressedOnce = false;
    
    // 连接电流显示剩余时间（客户端）
    TMap<FName, float> LinkEffectRemainTime;

    // 首次恢复时跳过 0.5s 连接特效
    bool bSkipFirstRestoreLinkEffect = true;

    // 三电柱首次连接时跳过 Mid 的 0.5s 连接特效
    bool bSkipFirstInitialMidLinkEffect = true;

    bool IsPlayerOnly(AActor Actor)
    {
        return Neon::IsPlayer(Actor);
    }
    
    bool IsFriendlyOrPlayer(AActor Actor)
    {
        return Neon::IsFriendlyAI(Actor) || Neon::IsPlayer(Actor);
    }

    // 累计时间
    float ElapsedTime = 0.0f;

    // 电网伤害持续时间
    float DurationTime = 0.0f;
    
    // 玩家检测累计时间
    float PlayerDetectElapsedTime = 0.0f;
    
    // 客户端检测累计时间
    float ClientDetectElapsedTime = 0.0f;

    // 技能逻辑组件
    TObjectPtr<UNeonAbilityLogicHelperControllerComponent> AbilityLogicComp;  
    
    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        if (!IsValid(FenceConfig)) 
        {
            SetActorTickEnabled(false);
            SetLifeSpan(0.1);
            Log(f"FenceConfig is nullptr");
            return;
        }
        if (Neon::IsClientOrStandalone(GetWorld()))
        {
            LoadAssetPreLink();
        }
    }

	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaTime)
	{
        // 客户端表现逻辑
        if (Neon::IsClientOrStandalone(GetWorld()) && bAllTowerLanded)
        {
            if (!bAllLinked)
            {
                // 累加时间
                ElapsedTime+=DeltaTime;
                LinkAllLighgtingEffect();

                // 检查是否所有电塔已全部连接
                bAllLinked = CheckIsAllLinked();
                if (bAllLinked)
                {
                    bSkipFirstInitialMidLinkEffect = false;
                    ElapsedTime = 0.0f;
                    LoadAssetPostLink();

                    // 停止电流链接音效
                    PlayAKSound(FenceConfig.StopLinkAudio.Get(), GetActorLocation());
                    
                    // 播放电网常驻循环音效
                    PlayAKSoundForActor(FenceConfig.ResidentAudio.Get(), this);
                }
            }
            else
            {
                DurationTime+=DeltaTime;
                // 超过电网生命周期
                if (DurationTime >= FenceConfig.DurationTime)
                {
                    // 播放电流消失特效
                    UnlinkAllLightning();
                }   
                else
                {
                    ClientDetectElapsedTime += DeltaTime;
                    if (ClientDetectElapsedTime >= FenceConfig.PlayerDetectInterval)
                    {
                        // 连接完毕-表现逻辑
                        DetectCapsuleAreaInClient(DeltaTime);
                        ClientDetectElapsedTime = 0.0f;
                    }
                }
            }
        }

        if (Neon::IsClientOrStandalone(GetWorld()) && !LinkEffectRemainTime.IsEmpty())
        {
            TArray<FName> LightKeys;
            LinkEffectRemainTime.GetKeys(LightKeys);
            for (auto LightName : LightKeys)
            {
                if (!LinkEffectRemainTime.Contains(LightName)) continue;
                LinkEffectRemainTime[LightName] -= DeltaTime;
                if (LinkEffectRemainTime[LightName] <= 0.0f)
                {
                    FLightningData& LightningData = NameToLightData.FindOrAdd(LightName);
                    SetNiagaraState(LightningData.S2TNiagaraComp, false, false);
                    LinkEffectRemainTime.Remove(LightName);
                }
            }
        }

        // 权威端伤害逻辑
        if (HasAuthority() && bAllTowerLanded && !bHasCompleted)
        {
            ElapsedTime+=DeltaTime;
            DurationTime+=DeltaTime;
            PlayerDetectElapsedTime += DeltaTime;

            // 超过技能持续时间
            if (DurationTime>=FenceConfig.DurationTime)
            {
                bHasCompleted = true;
                // 播放导弹回收动画
                MulticastPlayRecycleMissileAnim();
                // 设置定时器
                System::SetTimerByName(this, n"RecycleElecFenceInServer", 2.0f, false);
            } 

            // 伤害逻辑 指定间隔刷新一次
            if(ElapsedTime>=FenceConfig.DamageInterval)
            {
                DetectCapsuleAreaInServer(DeltaTime);
                ElapsedTime = 0.0f;
            }

            if (PlayerDetectElapsedTime >= FenceConfig.PlayerDetectInterval)
            {
                UpdatePlayerSuppressionInServer();
                PlayerDetectElapsedTime = 0.0f;
            }
        }        
    }

    // 获取电环位置
    FVector GetElecRingLocation(int32 TowerIndex, FName ElecRing)
    {
        USkeletalMeshComponent SKM = GetMeshCompByIndex(TowerIndex);
        if (IsValid(SKM))
        {
            FVector SocketLocation = SKM.GetSocketLocation(ElecRing);
             return SocketLocation;
        }

        Log(f"GetElecRingLocation: SocketLocatio is ZeroVector");
        return FVector::ZeroVector;
    }

    // 所有电流连接逻辑
    void LinkAllLighgtingEffect()
    {
        if (!bPlayLinkingSound)
        {
            // 播放电流链接音效
            PlayAKSound(FenceConfig.LinkingAudio.Get(), GetActorLocation());

            LoadAysncSoundAsset(FenceConfig.StopLinkAudio);
            LoadAysncSoundAsset(FenceConfig.ExplosionAudio);
            LoadAysncSoundAsset(FenceConfig.ResidentAudio);

            bPlayLinkingSound = true;
        }

        // 电流连接逻辑
        // 0 => 1
        LinkFromSourToTarg(0,1,FenceConfig.ElecRingLow);
        LinkFromSourToTarg(0,1,FenceConfig.ElectRingMid);
        LinkFromSourToTarg(0,1,FenceConfig.ElectRingHigh);
        
        // 1 => 2
        LinkFromSourToTarg(1,2,FenceConfig.ElecRingLow);
        LinkFromSourToTarg(1,2,FenceConfig.ElectRingMid);
        LinkFromSourToTarg(1,2,FenceConfig.ElectRingHigh);

        // 2 => 0
        LinkFromSourToTarg(2,0,FenceConfig.ElecRingLow);
        LinkFromSourToTarg(2,0,FenceConfig.ElectRingMid);
        LinkFromSourToTarg(2,0,FenceConfig.ElectRingHigh);
    }

    // 断开所有电流的连接
    void UnlinkAllLightning()
    {
        for (auto& Pairs : NameToLightData)
        {
            FLightningData& LigtningData = Pairs.GetValue();
            if (IsValid(LigtningData.ResidentNiagaraComp))
            {
                LigtningData.ResidentNiagaraComp.Deactivate();
                Print(f"{Pairs.GetKey()} LigtningData Deactivate");
            }
            
            if (IsValid(LigtningData.HitNiagaraComp))
            {
                LigtningData.HitNiagaraComp.Deactivate();
            }

            if (IsValid(LigtningData.S2TNiagaraComp))
            {
                LigtningData.S2TNiagaraComp.SetVisibility(false);
            }

            if (IsValid(LigtningData.T2SNiagaraComp))
            {
                LigtningData.T2SNiagaraComp.SetVisibility(false);
            }

        }
        
        // 停止所有音效
        AkGameplay::StopActor(this);

        SetActorTickEnabled(false);

        // 回收电网
        RecycleElecFenceInClient();
    }

    // 单个连接逻辑, 从源头到目标, 指定名称
    private void LinkFromSourToTarg(int32 SourIndex, int32 TargIndex, FName ElecRing)
    {
        FLightningData& LightningData = FindLightningData(SourIndex, TargIndex, ElecRing);
        if(LightningData.bLinked)
        {
            // 已完成连接
            return;
        }

        // 由起点指向终点的方向向量
        const FVector Direction = (LightningData.TargPoint-LightningData.SourPoint).GetSafeNormal();

        // 起点到终点方向
        FVector S2TPoint = LightningData.SourPoint + Direction*FenceConfig.LinkSpeed*ElapsedTime;

        // 终点到起点方向
        FVector T2SPoint = LightningData.TargPoint - Direction*FenceConfig.LinkSpeed*ElapsedTime;

        // 刷新Niagara起点与终点（首次连接不生成 Mid 的连接特效）
        const bool bSkipInitialMidLinkEffect = bSkipFirstInitialMidLinkEffect && !bAllLinked && (ElecRing == FenceConfig.ElectRingMid);
        if (!bSkipInitialMidLinkEffect)
        {
            UpdateLightingPosition(LightningData, S2TPoint, T2SPoint);
        }

        if (CheckPointsMetOrPassed(S2TPoint, T2SPoint, Direction))
        {
            // 播放碰撞特效
            LightningData.bLinked = true;

            // 播放链接成功爆炸特效
            PlayLightingExplosion(FenceConfig.ExplosionEffect.Get(), S2TPoint);

            // 播放链接成功爆炸音效
            PlayAKSound(FenceConfig.ExplosionAudio.Get(), S2TPoint);

            // 替换到常驻电流
            LinkingToResident(LightningData);
        }
    }

    // 转换到电流名称
    FName ConvertToLightName(int32 SourIndex, int32 TargIndex, FName ElecRing)
    {
        return FName(f"{SourIndex}_{TargIndex}_{ElecRing}");
    }
    
    bool ParseLightName(FName LightName, int32& OutSourIndex, int32& OutTargIndex, FName& OutElecRing)
    {
        TArray<FString> Parts;
        LightName.ToString().ParseIntoArray(Parts, "_", false);
        if (Parts.Num() != 3)
        {
            return false;
        }
        OutSourIndex = Neon::AToI(Parts[0]);
        OutTargIndex = Neon::AToI(Parts[1]);
        OutElecRing = FName(Parts[2]);
        return true;
    }
    
    FName GetRingSocketName(FName ElecRing)
    {
        if (ElecRing == FenceConfig.ElecRingLow)
        {
            return n"Low";
        }
        if (ElecRing == FenceConfig.ElectRingMid)
        {
            return n"Mid";
        }
        if (ElecRing == FenceConfig.ElectRingHigh)
        {
            return n"High";
        }
        return ElecRing;
    }

    // 查找数据结构
    FLightningData& FindLightningData(int32 SourIndex, int32 TargIndex, FName ElecRing)
    {
        // 构造命名
        FName LightName = ConvertToLightName(SourIndex, TargIndex, ElecRing);

        // 查找电流特效数据  
        FLightningData& LightningData = NameToLightData.FindOrAdd(LightName);
        if (!LightningData.bInit)
        {
            // 起点
             const FVector StartPoint = GetElecRingLocation(SourIndex, ElecRing);
            // 终点
            const FVector EndPoint = GetElecRingLocation(TargIndex, ElecRing);
            const bool bSkipInitialMidLinkEffect = bSkipFirstInitialMidLinkEffect && !bAllLinked && (ElecRing == FenceConfig.ElectRingMid);

            // 未初始化则新建（首次连接不生成 Mid 的连接特效）
            UNiagaraComponent S2TNiagaraComp = nullptr;
            UNiagaraComponent T2SNiagaraComp = nullptr;
            if (!bSkipInitialMidLinkEffect)
            {
                S2TNiagaraComp = Niagara::SpawnSystemAtLocation(FenceConfig.LinkingEffect.Get(), StartPoint);
                T2SNiagaraComp = Niagara::SpawnSystemAtLocation(FenceConfig.LinkingEffect.Get(), EndPoint);
            }
            
            // 构造电流配置参数
            LightningData.LightName = LightName;
            LightningData.S2TNiagaraComp = S2TNiagaraComp;
            LightningData.T2SNiagaraComp = T2SNiagaraComp;
            LightningData.SourPoint = StartPoint;
            LightningData.TargPoint = EndPoint;
            LightningData.bInit = true;
        }

        return LightningData;
    }

    // 更新电流位置
    void UpdateLightingPosition(FLightningData& LightningData, FVector S2TPoint, FVector T2SPoint)
    {
        // 刷新电流位置S2T
        if (IsValid(LightningData.S2TNiagaraComp))
		{
            LightningData.S2TNiagaraComp.SetWorldLocation(LightningData.SourPoint);
            LightningData.S2TNiagaraComp.SetVariablePosition(n"TargetPosition", S2TPoint);
		}
        else
        {
            UNiagaraComponent S2TNiagaraComp = Niagara::SpawnSystemAtLocation(FenceConfig.LinkingEffect.Get(), LightningData.SourPoint);
            if (IsValid(S2TNiagaraComp))
            {
                S2TNiagaraComp.SetWorldLocation(LightningData.SourPoint);
                S2TNiagaraComp.SetVariablePosition(n"TargetPosition", S2TPoint);
            }
            LightningData.S2TNiagaraComp = S2TNiagaraComp;
        }

        // 刷新电流位置T2S
        if (IsValid(LightningData.T2SNiagaraComp))
		{
            LightningData.T2SNiagaraComp.SetWorldLocation(LightningData.TargPoint);
            LightningData.T2SNiagaraComp.SetVariablePosition(n"TargetPosition", T2SPoint);
		}
        else
        {
            UNiagaraComponent T2SNiagaraComp = Niagara::SpawnSystemAtLocation(FenceConfig.LinkingEffect.Get(), LightningData.TargPoint);
            if (IsValid(T2SNiagaraComp))
            {
                T2SNiagaraComp.SetWorldLocation(LightningData.TargPoint);
                T2SNiagaraComp.SetVariablePosition(n"TargetPosition", T2SPoint);
            }
            LightningData.T2SNiagaraComp = T2SNiagaraComp;
        }
    }

    // 检查是否所有电流已连接
    bool CheckIsAllLinked()
    {
        for (auto LightningData : NameToLightData)
        {
            // 存在未连接的电流
            if (!LightningData.GetValue().bLinked)
            {
                return false;
            }
        }
        // 所有电流均已连接
        return true;
    }

    // 检查两点是否已相近或超越
    bool CheckPointsMetOrPassed(FVector S2TPoint, FVector T2SPoint, FVector Direction)
    {
        // 两点距离
        float CurrDist = S2TPoint.Distance(T2SPoint);
        if (CurrDist<=FenceConfig.LinkedTolerance)
        {
            return true;
        }

        // 当两点相遇或超过, 视为已连接
        FVector CurrDire = (T2SPoint-S2TPoint).GetSafeNormal();
        float DireProd = Direction.DotProduct(CurrDire);
        if(DireProd<0.0f)
        {
            return true;
        }

        return false;
    }

    // 播放位置特效
    void PlayLightingExplosion(UNiagaraSystem Effect, FVector ExplosionPoint, FVector Scale=FVector(1.0f, 1.0f, 1.0f))
    {
        Niagara::SpawnSystemAtLocation(Effect, ExplosionPoint, FRotator::ZeroRotator, Scale);
    }

    // 播放特定音频事件
    UFUNCTION()
    void PlayAKSound(TObjectPtr<UAkAudioEvent> AudioEvent, FVector Location)
	{
		AkGameplay::PostEventAtLocation(AudioEvent, Location, FRotator::ZeroRotator);
	}

    UFUNCTION()
    void PlayAKSoundForActor(TObjectPtr<UAkAudioEvent> AudioEvent, TObjectPtr<AActor> Owner)
	{
		AkGameplay::PostEvent(AudioEvent, Owner, 0, FOnAkPostEventCallback(), true);
	}

    // 特效转换: 连接转常驻
    void LinkingToResident(FLightningData& LightningData)
    {
        // 隐藏并销毁连接特效
        if (IsValid(LightningData.S2TNiagaraComp))
        {
            LightningData.S2TNiagaraComp.SetActive(false);
            LightningData.S2TNiagaraComp = nullptr;
        }

        if (IsValid(LightningData.T2SNiagaraComp))
        {
            LightningData.T2SNiagaraComp.SetActive(false);
            LightningData.T2SNiagaraComp = nullptr;
        }

        InitResidentLight(LightningData);
    }

    // 初始化常驻与应激电流
    void InitResidentLight(FLightningData& LightningData)
    {
        // 显示常驻电流（Mid 有独立特效，空则不生成）
        TSoftObjectPtr<UNiagaraSystem> ResidentEffect = FenceConfig.ResidentEffect;
        if (LightningData.LightName.ToString().Contains("Mid"))
        {
            if (FenceConfig.LinkingEffectMid.IsNull())
            {
                return;
            }
            ResidentEffect = FenceConfig.LinkingEffectMid;
        }

        UNiagaraComponent ResidentNiagaraComp = Niagara::SpawnSystemAtLocation(ResidentEffect.Get(), LightningData.SourPoint);
        if (IsValid(ResidentNiagaraComp))
        {
            ResidentNiagaraComp.SetWorldLocation(LightningData.SourPoint);
            ResidentNiagaraComp.SetVariablePosition(n"TargetPosition", LightningData.TargPoint);
            ResidentNiagaraComp.Activate(true);
            ResidentNiagaraComp.SetVisibility(true);
            LightningData.ResidentNiagaraComp = ResidentNiagaraComp;

            Log(f"InitResidentLight {LightningData.LightName} Source:{LightningData.SourPoint}, Target:{LightningData.TargPoint}");
        }
    }

    void InitHitLight(FLightningData& LightningData)
    {
        // 加载应激电流
        UNiagaraComponent HitNiagaraComp = Niagara::SpawnSystemAtLocation(FenceConfig.HitEffect.Get(), LightningData.TargPoint);
        if (IsValid(HitNiagaraComp))
        {
            HitNiagaraComp.SetWorldLocation(LightningData.TargPoint);
            HitNiagaraComp.SetVariablePosition(n"TargetPosition", LightningData.SourPoint);
            HitNiagaraComp.SetVisibility(true);
            HitNiagaraComp.SetActive(true);
            LightningData.HitNiagaraComp = HitNiagaraComp;

            Log(f"InitHitLight {LightningData.LightName} Source:{LightningData.SourPoint}, Target:{LightningData.TargPoint}");
        }
    }

    // 设置Niagara状态
    void SetNiagaraState(UNiagaraComponent NiagaraComp, bool bActivate, bool bVisible)
    {
        if (IsValid(NiagaraComp))
        {
            NiagaraComp.SetActive(bActivate, true); 
            NiagaraComp.SetVisibility(bVisible);
        }
    }

    // 初始化并返回Niagara组件
    UNiagaraComponent EnsureNiagaraComponent(FLightningData& LightningData, bool bIsHitEffect)
    {
        UNiagaraComponent NiagaraComp = bIsHitEffect ? LightningData.HitNiagaraComp : LightningData.ResidentNiagaraComp;
        if (!IsValid(NiagaraComp))
        {
            if(bIsHitEffect)
            {
                InitHitLight(LightningData);
            }
            else
            {
                InitResidentLight(LightningData);
            }
        }

        return NiagaraComp;
    }

    // 常驻与应激特效互相转换
    void ResidentToHit(FName LightName, bool bOverlap)
    {
        FLightningData& LightningData = NameToLightData.FindOrAdd(LightName);
        if (!LightningData.bLinked) return;

        if (bOverlap)
        {
            // 显示应激电流，隐藏常驻电流
            SetNiagaraState(EnsureNiagaraComponent(LightningData, true), true, true);
            SetNiagaraState(LightningData.ResidentNiagaraComp, false, false);
        }
        else
        {
            // 显示常驻电流，隐藏应激电流
            SetNiagaraState(EnsureNiagaraComponent(LightningData, false), true, true);
            SetNiagaraState(LightningData.HitNiagaraComp, false, false);
        }
    }

    // 单段电网的三层一起切换（Low/Mid/High）
    void SetResidentToHitForSegment(int32 SourIndex, int32 TargIndex, bool bOverlap)
    {
        TArray<FName> Rings;
        Rings.Add(FenceConfig.ElecRingLow);
        Rings.Add(FenceConfig.ElectRingMid);
        Rings.Add(FenceConfig.ElectRingHigh);

        for (auto Ring : Rings)
        {
            ResidentToHit(ConvertToLightName(SourIndex, TargIndex, Ring), bOverlap);
        }
    }

    // 加载软引用资产 连接前
    void LoadAssetPreLink()
	{
        LoadAysncEffectAsset(FenceConfig.LinkingEffect);
        LoadAysncEffectAsset(FenceConfig.ExplosionEffect);
        LoadAysncEffectAsset(FenceConfig.ResidentEffect);

        LoadAysncSoundAsset(FenceConfig.LinkingAudio);
	}

    // 加载软引用资产, 在电流连接后
    void LoadAssetPostLink()
	{
        LoadAysncEffectAsset(FenceConfig.HitEffect);
        LoadAysncEffectAsset(FenceConfig.TouchEffect);

        LoadAysncSoundAsset(FenceConfig.TouchAudio);
        LoadAysncSoundAsset(FenceConfig.RecycleAudio);
	}

    // 异步加载特效资产
    void LoadAysncEffectAsset(TSoftObjectPtr<UNiagaraSystem> Effect)
    {
        if (!(Effect.IsNull()))
        {
            if (Effect.IsPending())
            {
                Effect.LoadAsync(FOnSoftObjectLoaded());
            }
        }
    }

    // 异步加载音频资产
    void LoadAysncSoundAsset(TSoftObjectPtr<UAkAudioEvent> AkEvent)
    {
        if (!(AkEvent.IsNull()))
        {
            if (AkEvent.IsPending())
            {
                AkEvent.LoadAsync(FOnSoftObjectLoaded());
            }
        }
    }

    // 初始化检测区域, 由C++调用, DS&Client均生效
    UFUNCTION(BlueprintOverride)
    void InitDeteCapsule()
    {
        if (Neon::IsClientOrStandalone(GetWorld()))
        {
            // 在客户端加载软引用资产
            LoadAssetPreLink();
        }

        // 初始化胶囊体检测区域
        InitAllBox();

        // 所有电塔均已落地
        bAllTowerLanded = true;

        // 保存对象指针
        AbilityLogicComp = GetAbilityLogicComp();

        Log(f"InitDeteCapsule bAllTowerLanded:{bAllTowerLanded}");
    }

    // 初始化胶囊体区域
    void InitAllBox()
    {
        // 0 => 1
        InitBoxAreaData(0,1);

        // 1 => 2
        InitBoxAreaData(1,2);

        // 2 => 0
        InitBoxAreaData(2,0);
    }

    // 初始化盒体区域数据（单段一盒）
    void InitBoxAreaData(int32 SourIndex, int32 TargIndex)
    {
        // 使用 Mid 作为唯一 Key（抑制/检测只关心“这段电网”）
        FName LightName = ConvertToLightName(SourIndex, TargIndex, FenceConfig.ElectRingMid);
        if (NameToDeteBox.Contains(LightName))
        {
            Log(f"InitBoxAreaData: {LightName} is exist");
        }

        // 取 Mid 作为中线，Low/High 作为上下边界
        const FVector MidStart = GetElecRingLocation(SourIndex, FenceConfig.ElectRingMid);
        const FVector MidEnd = GetElecRingLocation(TargIndex, FenceConfig.ElectRingMid);
        const FVector LowStart = GetElecRingLocation(SourIndex, FenceConfig.ElecRingLow);
        const FVector LowEnd = GetElecRingLocation(TargIndex, FenceConfig.ElecRingLow);
        const FVector HighStart = GetElecRingLocation(SourIndex, FenceConfig.ElectRingHigh);
        const FVector HighEnd = GetElecRingLocation(TargIndex, FenceConfig.ElectRingHigh);

        const FVector Dir = (MidEnd - MidStart).GetSafeNormal();
        const FRotator Rotation = Dir.IsNearlyZero() ? FRotator::ZeroRotator : Dir.Rotation();

        // 以中线方向为轴，投影 Low/High 的四个端点，扩展盒体长度以包住两柱
        float MinProj = 0.0f;
        float MaxProj = 0.0f;
        if (!Dir.IsNearlyZero())
        {
            MinProj = Math::Min(Math::Min((LowStart - MidStart).DotProduct(Dir), (LowEnd - MidStart).DotProduct(Dir)),
                                Math::Min((HighStart - MidStart).DotProduct(Dir), (HighEnd - MidStart).DotProduct(Dir)));
            MaxProj = Math::Max(Math::Max((LowStart - MidStart).DotProduct(Dir), (LowEnd - MidStart).DotProduct(Dir)),
                                Math::Max((HighStart - MidStart).DotProduct(Dir), (HighEnd - MidStart).DotProduct(Dir)));
        }
        const float HalfLength = Math::Max((MaxProj - MinProj) * 0.5f, 0.0f);
        const FVector Center = MidStart + Dir * ((MinProj + MaxProj) * 0.5f);

        // 半高：上边贴合 High 插槽连线，下边贴合 Low 插槽连线
        const float TopZ = (HighStart.Z + HighEnd.Z) * 0.5f;
        const float BottomZ = (LowStart.Z + LowEnd.Z) * 0.5f;
        const float HalfHeight = Math::Max((TopZ - BottomZ) * 0.5f, 0.0f);
        FVector FinalCenter = Center;
        FinalCenter.Z = (TopZ + BottomZ) * 0.5f;
        // 半厚：电网厚度的一半
        const float HalfThickness = FenceConfig.FenceThickness * 0.5f;

        // 添加关键信息到映射
        FDetectBoxData BoxData;
        BoxData.CenterLocation = FinalCenter;
        BoxData.Rotation = Rotation;
        BoxData.Dir = Dir;
        BoxData.HalfLength = HalfLength;
        BoxData.HalfHeight = HalfHeight;
        BoxData.HalfThickness = HalfThickness;
        NameToDeteBox.Add(LightName, BoxData);
    }

    void UpdatePlayerSuppressionInServer()
    {
        for (auto& Pairs : NameToDeteBox)
        {
            int32 SourIndex = 0;
            int32 TargIndex = 0;
            FName ElecRing;
            if (!ParseLightName(Pairs.GetKey(), SourIndex, TargIndex, ElecRing))
            {
                continue;
            }

            FDetectBoxData& BoxData = Pairs.GetValue();
            TArray<AActor> BoxOverlapActors;
            // 玩家检测兜底：确保包含 Pawn 类型，避免配置缺失导致检测不到玩家
            TArray<EObjectTypeQuery> DetectObjectTypes = FenceConfig.ObjectTypes;
            if (DetectObjectTypes.IsEmpty())
            {
                DetectObjectTypes.AddUnique(EObjectTypeQuery::Pawn);
            }
            else if (!DetectObjectTypes.Contains(EObjectTypeQuery::Pawn))
            {
                DetectObjectTypes.AddUnique(EObjectTypeQuery::Pawn);
            }
            System::BoxOverlapActorsWithOrientation(BoxData.CenterLocation, 
                                                    FVector(BoxData.HalfLength, BoxData.HalfThickness, BoxData.HalfHeight), 
                                                    BoxData.Rotation, 
                                                    DetectObjectTypes, 
                                                    ANeonCharacterBase, 
                                                    TArray<AActor>(), 
                                                    BoxOverlapActors);

            bool bHasPlayerInThisLight = false;
            for (auto Pawn : BoxOverlapActors)
            {
                // 精筛：仅保留电网真实体积内的角色
                if (!IsActorInsideFenceVolume(Pawn, SourIndex, TargIndex, BoxData.HalfThickness))
                {
                    continue;
                }
                if (IsPlayerOnly(Pawn))
                {
                    Log(f"PlayerSuppression Hit: Light={Pairs.GetKey()} Pawn={Pawn.GetName()}");
                    bHasPlayerInThisLight = true;
                    break;
                }
            }

            const bool bPrevSuppressed = FriendlySuppressedByLight.Contains(Pairs.GetKey()) && FriendlySuppressedByLight[Pairs.GetKey()];
            if (bHasPlayerInThisLight != bPrevSuppressed)
            {
                FriendlySuppressedByLight.Add(Pairs.GetKey(), bHasPlayerInThisLight);
                SetFenceLightSuppressed(Pairs.GetKey(), bHasPlayerInThisLight);
                MulticastSetFenceLightSuppressed(Pairs.GetKey(), bHasPlayerInThisLight);
            }
        }
    }

    // 初始化胶囊体区域数据
    // 计算电网精筛：线性插值上下边界 + 横向厚度判断
    bool IsPointInsideFenceVolume(FVector Point, int32 SourIndex, int32 TargIndex, float HalfThickness)
    {
        // 获取电网中线（Mid）与上下边界（Low/High）
        const FVector MidStart = GetElecRingLocation(SourIndex, FenceConfig.ElectRingMid);
        const FVector MidEnd = GetElecRingLocation(TargIndex, FenceConfig.ElectRingMid);
        const FVector LowStart = GetElecRingLocation(SourIndex, FenceConfig.ElecRingLow);
        const FVector LowEnd = GetElecRingLocation(TargIndex, FenceConfig.ElecRingLow);
        const FVector HighStart = GetElecRingLocation(SourIndex, FenceConfig.ElectRingHigh);
        const FVector HighEnd = GetElecRingLocation(TargIndex, FenceConfig.ElectRingHigh);

        const FVector MidDir = MidEnd - MidStart;
        const float MidLenSq = MidDir.SizeSquared();
        if (MidLenSq <= KINDA_SMALL_NUMBER)
        {
            return false;
        }
        const FVector Dir = MidDir.GetSafeNormal();

        // 计算点在中线方向上的投影比例 t（不 clamp，用于剔除延长段）
        const float T = (Point - MidStart).DotProduct(MidDir) / MidLenSq;
        if (T < 0.0f || T > 1.0f)
        {
            // 超出中线范围，剔除延长盒体的多余区域
            return false;
        }

        // 按 t 线性插值出当前截面的上下边界
        const FVector LowAtT = LowStart + (LowEnd - LowStart) * T;
        const FVector HighAtT = HighStart + (HighEnd - HighStart) * T;

        // 上下方向
        FVector UpDir = (HighAtT - LowAtT).GetSafeNormal();
        const float Height = HighAtT.Distance(LowAtT);
        if (Height <= KINDA_SMALL_NUMBER)
        {
            return false;
        }

        // 计算点在上下方向的投影
        const float HeightProj = (Point - LowAtT).DotProduct(UpDir);
        if (HeightProj < 0.0f || HeightProj > Height)
        {
            // 超出上下边界
            return false;
        }

        // 计算横向方向并限制厚度
        FVector RightDir = Dir.CrossProduct(UpDir);
         
        if (RightDir.IsNearlyZero())
        {
            return false;
        }
        RightDir = RightDir.GetSafeNormal();
        const float SideProj = Math::Abs((Point - LowAtT).DotProduct(RightDir));
        if (SideProj > HalfThickness)
        {
            // 超出电网厚度
            return false;
        }

        return true;
    }

    // 角色进入检测：采样脚底/中心/头部，任一点在电网内即视为进入
    bool IsActorInsideFenceVolume(AActor Actor, int32 SourIndex, int32 TargIndex, float HalfThickness)
    {
        if (!IsValid(Actor))
        {
            return false;
        }

        const FVector CenterPoint = Actor.GetActorLocation();
        if (IsPointInsideFenceVolume(CenterPoint, SourIndex, TargIndex, HalfThickness))
        {
            return true;
        }

        UCapsuleComponent CapsuleComp = Cast<UCapsuleComponent>(Actor.GetComponentByClass(UCapsuleComponent));
        if (!IsValid(CapsuleComp))
        {
            return false;
        }

        const float HalfHeight = CapsuleComp.GetScaledCapsuleHalfHeight();
        const FVector HeadPoint = CenterPoint + FVector(0.0f, 0.0f, HalfHeight);
        const FVector FeetPoint = CenterPoint - FVector(0.0f, 0.0f, HalfHeight);

        if (IsPointInsideFenceVolume(HeadPoint, SourIndex, TargIndex, HalfThickness))
        {
            return true;
        }
        if (IsPointInsideFenceVolume(FeetPoint, SourIndex, TargIndex, HalfThickness))
        {
            return true;
        }

        return false;
    }

    // Tick胶囊体检测 OnlyClient
    UFUNCTION()
    void DetectCapsuleAreaInClient(float DeltaTime)
    {
        // 遍历每个检测区域
        for (auto& Pairs : NameToDeteBox)
        {
            int32 SourIndex = 0;
            int32 TargIndex = 0;
            FName ElecRing;
            if (!ParseLightName(Pairs.GetKey(), SourIndex, TargIndex, ElecRing))
            {
                continue;
            }

            FDetectBoxData& BoxData = Pairs.GetValue();
            const bool bSuppressed = FriendlySuppressedByLight.Contains(Pairs.GetKey()) && FriendlySuppressedByLight[Pairs.GetKey()];
            if (bSuppressed)
            {
                BoxData.bCurrOccupied = false;
                BoxData.bPrevOccupied = false;
                continue;
            }
            TArray<AActor> BoxOverlapActors;
            // 盒体广相检测（性能好，后续精筛）
            System::BoxOverlapActorsWithOrientation(BoxData.CenterLocation, 
                                                    FVector(BoxData.HalfLength, BoxData.HalfThickness, BoxData.HalfHeight), 
                                                    BoxData.Rotation, 
                                                    FenceConfig.ObjectTypes, 
                                                    ANeonCharacterBase, 
                                                    TArray<AActor>(), 
                                                    BoxOverlapActors);
            if (FenceConfig.bDrawDebug)
            {
                System::DrawDebugBox(BoxData.CenterLocation, FVector(BoxData.HalfLength, BoxData.HalfThickness, BoxData.HalfHeight), FLinearColor::Green, BoxData.Rotation, 5.0);
            }
            
            // 更新当前帧的占据状态
            bool bHasHostile = false;
            for (auto Pawn : BoxOverlapActors)
            {
                if (!IsActorInsideFenceVolume(Pawn, SourIndex, TargIndex, BoxData.HalfThickness))
                {
                    continue;
                }
                if (!IsFriendlyOrPlayer(Pawn))
                {
                    bHasHostile = true;
                    break;
                }
            }
            BoxData.bCurrOccupied = bHasHostile;
            // 判断状态是否发生翻转
            if (BoxData.bPrevOccupied != BoxData.bCurrOccupied)
            {
                // 特效状态切换（对整段电网的三层一起切）
                SetResidentToHitForSegment(SourIndex, TargIndex, BoxData.bCurrOccupied);
                BoxData.bPrevOccupied = BoxData.bCurrOccupied;
            }

            // 触碰瞬间播放爆闪特效
            for(auto Pawn : BoxOverlapActors)
            {
                const bool bSuppressedTouch = FriendlySuppressedByLight.Contains(Pairs.GetKey()) && FriendlySuppressedByLight[Pairs.GetKey()];
                if (bSuppressedTouch) continue;
                if (IsFriendlyOrPlayer(Pawn)) continue;
                ANeonCharacterBase NeonPawn = Cast<ANeonCharacterBase>(Pawn);
                if (!IsActorInsideFenceVolume(Pawn, SourIndex, TargIndex, BoxData.HalfThickness))
                {
                    continue;
                }
                if (IsValid(NeonPawn) && NeonPawn.IsAlive())
                {
                    FVector PawnLocation = Pawn.GetActorLocation();
                    FVector LightLocation = BoxData.CenterLocation;
                    FVector ExplosionPoint = FVector(PawnLocation.X, PawnLocation.Y, LightLocation.Z);

                    // 播放触碰特效
                    PlayLightingExplosion(FenceConfig.TouchEffect.Get(), ExplosionPoint);
                    
                    // 播放触碰音频
                    PlayAKSound(FenceConfig.TouchAudio.Get(), ExplosionPoint);
                }
            }
        }
    }

    // Tick胶囊体检测 OnlyDS
    UFUNCTION()
    void DetectCapsuleAreaInServer(float DeltaTime)
    {
        // 已被检测到的Pawn, 避免重复施加伤害
        TArray<TWeakObjectPtr<AActor>> DetectedPawns;
        DetectedPawns.Empty();

        // 遍历每个检测区域
        for (auto& Pairs : NameToDeteBox)
        {
            int32 SourIndex = 0;
            int32 TargIndex = 0;
            FName ElecRing;
            if (!ParseLightName(Pairs.GetKey(), SourIndex, TargIndex, ElecRing))
            {
                continue;
            }

            FDetectBoxData& BoxData = Pairs.GetValue();
            TArray<AActor> BoxOverlapActors;
            // 盒体广相检测（性能好，后续精筛）
            System::BoxOverlapActorsWithOrientation(BoxData.CenterLocation, 
                                                    FVector(BoxData.HalfLength, BoxData.HalfThickness, BoxData.HalfHeight), 
                                                    BoxData.Rotation, 
                                                    FenceConfig.ObjectTypes, 
                                                    ANeonCharacterBase, 
                                                    TArray<AActor>(), 
                                                    BoxOverlapActors);
            const bool bSuppressed = FriendlySuppressedByLight.Contains(Pairs.GetKey()) && FriendlySuppressedByLight[Pairs.GetKey()];
            if (bSuppressed) continue;

            // 伤害逻辑
            for (auto Pawn : BoxOverlapActors)
            {
                if (!IsActorInsideFenceVolume(Pawn, SourIndex, TargIndex, BoxData.HalfThickness))
                {
                    continue;
                }
                if (IsFriendlyOrPlayer(Pawn)) continue;
                ANeonCharacterBase NeonPawn = Cast<ANeonCharacterBase>(Pawn);
                if (IsValid(NeonPawn) && !(DetectedPawns.Contains(NeonPawn)))
                {
                    // 避免重复施加伤害
                    DetectedPawns.AddUnique(NeonPawn);
                    MakeDamageContext(NeonPawn, BoxData, BoxOverlapActors);  
                }
            }
        }
    }

    void SetFenceLightSuppressed(FName LightName, bool bSuppressed)
    {
        FDetectBoxData BoxData;
        if (NameToDeteBox.Find(LightName, BoxData))
        {
            BoxData.bCurrOccupied = false;
            BoxData.bPrevOccupied = false;
        }

        if (bSuppressed)
        {
            AkGameplay::StopActor(this);
        }
        else
        {
            if (bAllLinked)
            {
                PlayAKSoundForActor(FenceConfig.ResidentAudio.Get(), this);
            }
        }
    }

    UFUNCTION(NetMulticast, Unreliable)
    void MulticastSetFenceLightSuppressed(FName LightName, bool bSuppressed)
    {
        if (GetWorld().GetNetMode() == ENetMode::NM_DedicatedServer) return;

        const bool bPrevSuppressed = FriendlySuppressedByLight.Contains(LightName) && FriendlySuppressedByLight[LightName];
        FriendlySuppressedByLight.Add(LightName, bSuppressed);

        int32 SourIndex = 0;
        int32 TargIndex = 0;
        FName ElecRing;
        if (!ParseLightName(LightName, SourIndex, TargIndex, ElecRing))
        {
            return;
        }
        FLightningData& LightningData = FindLightningData(SourIndex, TargIndex, ElecRing);
        if (bSuppressed)
        {
            // 进入抑制：三层电流一起隐藏
            TArray<FName> Rings;
            Rings.Add(FenceConfig.ElecRingLow);
            Rings.Add(FenceConfig.ElectRingMid);
            Rings.Add(FenceConfig.ElectRingHigh);
            for (auto Ring : Rings)
            {
                FName LightNameForRing = ConvertToLightName(SourIndex, TargIndex, Ring);
                FLightningData& RingLightningData = FindLightningData(SourIndex, TargIndex, Ring);
                SetNiagaraState(RingLightningData.S2TNiagaraComp, false, false);
                SetNiagaraState(RingLightningData.T2SNiagaraComp, false, false);
                SetNiagaraState(RingLightningData.ResidentNiagaraComp, false, false);
                SetNiagaraState(RingLightningData.HitNiagaraComp, false, false);
                LinkEffectRemainTime.Remove(LightNameForRing);
            }
            
            if (!bHasSuppressedOnce)
            {
                bHasSuppressedOnce = true;
                AkGameplay::StopActor(this);
                AkGameplay::PostEventAtLocation(FenceConfig.RecycleAudio.Get(), GetActorLocation(), FRotator::ZeroRotator);
            }
        }
        else
        {
            if (LightningData.bLinked)
            {
                SetNiagaraState(EnsureNiagaraComponent(LightningData, false), true, true);
                SetNiagaraState(LightningData.HitNiagaraComp, false, false);
            }

            if (bPrevSuppressed)
            {
                TArray<FName> Rings;
                Rings.Add(FenceConfig.ElecRingLow);
                Rings.Add(FenceConfig.ElectRingMid);
                Rings.Add(FenceConfig.ElectRingHigh);
                
                for (auto Ring : Rings)
                {
                    FName LightNameForRing = ConvertToLightName(SourIndex, TargIndex, Ring);
                    FLightningData& RingLightningData = FindLightningData(SourIndex, TargIndex, Ring);
                    FName RingSocketName = GetRingSocketName(Ring);
                    FVector StartPoint = FVector::ZeroVector;
                    FVector EndPoint = FVector::ZeroVector;
                    USkeletalMeshComponent SourMesh = GetMeshCompByIndex(SourIndex);
                    if (IsValid(SourMesh))
                    {
                        StartPoint = SourMesh.GetSocketLocation(RingSocketName);
                    }
                    USkeletalMeshComponent TargMesh = GetMeshCompByIndex(TargIndex);
                    if (IsValid(TargMesh))
                    {
                        EndPoint = TargMesh.GetSocketLocation(RingSocketName);
                    }
                    Log(f"LinkingEffect Restore: Light={LightNameForRing} Sour={SourIndex} Targ={TargIndex} Ring={RingSocketName} Start={StartPoint} End={EndPoint}");
                    RingLightningData.SourPoint = StartPoint;
                    RingLightningData.TargPoint = EndPoint;
                    UpdateLightingPosition(RingLightningData, EndPoint, StartPoint);
                    // 先播放连接特效（Mid 不需要 0.5s 连接特效），再确保常驻电流显示
                    const bool bIsMidRing = (Ring == FenceConfig.ElectRingMid);
                    if (!bIsMidRing)
                    {
                        SetNiagaraState(RingLightningData.S2TNiagaraComp, true, true);
                    }
                    else
                    {
                        SetNiagaraState(RingLightningData.S2TNiagaraComp, false, false);
                    }
                    SetNiagaraState(RingLightningData.T2SNiagaraComp, false, false);
                    SetNiagaraState(EnsureNiagaraComponent(RingLightningData, false), true, true);
                    SetNiagaraState(RingLightningData.HitNiagaraComp, false, false);
                    if (!bIsMidRing)
                    {
                        LinkEffectRemainTime.Add(LightNameForRing, 0.5f);
                    }
                }

                const FVector ExplosionPoint = (LightningData.SourPoint + LightningData.TargPoint) / 2.0f;
                PlayLightingExplosion(FenceConfig.ExplosionEffect.Get(), ExplosionPoint);
                PlayAKSound(FenceConfig.ExplosionAudio.Get(), ExplosionPoint);
            }
        }
    }

    // 伤害逻辑
    UFUNCTION()
    void MakeDamageContext(ANeonCharacterBase Pawn, FDetectBoxData BoxData, TArray<AActor> OverlapActors)
    {
        // 从电网中心朝外做一次短射线，用于命中点/朝向
        FVector TouchPoint = Pawn.GetActorLocation();
        FVector OutDir = (TouchPoint - BoxData.CenterLocation).GetSafeNormal();
        FVector TraceStart = TouchPoint - OutDir * 100.0f;

        // 射线检测
        FHitResult OutHitResult;
        const auto DebugType = FenceConfig.bDrawDebug ? EDrawDebugTrace::ForDuration : EDrawDebugTrace::None;
        TArray<AActor> ActorsToIgnore = OverlapActors;
		GlobalFunctionLibrary::CheckLineOfSight(Pawn, TraceStart, TouchPoint, ECollisionChannel::ECC_Visibility, DebugType, OutHitResult, ActorsToIgnore);
			
        // 施加伤害
        ApplyDamageToTarget(Pawn, OutHitResult);
        // 仅在存活时施加Buff
        if (Pawn.IsAlive())
        {
            ApplyElecBuffToTarget(Pawn, OutHitResult);  
        }
    }

    // 施加伤害到目标
    UFUNCTION()
    void ApplyDamageToTarget(ANeonCharacterBase Target, FHitResult HitResult)
	{
        // 构造伤害上下文
		FNeonDamageContext DamageContext;
		DamageContext.Instigator = GetOwner();
		DamageContext.DamageCauser = this;
		DamageContext.DamageHitResult = HitResult;
		DamageContext.Damage = FenceConfig.CommonDamageConfig.Damage;
        DamageContext.DamageTypeTag = FenceConfig.CommonDamageConfig.DamageTypeTag;
        DamageContext.CommonDamageInfo = FenceConfig.CommonDamageConfig.CommonDamageInfo;

        // 施加伤害
		UNeonHitCommon::ApplyDamage(Target, DamageContext);
	}

    // 施加电击Buff到目标
    UFUNCTION()
	void ApplyElecBuffToTarget(ANeonCharacterBase Target, FHitResult HitResult)
	{
        //AI队友不要施加减速
        if(Neon::IsFriendlyAI(Target)) return;
		UNeonBuffManagerSubsystem BuffManager = UNeonBuffManagerSubsystem::Get();
		if (!IsValid(BuffManager)) return;
        if (!FenceConfig.bIsApplyBuff) return;

        FBuffContext BuffContext;
        BuffContext.HitResult = HitResult;

        // 电击减速与电流缠绕 buff
        BuffManager.AddBuff(Target, FenceConfig.ElecBuffConfig, BuffContext, GetOwner());
	}

    UFUNCTION()
    void RecycleElecFenceInServer()
    {
        Log("SetTimerByName RecycleElecFenceInServer");   
        // 停止tick
        SetActorTickEnabled(false);

        // 调用到C++
        RecycleElecMissile();

        // 设置生命周期
        SetLifeSpan(0.5f);
    }

    UFUNCTION(NetMulticast, Unreliable)
    void MulticastPlayRecycleMissileAnim()
    {
        if(GetWorld().GetNetMode() == ENetMode::NM_DedicatedServer) return;
        if(!IsValid(MissileConfig)) return;
        if(!IsValid(MissileConfig.MissileCloseAnimSeq.Get())) return;
        TArray<AActor> OutMissiles;
        GetElecMissiles(OutMissiles);
        for (auto ElecMissile : OutMissiles)
        {
            ANeonScriptElecMissile Missile = Cast<ANeonScriptElecMissile>(ElecMissile);
            if (IsValid(Missile))
            {
                Missile.PlayMissileAnimSeq(MissileConfig.MissileCloseAnimSeq.Get());
            }
        }
    }

    UFUNCTION()
    void RecycleElecFenceInClient()
    {
        Log("SetTimerByName RecycleElecFenceInclient");   
        for (auto& Pairs : NameToLightData)
        {
            FLightningData& LigtningData = Pairs.GetValue();
            if (IsValid(LigtningData.ResidentNiagaraComp))
            {
                LigtningData.ResidentNiagaraComp.SetVisibility(false);
            }
            
            if (IsValid(LigtningData.HitNiagaraComp))
            {
                LigtningData.HitNiagaraComp.SetVisibility(false);
            }

            if (IsValid(LigtningData.S2TNiagaraComp))
            {
                LigtningData.S2TNiagaraComp.SetVisibility(false);
            }

            if (IsValid(LigtningData.T2SNiagaraComp))
            {
                LigtningData.T2SNiagaraComp.SetVisibility(false);
            }
        }

        // 停止所有音效
        AkGameplay::StopActor(this);
        
        // 播放断开连接音效
        AkGameplay::PostEventAtLocation(FenceConfig.RecycleAudio.Get(), GetActorLocation(), FRotator::ZeroRotator);
        
        // 设置生命周期
        SetLifeSpan(0.5f);
    }

    UNeonAbilityLogicHelperControllerComponent GetAbilityLogicComp()
    {
        auto NeonPawn = Cast<ANeonCharacterBase>(GetOwner());
        if (IsValid(NeonPawn))
        {
            TArray<UNeonAbilityLogicHelperControllerComponent> Components = LyraSystem::FindComponentsByClass(NeonPawn, UNeonAbilityLogicHelperControllerComponent, true);
            if (!Components.IsEmpty())
            {
                return Components[0];
            }
        }

        return nullptr;
    }
}
