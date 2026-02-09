/*
    负责产生范围崇瘴的组件
    具体配置见细节面板
    void SetData(EFogLevel,bool)    负责开启/切换等级
    void OpenFog()                  开启祟瘴
    void CloseFog()                 关闭祟瘴
    void MiasmaPoisonFogTick(float) Tick轮询逻辑,组件Owner调用
*/
UCLASS()
class UMiasmaPoisonFogComponent : UNiagaraComponent
{
    //状态
    //UPROPERTY(Replicated,BlueprintHidden)
    
    EFogState FogState;

    float FogRate;

    //出现过程持续时间
    UPROPERTY(Category = "MiasmaPoisonFog")
    float FogInitTime = 5;
    //消失过程持续时间
    UPROPERTY(Category = "MiasmaPoisonFog")
    float FogCloseTime = 5;
    //祟瘴初始等级
    UPROPERTY(ReplicatedUsing = OnRep_CurrentLevel, Category = "MiasmaPoisonFog")
    EFogLevel FogLv = EFogLevel::LV1;
    //等级配置
    UPROPERTY(Category = "MiasmaPoisonFog")
    TMap<EFogLevel,FFogLevelData> FogLevelMap;
    //切换等级持续时间
    UPROPERTY(Category = "MiasmaPoisonFog")
    float ChangeTime = 5;
    float ChangingTime = 0;

    // 影响御瘴值的GE
    UPROPERTY(BlueprintReadWrite, Category = "MiasmaPoisonFog")
    TSubclassOf<UGameplayEffect> MiasmaLv1GEClass;
    // 影响御瘴值的GE
    UPROPERTY(BlueprintReadWrite, Category = "MiasmaPoisonFog")
    TSubclassOf<UGameplayEffect> MiasmaLv2GEClass;
    // 影响御瘴值的GE
    UPROPERTY(BlueprintReadWrite, Category = "MiasmaPoisonFog")
    TSubclassOf<UGameplayEffect> MiasmaLv3GEClass;
    // 影响御瘴值的GE
    UPROPERTY(BlueprintReadWrite, Category = "MiasmaPoisonFog")
    TSubclassOf<UGameplayEffect> MiasmaLv4GEClass;
    // 影响御瘴值的GE
    UPROPERTY(BlueprintReadWrite, Category = "MiasmaPoisonFog")
    TSubclassOf<UGameplayEffect> MiasmaLv5GEClass;
    UPROPERTY(BlueprintHidden)
    TMap<FActiveGameplayEffectHandle, UAbilitySystemComponent> ActiveEffectHandles;

    FFogLevelData CurData;
    FFogLevelData ToData;

    //bool bPlayerOutside = true;

    UPROPERTY(BlueprintHidden)
    TArray<AActor> PlayerInMiasma;

    UPROPERTY(EditAnywhere, Category = "MiasmaPoisonFog")
    bool bUseExternalOverlap = false;

    //祟瘴开始衰减的距离
    UPROPERTY(Meta=(units="cm"), Category = "MiasmaPoisonFog")
    float StartReduceDistance = 12000.0f;
    //祟瘴停止衰减的距离
    UPROPERTY(Meta=(units="cm"), Category = "MiasmaPoisonFog")
    float StopReduceDistance = 20000.0f;
    //祟瘴最小透明度
    UPROPERTY(Category = "MiasmaPoisonFog")
    float MinOpactity = 0.5f;
    float OpactityScale = 1.0f;

    UPROPERTY()
    UNiagaraComponent NiagaraFX01;
    //黑线FX在人物前方的距离
    UPROPERTY(Meta=(units="cm"), Category = "MiasmaPoisonFog")
    float LineFXDistance = 700.0f;

    private bool bIsInClient;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        bIsInClient = Neon::IsClientOrStandalone(this);
        NiagaraFX01 = GetChildComponentByClass(UNiagaraComponent);
    }

    UFUNCTION()
    void SetUseExternalOverlap(bool bEnable)
    {
        if (!GetOwner().HasAuthority())
        {
            return;
        }
        bUseExternalOverlap = bEnable;
    }

    UFUNCTION()
    void ExternalEnterMiasma(APawn PawnTarget)
    {
        if (!GetOwner().HasAuthority() || !bUseExternalOverlap)
        {
            return;
        }
        if (!IsValid(PawnTarget))
        {
            return;
        }

        if (PlayerInMiasma.AddUnique(PawnTarget))
        {
            OnStayInMiasma(PawnTarget);
        }
    }

    UFUNCTION()
    void ExternalExitMiasma(APawn PawnTarget)
    {
        if (!GetOwner().HasAuthority() || !bUseExternalOverlap)
        {
            return;
        }
        if (!IsValid(PawnTarget))
        {
            return;
        }

        if (PlayerInMiasma.Contains(PawnTarget))
        {
            PlayerInMiasma.Remove(PawnTarget);
            OnStayOutMiasma(PawnTarget);
        }
    }

    UFUNCTION()
    void OnRep_CurrentLevel(EFogLevel OldLevel)
    {
        Log(n"MiasmaPoisonFog", "Miasma Fog Level Change  OnRep_CurrentLevel " + FogLv + (GetOwner().HasAuthority() ? "Server." : "Client."));
        SetData(FogLv, true);
    }

    UFUNCTION()
    void SetLevel(EFogLevel L)
    {
        if(GetOwner().HasAuthority())
        {
            FogLv = L;
            OnRep_CurrentLevel(L);
        }
    }

    /*
        设置崇瘴数据
            Lv              等级
            bLvChange=true  切换等级
            bLvChange=false 初始化
    */
    UFUNCTION()
    void SetData(EFogLevel Lv,bool bLvChange = false)
    {
        if(bLvChange)
        {
            CurData = GetLevelData(FogLv);
            ToData = GetLevelData(Lv);
            //FogLv = Lv;
            ChangingTime = ChangeTime;
            FogState = EFogState::Changing;
            Log(n"MiasmaPoisonFog", "Miasma Fog Level Change   " + FogLv + (GetOwner().HasAuthority() ? "Server." : "Client."));
            ChangePlayerInMiasma();
        }else if(!bLvChange)
        {
            FogRate = 0;
            //FogLv = Lv;
            FogState = EFogState::Start;
            CurData = GetLevelData(FogLv);
            SetFogData();
            FogState = EFogState::Opening;
            Log(n"MiasmaPoisonFog", "Start Spawn Miasma Fog " + (GetOwner().HasAuthority() ? "MiasmaServer." : "MiasmaClient."));
        }
    }
    
    //开启祟瘴
    UFUNCTION()
    void OpenFog()
    {
        Log(n"MiasmaPoisonFog", "Start OpenFog Miasma Fog "+ (GetOwner().HasAuthority() ? "MiasmaServer." : "MiasmaClient."));
        SetData(FogLv);
    }

    //开始关闭祟瘴的生成
    UFUNCTION()
    void CloseFog()
    {
        FogRate = CurData.NsFogData.Opactity;
        FogState = EFogState::Closeing;
        Log(n"MiasmaPoisonFog", "Start Closeing Miasma Fog "+ (GetOwner().HasAuthority() ? "MiasmaServer." : "MiasmaClient."));
    }
    
    //轮询tick逻辑，Owner调用 
    UFUNCTION()
    void MiasmaPoisonFogTick(float DeltaSeconds)
    {
        if(FogState == EFogState::Opening)
        {//切换中 开启
            FogRate = FogRate + (DeltaSeconds/FogInitTime) * CurData.NsFogData.Opactity;
            if(FogRate > CurData.NsFogData.Opactity)
            {
                Log(n"MiasmaPoisonFog", "EFogState::Opening "+ (GetOwner().HasAuthority() ? "MiasmaServer." : "MiasmaClient."));
                FogRate = CurData.NsFogData.Opactity;
                FogState = EFogState::Open;
                if(bIsInClient)
                {
                    ViewUtil::ShowWnd(GameMainWndName::WBP_Status_Miasama);
                }
                FogState = EFogState::Open;
            }
            SetNiagaraVariableFloat("Opacity",FogRate);
        }
        else if(FogState == EFogState::Open)
        {//祟瘴值相关  开启/关闭/切换中 暂不列入考虑
            PoisonJudgment();
            CameraFXJudgement();
        }
        else if(FogState == EFogState::Closeing)
        {//切换中 关闭
            FogRate = FogRate - (DeltaSeconds/FogCloseTime) * CurData.NsFogData.Opactity * OpactityScale;
            if(FogRate < 0)
            {
                Log(n"MiasmaPoisonFog", "EFogState::Closeing "+ (GetOwner().HasAuthority() ? "MiasmaServer." : "MiasmaClient."));
                FogRate = 0;
                FogState = EFogState::Close;
                //取消ge？  多个雾气重叠？？
                RemoveAllPlayerInMiasma();
                SetNiagaraVariableFloat("Opacity",0.0f);
            }
            SetNiagaraVariableFloat("Opacity",FogRate);
        }else if(FogState == EFogState::Changing)
        {//切换中 更改等级
            ChangeFogData(DeltaSeconds);
            PoisonJudgment();
            CameraFXJudgement();
        }

        if(!GetOwner().HasAuthority() && FogState != EFogState::Closeing && FogState != EFogState::Close)
        {
            float Dis =  GetLocalPlayerDistance();
            if(Dis <= StartReduceDistance)
            {
                OpactityScale = 1.0f;
            }
            else if(Dis >= StopReduceDistance)
            {
                OpactityScale = MinOpactity;
            }
            else
            {
                float Alpha = (Dis - StartReduceDistance) / (StopReduceDistance - StartReduceDistance);
                OpactityScale = Math::Lerp(1.0f, MinOpactity, Alpha);
            }
            SetNiagaraVariableFloat("Opacity",CurData.NsFogData.Opactity * OpactityScale);

            //跟随粒子
            if(IsValid(GetChildComponentLine()))
            {
                if(Dis <= CurData.NsFogData.LogicRadius * 100)
                {
                    if(NiagaraFX01.IsActive())
                    {
                        NiagaraFX01.SetWorldLocation(GetLocalPlayerForwardLocation());
                    }
                    else
                    {
                        NiagaraFX01.SetHiddenInGame(false);
                        NiagaraFX01.SetActive(true, true);
                        Log(n"MiasmaPoisonFog", "LineFX Active true"+ (GetOwner().HasAuthority() ? "MiasmaServer." : "MiasmaClient."));
                    }
                }
                else
                {
                    if(!NiagaraFX01.bHiddenInGame)
                    {
                        NiagaraFX01.SetActive(false, true);
                        NiagaraFX01.SetHiddenInGame(true);
                        Log(n"MiasmaPoisonFog", "LineFX Active false"+ (GetOwner().HasAuthority() ? "MiasmaServer." : "MiasmaClient."));
                    }
                }
            }
        }
    }

    //范围相关的判断逻辑
    private void PoisonJudgment()
    {
        if(GetOwner().HasAuthority())
        {
            if (bUseExternalOverlap)
            {
                return;
            }

            AGameStateBase GS =  Gameplay::GetGameState();
            if(!IsValid(GS)) return;
            TArray<TObjectPtr<APlayerState>> PlayerStates =  GS.PlayerArray;
            for(auto ps : PlayerStates)
            {
                if(IsValid(ps.Get()))
                {
                    APawn Player = ps.Get().GetPawn();
                    if(IsInPosion(Player))
                    {
                        if(PlayerInMiasma.AddUnique(Player))
                        {
                            Log(n"MiasmaPoisonFog", "Player Inside Miasma Fog" + FogLv + "--" + Player.GetName() + (GetOwner().HasAuthority() ? "MiasmaServer." : "MiasmaClient."));
                            OnStayInMiasma(Player);
                        }
                    }
                    else
                    {
                        if(IsValid(Player))
                        {
                            if(PlayerInMiasma.Contains(Player))
                            {
                                Log(n"MiasmaPoisonFog", "Player Outside Miasma Fog " + Player.GetName() + (GetOwner().HasAuthority() ? "MiasmaServer." : "MiasmaClient."));
                                PlayerInMiasma.Remove(Player);
                                OnStayOutMiasma(Player);
                            }
                        }
                    }
                }
            }
        }
    }
    //是否处于祟瘴中
    private bool IsInPosion(AActor TargetActor)
    {
        //获取人物距离中心的距离(米)
        if(!IsValid(TargetActor)) return false;
        FVector PlayerLoc = TargetActor.GetActorLocation();
        float Len = PlayerLoc.Distance(GetOwner().GetActorLocation())/100.0f;

        return Len <= CurData.NsFogData.LogicRadius;
    }


    //施加对应的GE
    private void ApplyEffectToTarget(AActor TargetActor, TSubclassOf<UGameplayEffect> GEClass)
    {
        UAbilitySystemComponent TargetASC = UAbilitySystemComponent::Get(TargetActor);
        if (!IsValid(TargetASC)) return;

        FGameplayEffectContextHandle EffectContextHandle = TargetASC.MakeEffectContext();

        EffectContextHandle.AddSourceObject(GetOwner());

        int32 EffectLv = int32(GetLevelData(FogLv).MiasmaLevel);
        Log(n"MiasmaPoisonFog", "ApplyEffectToTarget  "+ FogLv + " MiasmaLevel: " + EffectLv +(GetOwner().HasAuthority() ? "  MiasmaServer." : "  MiasmaClient."));
        const FGameplayEffectSpecHandle EffectSpecHandle = TargetASC.MakeOutgoingSpec(GEClass, EffectLv, EffectContextHandle);

        const FActiveGameplayEffectHandle ActiveEffectHandle = TargetASC.ApplyGameplayEffectSpecToSelf(EffectSpecHandle);

        ActiveEffectHandles.Add(ActiveEffectHandle, TargetASC);

    }

    //等级切换中的逻辑，涉及高等级毒覆盖低等级毒
    private void ChangePlayerInMiasma()
    {
        if(!GetOwner().HasAuthority()) return;
        for(auto player : PlayerInMiasma)
        {
            if(IsValid(player))
            {
                OnStayOutMiasma(player);
                OnStayInMiasma(player);
            }
        }
    }

    private void OnStayInMiasma(AActor TargetActor)
    {
        if(GetOwner().HasAuthority())
        {
            ApplyEffectToTarget(TargetActor, GetMisamaEffect(GetLevelData(FogLv).MiasmaLevel));
            Log(n"MiasmaPoisonFog", " "+ CurData.MiasmaLevel + " " + (GetOwner().HasAuthority() ? "MiasmaServer." : "MiasmaClient."));
        }
        
    }

    private void OnStayOutMiasma(AActor TargetActor)
    {
        if(!GetOwner().HasAuthority()) return;

        UAbilitySystemComponent TargetASC = UAbilitySystemComponent::Get(TargetActor);
        if (!IsValid(TargetASC)) return;

        TArray<FActiveGameplayEffectHandle> HandleToRemove;
        for(auto HandlePair : ActiveEffectHandles)
        {
            if(TargetASC == HandlePair.GetValue())
            {
                TargetASC.RemoveActiveGameplayEffect(HandlePair.GetKey(), 1);
                HandleToRemove.Add(HandlePair.GetKey());
            }
        }

        for(auto Handle : HandleToRemove)
        {
            ActiveEffectHandles.Remove(Handle);
        }

        
    }

    private void RemoveAllPlayerInMiasma()
    {
        Log(n"MiasmaPoisonFog", "RemoveAllPlayerInMiasma " + (GetOwner().HasAuthority() ? "MiasmaServer." : "MiasmaClient."));
        for(auto player : PlayerInMiasma)
        {
            if(IsValid(player))
            {
                Log(n"MiasmaPoisonFog", "Miasma Fog Close RemoveAll" + player.GetName());
                OnStayOutMiasma(player);
            }
        }
        PlayerInMiasma.Empty();

        APawn PlayerPawn =  Gameplay::GetPlayerPawn(0);
        if(IsValid(PlayerPawn))
        {
            //后处理
            auto PoatProcessMgrCom = UNeonCameraPostProcessMgrComponent::FindNeonCameraPostProcessMgrComponent(PlayerPawn);
            if(IsValid(PoatProcessMgrCom))
            {
                Log(n"MiasmaPoisonFog", "Miasma Fog Remove PostProcess " + PlayerPawn.GetName());
                PoatProcessMgrCom.EndCameraPostProcessByTag(GameplayTags::CameraPostProcess_PlayerInPoisonMiasma);
                bPlayerInMiasma = false;
            }
        }
    }

    //具体修改数值
    UFUNCTION()
    private void SetFogData()
    {
        if(GetOwner().HasAuthority()) return;
        SetNiagaraVariableFloat("Hue",CurData.NsFogData.Hue);
        SetNiagaraVariableFloat("Saturation",CurData.NsFogData.Saturation);
        SetNiagaraVariableFloat("PointSpawCount",CurData.NsFogData.PointSpawCount);
        SetNiagaraVariableFloat("SmokeSpawCount",CurData.NsFogData.SmokeSpawCount);
        SetNiagaraVariableFloat("Opacity",CurData.NsFogData.Opactity * OpactityScale);
        SetNiagaraVariableFloat("Radius",CurData.NsFogData.Radius * 100);
        SetNiagaraVariableFloat("Height",CurData.NsFogData.Height * 100);
        SetNiagaraVariableFloat("SmokeScale",CurData.NsFogData.SmokeScale);
        SetNiagaraVariableFloat("PointScale",CurData.NsFogData.PointScale);
        Activate(true);
    }
    //数值改变逻辑
    private void ChangeFogData(float DeltaSeconds)
    {
        if(GetOwner().HasAuthority()) return;
        float LerpRate = 0.07;
        CurData.NsFogData.Hue =  Math::Lerp(CurData.NsFogData.Hue,ToData.NsFogData.Hue,LerpRate);
        CurData.NsFogData.Saturation = Math::Lerp(CurData.NsFogData.Saturation,ToData.NsFogData.Saturation,LerpRate);
        CurData.NsFogData.PointSpawCount = Math::Lerp(CurData.NsFogData.PointSpawCount,ToData.NsFogData.PointSpawCount,LerpRate);
        CurData.NsFogData.SmokeSpawCount = Math::Lerp(CurData.NsFogData.SmokeSpawCount,ToData.NsFogData.SmokeSpawCount,LerpRate);
        CurData.NsFogData.Opactity = Math::Lerp(CurData.NsFogData.Opactity,ToData.NsFogData.Opactity,LerpRate);
        CurData.NsFogData.Radius = Math::Lerp(CurData.NsFogData.Radius,ToData.NsFogData.Radius,LerpRate);
        CurData.NsFogData.LogicRadius = Math::Lerp(CurData.NsFogData.LogicRadius,ToData.NsFogData.LogicRadius,LerpRate);
        CurData.NsFogData.Height = Math::Lerp(CurData.NsFogData.Height,ToData.NsFogData.Height,LerpRate);
        CurData.NsFogData.SmokeScale = Math::Lerp(CurData.NsFogData.SmokeScale,ToData.NsFogData.SmokeScale,LerpRate);
        CurData.NsFogData.PointScale = Math::Lerp(CurData.NsFogData.PointScale,ToData.NsFogData.PointScale,LerpRate);

        SetFogData();

        ChangingTime = ChangingTime - DeltaSeconds;
        if(ChangingTime < 0)
        {
            ChangingTime = 0;
            FogState = EFogState::Open;
            CurData = ToData;
            SetFogData();
        }
        
    }

    float GetLocalPlayerDistance()
    {
        APawn PlayerPawn =  Gameplay::GetPlayerPawn(0);
        if(IsValid(PlayerPawn))
        {
            FVector PlayerDistance = GetOwner().GetActorLocation() - PlayerPawn.GetActorLocation();
            return PlayerDistance.Size();
        }
        return 1.0f;
    }

    FVector GetLocalPlayerForwardLocation()
    {
        APawn PlayerPawn =  Gameplay::GetPlayerPawn(0);
        if(IsValid(PlayerPawn))
        {
            FVector ForWard = PlayerPawn.GetLocalViewingPlayerController().GetActorForwardVector();
            ForWard.Z = 0;
            ForWard = ForWard.GetSafeNormal();
            return PlayerPawn.GetActorLocation() + ForWard * LineFXDistance;
        }
        if(IsValid(GetChildComponentLine()))
        {
            NiagaraFX01.SetActive(false, true);
        }
        return FVector::ZeroVector;
    }
    
    FFogLevelData GetLevelData(EFogLevel Lv)
    {
        
        if(FogLevelMap.Contains(Lv))
        {
            return FogLevelMap[Lv];
        }
        return FogLevelMap[EFogLevel::LV1];
    }

    TSubclassOf<UGameplayEffect> GetMisamaEffect(EMiasmaLevel lv)
    {
        if(lv == EMiasmaLevel::LV1)
        {
            return MiasmaLv1GEClass;
        }
        else if(lv == EMiasmaLevel::LV2)
        {
            return MiasmaLv2GEClass;
        }
        else if(lv == EMiasmaLevel::LV3)
        {
            return MiasmaLv3GEClass;
        }
        else if(lv == EMiasmaLevel::LV4)
        {
            return MiasmaLv4GEClass;
        }
        else if(lv == EMiasmaLevel::LV5)
        {
            return MiasmaLv5GEClass;
        }
        return MiasmaLv1GEClass;
    }

    UNiagaraComponent GetChildComponentLine()
    {
        if(IsValid(NiagaraFX01))
        {
            return NiagaraFX01;
        }
        else
        {
            NiagaraFX01 = this.GetChildComponentByClass(UNiagaraComponent);
            return NiagaraFX01;
        }
    }

    bool bPlayerInMiasma = false;
    void CameraFXJudgement()
    {
        if(GetOwner().HasAuthority()) return;
        APawn PlayerPawn =  Gameplay::GetPlayerPawn(0);
        if(IsValid(PlayerPawn))
        {
            FVector PlayerDistance = GetOwner().GetActorLocation() - PlayerPawn.GetActorLocation();
            float Len = PlayerDistance.Size() / 100.0f;
            if(Len <= CurData.NsFogData.LogicRadius)
            {
                if(!bPlayerInMiasma)
                {
                    //后处理
                    auto PoatProcessMgrCom = UNeonCameraPostProcessMgrComponent::FindNeonCameraPostProcessMgrComponent(PlayerPawn);
                    if(IsValid(PoatProcessMgrCom))
                    {
                        Log(n"MiasmaPoisonFog", "Miasma Fog Add PostProcess " + PlayerPawn.GetName());
                        PoatProcessMgrCom.StartCameraPostProcessByTag(GameplayTags::CameraPostProcess_PlayerInPoisonMiasma);
                        bPlayerInMiasma = true;
                    }
                }
            }
            else
            {
                if(bPlayerInMiasma)
                {
                    //后处理
                    auto PoatProcessMgrCom = UNeonCameraPostProcessMgrComponent::FindNeonCameraPostProcessMgrComponent(PlayerPawn);
                    if(IsValid(PoatProcessMgrCom))
                    {
                        Log(n"MiasmaPoisonFog", "Miasma Fog Remove PostProcess " + PlayerPawn.GetName());
                        PoatProcessMgrCom.EndCameraPostProcessByTag(GameplayTags::CameraPostProcess_PlayerInPoisonMiasma);
                        bPlayerInMiasma = false;
                    }
                }
            }
            return;
        }
        bPlayerInMiasma = true;
    }

    UFUNCTION()
    void TestSetData(EFogLevel Lv,bool bLvChange = false)
    {
        if(bLvChange)
        {
            CurData = GetLevelData(FogLv);
            ToData = GetLevelData(Lv);
            FogLv = Lv;
            ChangingTime = ChangeTime;
            FogState = EFogState::Changing;
            Log(n"MiasmaPoisonFog", "Miasma Fog Level Change   " + FogLv + (GetOwner().HasAuthority() ? "Server." : "Client."));
            ChangePlayerInMiasma();
        }else if(!bLvChange)
        {
            FogRate = 0;
            FogLv = Lv;
            FogState = EFogState::Start;
            CurData = GetLevelData(FogLv);
            SetFogData();
            FogState = EFogState::Opening;
            Log(n"MiasmaPoisonFog", "Start Spawn Miasma Fog");
        }
    }

    
};

enum EFogState
{
    Start,
    Opening,
    Open,
    Closeing,
    Close,
    Changing,
}

enum EMiasmaLevel
{
    None,
    LV1,
    LV2,
    LV3,
    LV4,
    LV5,
}

enum EFogLevel
{
    LV1 = 1,
    LV2,
    LV3,
    LV4,
    LV5,
    LV6,
    LV7,
    LV8,
    LV9,
    LV10,
    LV11,
    LV12,
    LV13,
    LV14,
    LV15,
}

struct FFogLevelData
{
    UPROPERTY()
    FNsFogData NsFogData;
    //施加祟瘴毒的等级
	UPROPERTY()
	EMiasmaLevel MiasmaLevel;
}

struct FNsFogData
{
    //基准颜色(参考)
    //UPROPERTY()
    //FLinearColor FogColor = FLinearColor(0.0, 1.0, 0.0, 1);
    //高度
    UPROPERTY(Meta=(units="m"))
    float Height = 30.0f;
    //雾气颜色Hue 0-1
    UPROPERTY()
    float Hue = 0.57f;
    //浓度
    UPROPERTY()
    float Opactity = 1.0f;
    //彩色粒子缩放
    UPROPERTY()
    float PointScale = 1.0f;
    //饱和度
    UPROPERTY()
    float Saturation = 0.6f;
    //特效范围半径
    UPROPERTY(Meta=(units="m"))
    float Radius = 100.0f;
    //逻辑范围半径
    UPROPERTY(Meta=(units="m"))
    float LogicRadius = 100.0f;
    //烟雾缩放
    UPROPERTY()
    float SmokeScale = 1.0f;
    //生成数量
    UPROPERTY()
    float PointSpawCount = 1.0f;
    //生成数量
    UPROPERTY()
    float SmokeSpawCount = 1.0f;
    //RGB转HSV，只获取H数值（0-1, 绿红蓝）
    //float GetHSV_H_Color()
    //{
    //    Log(n"MiasmaPoisonFog", "Color--" + FogColor.LinearRGBToHSV().R);
    //    return FogColor.LinearRGBToHSV().R / 360;
    //}
}
