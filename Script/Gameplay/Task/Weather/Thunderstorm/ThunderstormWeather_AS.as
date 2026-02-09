class AThunderstormWeather_AS : AWeatherActorBase_AS
{
    UPROPERTY(Category = "WeatherConfig|Lightning", DisplayName = "闪电")
    TSubclassOf<AThunderstormLighting_AS> LightningClass;
    //玩家分组
     
    //对象池
    TArray<AThunderstormLighting_AS> LightingPool;

    default AIEnvironmentTag = GameplayTags::AI_Environment_Weather_Thunderstorm;

    void InitWeatherData() override
    {//依据游戏难度初始化数据
        Super::InitWeatherData();
        EGameDifficultyLevel GameDifficultyLevel = Neon::GetGameDifficultyLevel();
        int32 LineNum = 1;
        if(GameDifficultyLevel == EGameDifficultyLevel::Difficulty1)
        {
            LineNum = 1;
        }
        else if(GameDifficultyLevel == EGameDifficultyLevel::Difficulty2)
        {
            LineNum = 2;
        }
        else if(GameDifficultyLevel == EGameDifficultyLevel::Difficulty3)
        {
            LineNum = 3;
        }
        else if(GameDifficultyLevel == EGameDifficultyLevel::Difficulty4)
        {
            LineNum = 4;
        }
        else if(GameDifficultyLevel == EGameDifficultyLevel::Difficulty5)
        {   
            LineNum = 5;
        }

        FThunderstormWeatherActorConfig OutConfig;
        if(WeatherTable.FindRow(FName(f"{LineNum}"),OutConfig))
        {
            UE_LOG(n"LogNeonMapWeather", ELogVerbosity::Log, f"{this.GetName()} ::InitWeatherData() Diff:{Neon::GetGameDifficultyLevel()} Get Row Success Net:{GetWorld().GetNetMode()}");
            WeatherCongif = OutConfig;
        }
    }

    void SetWeatherTimeDataRandom() override
    {
        Super::SetWeatherTimeDataRandom();
        WeatherActorType::FWeatherActorStateData NewData;
        NewData.StartTime = GetRandomFromVector2D(WeatherCongif.WeatherBase.WeatherTs);
        NewData.CloseTime = GetRandomFromVector2D(WeatherCongif.WeatherBase.WeatherTcd);
        NewData.EffectTime = GetRandomFromVector2D(WeatherCongif.WeatherBase.WeatherTp);
        NewData.PerEffectTime = GetRandomFromVector2D(WeatherCongif.WeatherEffectBase.WeatherEffectCd);
        NewData.WeatherState = WeatherStateData.WeatherState;
        UE_LOG(n"LogNeonMapWeather", ELogVerbosity::Log, 
        f"{this.GetName()} ::SetWeatherTimeDataRandom() StartTime:{NewData.StartTime} CloseTime:{NewData.CloseTime} EffectTime:{NewData.EffectTime} PerEffectTime:{NewData.PerEffectTime} Net:{GetWorld().GetNetMode()}");
        WeatherStateData = NewData;
    }

    void SetWeatherState(WeatherActorType::EWeatherActorState NewState, bool bRandom) override
    {
        Super::SetWeatherState(NewState, bRandom);
        WeatherActorType::FWeatherActorStateData NewData;
        NewData.StartTime = bRandom ? GetRandomFromVector2D(WeatherCongif.WeatherBase.WeatherTs) : WeatherStateData.StartTime;
        NewData.CloseTime = bRandom ? GetRandomFromVector2D(WeatherCongif.WeatherBase.WeatherTcd) : WeatherStateData.CloseTime;
        NewData.EffectTime = bRandom ? GetRandomFromVector2D(WeatherCongif.WeatherBase.WeatherTp) : WeatherStateData.EffectTime;
        NewData.PerEffectTime = bRandom ? GetRandomFromVector2D(WeatherCongif.WeatherEffectBase.WeatherEffectCd) : WeatherStateData.PerEffectTime;
        NewData.WeatherState = NewState;
        UE_LOG(n"LogNeonMapWeather", ELogVerbosity::Log, 
        f"{this.GetName()} ::SetWeatherState() StartTime:{NewData.StartTime} CloseTime:{NewData.CloseTime} EffectTime:{NewData.EffectTime} PerEffectTime:{NewData.PerEffectTime} Net:{GetWorld().GetNetMode()}");
        WeatherStateData = NewData;
    }

    void WeatherEffect() override
    {
        Super::WeatherEffect();
        if(!HasAuthority()) return;
        //获取玩家分组
        TArray<FVector> PlayerFVectorList = GetPlayerLocationInArea();
        TArray<WeatherActorType::FWeatherEffectPlayerGroupData> PlayerGroups = GetPlayerGroups(PlayerFVectorList);

        for(auto Group : PlayerGroups)
        {
            LightningEffect(Group);
            UE_LOG(n"LogNeonMapWeather", ELogVerbosity::Log, f"{this.GetName()} ::LightningEffect() GroupNum:{Group.PlayerList.Num()} Net:{GetWorld().GetNetMode()}");
        }
    }

    void LightningEffect(WeatherActorType::FWeatherEffectPlayerGroupData GroupData)
    {
        FVector StartPoint;
        if(Math::RandRange(1,100) <= WeatherCongif.WeatherEffectBase.SpawnAtPlayerRate)
        {//直击玩家
            if(GroupData.PlayerList.Num() > 0)
            {//随机玩家
                StartPoint = GroupData.PlayerList[Math::RandRange(0,GroupData.PlayerList.Num()-1)];
                FVector2D RandP = Math::RandPointInCircle(WeatherCongif.WeatherEffectBase.SpawnAtPlayerDistance);
                StartPoint = FVector(StartPoint.X + RandP.X, StartPoint.Y + RandP.Y, StartPoint.Z);
            }
            else
            {//无玩家处于范围中
                FVector2D point = GetRandomPointInArea(MinRadiu, MaxRadiu, Vertices);
                StartPoint = FVector(point.X, point.Y, 0);
            }
        }
        else
        {
            if(Math::RandRange(1,100) >= WeatherCongif.WeatherEffectBase.SpawnAroundPlayerRate)
            {//范围内容易点
                FVector2D point = GetRandomPointInArea(MinRadiu, MaxRadiu, Vertices);
                StartPoint = FVector(point.X, point.Y, 0);
            }
            else
            {//玩家附近
                if(GroupData.PlayerList.Num() > 0)
                {//玩家附近
                    StartPoint = GroupData.PlayerList[Math::RandRange(0,GroupData.PlayerList.Num()-1)];
                    FVector2D loc =  GenerateCandidatePoint(FVector2D(StartPoint.X, StartPoint.Y), WeatherCongif.WeatherEffectBase.SpawnAroundPlayerDistance);
                    StartPoint = FVector(loc.X, loc.Y, 0);
                }
                else
                {//无玩家处于范围中
                    FVector2D point = GetRandomPointInArea(MinRadiu, MaxRadiu, Vertices);
                    StartPoint = FVector(point.X, point.Y, 0);
                }
            }
        }
        

        //获取后续随机点
        TArray<FVector2D> Lightings = GetRandomPoints(FVector2D(StartPoint.X, StartPoint.Y), 
        WeatherCongif.WeatherEffectBase.LightingCount, WeatherCongif.WeatherEffectBase.LightingDistance);

        if(bSpawnEffect)
        {
            //生成闪电
            if(Lightings.Num() > 0)
            {
                for(auto loc : Lightings)
                {
                    AThunderstormLighting_AS lighting = GetLightingActor(FVector(loc.X, loc.Y, 0));
                    if(IsValid(lighting))
                    {
                        lighting.Init_Server(WeatherCongif.LightingBase, WeatherStateData.PerEffectTime);
                    }
                    //StartLightningLogic_Multi(GetLightningPosition(FVector(loc.X, loc.Y, 0)), Math::RandRange(0,1.5f));
                }
            }
        }
    }

    AThunderstormLighting_AS GetLightingActor(FVector Location)
    {//对象池
        for(auto light : LightingPool)
        {
            if(light.bIsUseing)
            {
                light.SetActorLocation(Location);
                return light;
            }
        }
        AThunderstormLighting_AS lighting = SpawnActor(LightningClass, Location);
        LightingPool.Add(lighting);
        return lighting;
    }
/************************************闪电逻辑**************************************/
    FVector GetLightningPosition(FVector Pos)
    {
        FVector Start = Pos;
        Start.Z = 50000;
        FVector End = Start;
        End.Z = -10000;

        //打射线
        System::DrawDebugLine(Start, End, FLinearColor::Blue, 2.2f, 10);

        FHitResult Hit;
        //配置只检测的通道
        FCollisionObjectQueryParams ObjectParams;
        ObjectParams.AddObjectTypesToQuery(ECollisionChannel::Ground); 
        ObjectParams.AddObjectTypesToQuery(ECollisionChannel::ECC_WorldStatic); 
        ObjectParams.AddObjectTypesToQuery(ECollisionChannel::ECC_WorldDynamic); 
        if (System::LineTraceSingleByObjectType(Hit, Start, End, ObjectParams))
        {
            return Hit.Location;
        }
        return Pos;
    } 

    UFUNCTION(NetMulticast)
    void StartLightningLogic_Multi(FVector TargetLocation, float DelayTime)
    {
        UE_LOG(n"LogNeonMapWeather", ELogVerbosity::Log, f"{this.GetName()} ::StartLightningLogic_Multi() Net:{GetWorld().GetNetMode()}");
        StartLightningLogic(TargetLocation, DelayTime);
    }

    UFUNCTION(BlueprintEvent)
    void StartLightningLogic(FVector TargetLocation, float DelayTime)
    {
        UE_LOG(n"LogNeonMapWeather", ELogVerbosity::Log, f"{this.GetName()} ::StartLightningLogicEvent() Net:{GetWorld().GetNetMode()}");
    }

    UFUNCTION(BlueprintCallable)
    void StartLightningDamageLogic(FVector TargetLocation)
    {
        TArray<AActor> PotentialTargets;
        NeonExplosionSystem::GetTargetsInExplosionRange
        (this, this.GetActorLocation(), WeatherCongif.LightingBase.ExplosionParams,
         PotentialTargets,TArray<AActor>());

        if (PotentialTargets.IsEmpty())
        {
            return;
        }

        TArray<AActor> UniqueTargets;
        for(auto TargetActor : PotentialTargets)
        {
            UniqueTargets.AddUnique(TargetActor);
        }

        for (auto TargetActor : UniqueTargets)
        {
            FHitResult Hit;
            Hit.SetActor(TargetActor);
            Hit.TraceStart = this.GetActorLocation();
            // TODO Hit 目前为空
            float Distance = this.GetActorLocation().Distance(TargetActor.GetActorLocation());
            float Ratio = NeonExplosionSystem::CalculateDamageRatio(Distance, WeatherCongif.LightingBase.ExplosionParams);
            ///Script/Engine.Blueprint'/Game/Gameplay/Character/BP_NeonHeroCharacter_Base.BP_NeonHeroCharacter_Base'
            if(IsValid(Cast<ANeonAICharacter>(TargetActor)))
            {
                Ratio = Ratio * WeatherCongif.LightingBase.MonsterDamageRatio;
            }

            UE_LOG(n"LogNeonMapWeather", ELogVerbosity::Log, f"{this.GetName()} ::StartDamage()[Hit:{TargetActor} Distance:{Distance} Ratio:{Ratio}] Net:{GetWorld().GetNetMode()}");
            NeonExplosionSystem::ApplyExplosionDamage(this, this, TargetActor, Hit, WeatherCongif.LightingBase.ExplosionParams, Ratio);

            AddBuff(TargetActor);
        };
    }

    void AddBuff(AActor Target)
    {
        FBuffContext Context;
        FBuffConfig BuffConfig;
        //BuffConfig.BuffClass = WeatherCongif.LightingBase.Buff;
        BuffConfig.BuffType = ENeonBuffType::Elec;
        BuffConfig.Duration = WeatherCongif.LightingBase.BuffTime;
        BuffConfig.ValuePerStack = 0;
        //施加Buff
        UNeonBuffManagerSubsystem::Get().AddBuff(Target, BuffConfig, Context);
    }

/************************************任务树Statetree**************************************/
    void ForceOpenWeather() override
    {
        Super::ForceOpenWeather();
        if(HasAuthority())
        {
            SetWeatherState(WeatherActorType::EWeatherActorState::Start, true);
            SetTaskItemState(ETaskItemState::State1);
            bWeatherAutoActive = true;
            if(WeatherActorStateChangeDelegate.IsBound())
            {
                WeatherActorStateChangeDelegate.Broadcast();
            }
        }
    }

    void ForceCloseWeather(bool bCloseOnce = true) override
    {
        Super::ForceCloseWeather();
        if(HasAuthority())
        {
            SetWeatherState(WeatherActorType::EWeatherActorState::Close, true);
            SetTaskItemState(ETaskItemState::State1);
            bWeatherAutoActive = bCloseOnce;
            if(WeatherActorStateChangeDelegate.IsBound())
            {
                WeatherActorStateChangeDelegate.Broadcast();
            }
        }
    }
/************************************GMOrder**************************************/
    void SpawnSingleEffect(FVector EffectLoc) override
    {
        Super::SpawnSingleEffect(EffectLoc);
        AThunderstormLighting_AS lighting = GetLightingActor(EffectLoc);
        if(IsValid(lighting))
        {
            lighting.Init_Server(WeatherCongif.LightingBase, WeatherStateData.PerEffectTime);
        }
    }
};

struct FThunderstormWeatherActorConfig
{
    UPROPERTY()
    WeatherActorType::FWeatherActorBaseConfig WeatherBase;
    UPROPERTY()
    WeatherActorType::FWeatherActorEffectConfig WeatherEffectBase;
    UPROPERTY()
    WeatherActorType::FWeatherLightingConfig LightingBase;
}
