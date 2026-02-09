namespace MarkUtil
{

    /**获取所有玩家状态 */
    TArray<TObjectPtr<APlayerState>> GetAllPlayerState()
    {
        TArray<TObjectPtr<APlayerState>> PlayerArray;
        AGameStateBase GameState = Gameplay::GetGameState();
        if(GameState != nullptr)
        {
            PlayerArray = GameState.PlayerArray;
        }
        return PlayerArray;
    }
    
    /**获取所有玩家标记组件列表 */
    TMap<int64, UGameMarkComponent_AS> GetMarkComponentArr()
    {
        TMap<int64, UGameMarkComponent_AS> MarkCompList;
        TArray<TObjectPtr<APlayerState>> PlayerArray = GetAllPlayerState();
        for(auto PlayState : PlayerArray)
        {
            ALyraPlayerState LPS = Cast<ALyraPlayerState>(PlayState.Get());
            int64 PlayerUID = LPS.GetPlayerUID();
            auto MarkComp = LPS.GetComponentByClass(UGameMarkComponent_AS);
            if(MarkComp !=nullptr)
            {
                MarkCompList.Add(PlayerUID, MarkComp);
            }
        }

        return MarkCompList;
    }

     /**获取本地玩家标记组件通过World */
    UGameMarkComponent_AS GetLocalMarkComponent(UWorld InWorld)
    {
        ALyraPlayerState LPS = MarkUtil::GetLocalPlayerState(InWorld);
        if(IsValid(LPS))
        {
            auto MarkComp = LPS.GetComponentByClass(UGameMarkComponent_AS);
            return MarkComp;
        }
        
        return nullptr;
    }

    /**获取标记组件通过LPS */
    UGameMarkComponent_AS GetMarkComponent(ALyraPlayerState LPS)
    {
        if(!IsValid(LPS)) return nullptr;

        UGameMarkComponent_AS MarkComp = LPS.GetComponentByClass(UGameMarkComponent_AS);
        if(IsValid(MarkComp))
        {
            return MarkComp;
        }

        Error("MarkUtil GetMarkComponent Is InValid!");
        return nullptr;
    }

    /**获取标记组件通过LPS */
    UGameMarkComponent_AS GetMarkComponentByPlayerUID(const int64& InPlayerUID)
    {
        if(InPlayerUID <=0)
        {
            Error("MarkUtil GetMarkComponentByPlayerUID InPlayerUID Is InValid");
            return nullptr;
        }

        ALyraPlayerState LPS = GetPlayerStateByPlayerUID(InPlayerUID);
        return GetMarkComponent(LPS);
    }

    /**根据玩家UID获取玩家状态 */
    ALyraPlayerState GetPlayerStateByPlayerUID(const int64& InPlayerUID)
    {
        if(InPlayerUID <=0)   
        {
            Error("MarkUtil GetPlayerStateByPlayerUID InPlayerUID is InValid!");
            return nullptr;
        }

        int32 PlayerNum = Gameplay::GetNumPlayerStates();
        for(int32 Index = 0; Index < PlayerNum; Index ++)
        {
            ALyraPlayerState LPS = Cast<ALyraPlayerState>(Gameplay::GetPlayerState(Index));
            if(IsValid(LPS))
            {
                if(LPS.GetPlayerUID() == InPlayerUID)
                {
                    return LPS;
                }
            }
        }

        Warning(f"MarkUtil GetPlayerStateByPlayerUID InPlayerUID:{InPlayerUID} Can't be Found");
        return nullptr;
    }

    /**根据玩家UID获取玩家角色 */
    ALyraCharacter GetPlayerCharacterByPlayerUID(const int64& InPlayerUID)
    {
        if(InPlayerUID <=0)   
        {
            Error("MarkUtil GetPlayerCharacterByPlayerUID InPlayerUID is InValid!");
            return nullptr;
        }

        int32 PlayerNum = Gameplay::GetNumPlayerStates();
        for(int32 Index = 0; Index < PlayerNum; Index ++)
        {
            ALyraPlayerState LPS = Cast<ALyraPlayerState>(Gameplay::GetPlayerState(Index));
            if(IsValid(LPS))
            {
                if(LPS.GetPlayerUID() == InPlayerUID)
                {
                    return Cast<ALyraCharacter>(Gameplay::GetPlayerCharacter(Index));
                }
            }
        }

        Warning(f"MarkUtil GetPlayerCharacterByPlayerUID InPlayerUID:{InPlayerUID} Can't be Found");
        return nullptr;
    }

    /**根据玩家UID获取玩家控制器*/
    ALyraPlayerController GetPlayerControllerByPlayerUID(const int64& InPlayerUID)
    {
        if(InPlayerUID <=0)
        {
            Error("MarkUtil GetPlayerControllerByPlayerUID InPlayerUID is InValid!");
            return nullptr;
        }

        int32 PlayerNum = Gameplay::GetNumPlayerStates();
        for(int32 Index = 0; Index < PlayerNum; Index ++)
        {
            ALyraPlayerState LPS = Cast<ALyraPlayerState>(Gameplay::GetPlayerState(Index));
            if(IsValid(LPS))
            {
                if(LPS.GetPlayerUID() == InPlayerUID)
                {
                    return Cast<ALyraPlayerController>(Gameplay::GetPlayerController(Index));
                }
            }
        } 

        Warning(f"MarkUtil GetPlayerControllerByPlayerUID InPlayerUID:{InPlayerUID} Can't be Found");
        return nullptr;
    }

     /** 获取本地玩家控制器 */
    ALyraPlayerController GetLocalPlayerController(UWorld InWorld)
    {
        UGameInstance GI = IsValid(InWorld) ? InWorld.GetGameInstance() : nullptr;
        ALyraPlayerController PC = IsValid(GI) ? Cast<ALyraPlayerController>(GI.GetFirstLocalPlayerController(InWorld)) : nullptr;
        return PC;
    }

    /** 获取本地玩家状态 */
    ALyraPlayerState GetLocalPlayerState(UWorld InWorld)
    {
        ALyraPlayerController PC = GetLocalPlayerController(InWorld);
        ALyraPlayerState LocalPS = IsValid(PC) ? PC.GetLyraPlayerState() : nullptr;
        if(!IsValid(LocalPS))
            LocalPS = Cast<ALyraPlayerState>(Gameplay::GetPlayerState(0));

        return LocalPS;
    }

    /** 是否本地玩家 */
    bool IsLocalPlayer(const int64& InPlayerUID, UWorld InWorld = nullptr)
    {
        ALyraPlayerState LocalPS = nullptr;
        if(IsValid(InWorld))
            LocalPS = GetLocalPlayerState(InWorld);
        else
            LocalPS = Cast<ALyraPlayerState>(Gameplay::GetPlayerState(0));

        int64 LocalPlayerUID = IsValid(LocalPS) ? LocalPS.GetPlayerUID() : 0;
        if(LocalPlayerUID <= 0)
        {
            Error("MarkUtil::IsLocalPlayer: LocalPlayerUID is not valid");
            return false;
        }
        
        return InPlayerUID == LocalPlayerUID;
    }

    UFUNCTION()
    ANeonPlayerController GetPlayerController()
    {
        ANeonPlayerController BackData;
        APlayerController Pc = Gameplay::GetPlayerController(0);
        if(Pc != nullptr)
        {
            BackData = Cast<ANeonPlayerController>(Pc);
        }
        return BackData;
    }

    void BindKey(UObject Listener, FName InputkeyFuc)
    {
        if(Listener !=nullptr)
        {
            ANeonPlayerController PlayerController = GetPlayerController();
            if(PlayerController != nullptr)
            {
                PlayerController.OnInputKeyDelegate.AddUFunction(Listener,InputkeyFuc);
            }
        }
        else
        {
            Log(f"MarkUtil BindKey Listener Is NULL");
        }
        
    }
    
    UFUNCTION()
    void UnBindKey(UObject Listener,FName InputkeyFuc)
    {
        ANeonPlayerController PlayerController = GetPlayerController();
        if(PlayerController != nullptr)
        {
            PlayerController.OnInputKeyDelegate.Unbind(Listener,InputkeyFuc);
        }
    }

    //本地时区时间戳(默认UTC+8时间)
    int64 GetLocalServerTime(int32 TimeZoneOffsetHour = 8)
    {
        // 1. 获取系统本地时区与UTC的偏移（单位：秒）
        // 东八区会返回 28800 秒（8*3600），西五区会返回 -18000 秒
        int32 LocalTimeZoneOffsetSec = TimeZoneOffsetHour * 3600; //FPlatformMisc::GetLocalTimeZoneOffset();
        
        
        // 2. 获取UTC时间戳
        FDateTime UtcTime = FDateTime::Now();
        int64 UtcTimestamp = UtcTime.ToUnixTimestamp();
        
        // 3. 修正为本地时区时间戳（UTC时间戳 + 时区偏移秒数 = 本地时间戳）
        int64 LocalTimestamp = UtcTimestamp - LocalTimeZoneOffsetSec;

        Log(f"系统时区偏移(秒): {LocalTimeZoneOffsetSec}");
        Log(f"本地时间戳: {LocalTimestamp}");
        return LocalTimestamp;
    }

    FDateTime GetLocalDate(int64 Timestamp, int32 TimeZoneOffsetHour = 8)
    {
        int64 FixTimeStamp = Timestamp + TimeZoneOffsetHour * 3600;
        FDateTime DateRecover = FDateTime::FromUnixTimestamp(FixTimeStamp);
        return DateRecover;
    }

    UFUNCTION()
    int64 GetServerTime()
    {
        FDateTime DateTime = FDateTime::Now();
        int64 Timestamp = DateTime.ToUnixTimestamp();
        return Timestamp;
    }

    UFUNCTION()
    int64 GetServerMillTime()
    {
        FDateTime DateTime = FDateTime::Now();
        int64 Timestamp = DateTime.ToUnixTimestamp() * 1000 + DateTime.GetMillisecond();
        return Timestamp;
    }

    UFUNCTION()
	FVector2D GetMousePosition()
	{
		float32 X = 0;
		float32 Y = 0;
		APlayerController PC = Gameplay::GetPlayerController(0);
        if(IsValid(PC))
        {
            PC.GetMousePosition(X,Y);
        }
		return FVector2D(X,Y);
	}


     /**获取标记的实体怪物配置 */
    FMarkActorDesc GetMarkActorConfig(const FName TypeIDName)
    {
        FMarkActorDesc MarkActorConfig;
        UDTAccessSystem::Get().FindRow(n"MarkActorDesc", TypeIDName, MarkActorConfig);

        return MarkActorConfig;
    }

    

    /**获取角色配置 */
    FNeonHeroConfig GetHeroConfig(const FName HeroID)
    {
        FNeonHeroConfig HeroConfig;
        UDTAccessSystem::Get().FindRow(n"HeroConfig", HeroID, HeroConfig);

       return HeroConfig;
    }

    /**获取怪物配置 */
    FNeonAICharacterConfigTableRow GetMonsterConfig(FName MonsterTag)
    {
        FNeonAICharacterConfigTableRow MonsterConfig;
        UDTAccessSystem::Get().FindRow(n"MonsterConfig", MonsterTag, MonsterConfig);

       return MonsterConfig;
    }

    /**标记数值配置 */
    FMarkValueConfig GetMarkValueConfig()
    {
        FMarkValueConfig MarkValueConfig;
        UDTAccessSystem::Get().FindRow(n"MarkValueConfig", n"1", MarkValueConfig);

        return MarkValueConfig;
    }

//# region 音频相关
    /**获取播放音频配置 */
    FMarkVoiceCfg GetMarkVoiceConfig(const FName AudioKey)
    {
       FMarkVoiceCfg MarkVoiceConfig;
       UDTAccessSystem::Get().FindRow(n"MarkVoiceCfg", AudioKey, MarkVoiceConfig);

       return MarkVoiceConfig;
    }

    /**标记时，音效配置 */
    TSoftObjectPtr<UAkAudioEvent> GetAKAudioEventByMarkActorType(FPlayerMarkData InMarkData)
    {
        Log(f"GetAKAudioEventByMarkActorType ActorType:{InMarkData.ActorType} InputType:{InMarkData.InputType}");
        if(InMarkData.ActorType == EMarkActor::None)
        {
            if(InMarkData.InputType == EMarkInput::MMBDoubleClick)
            {
                return GetMarkVoiceConfig(FName("MarkThreat")).AkEvent;
            }

            return GetMarkVoiceConfig(FName("MarkEmpty")).AkEvent;
        }
        else if(InMarkData.ActorType == EMarkActor::Enemy)
        {
            return GetMarkVoiceConfig(FName("MarkThreat")).AkEvent;
        }
        else if(InMarkData.ActorType == EMarkActor::Pickable || 
                    InMarkData.ActorType == EMarkActor::Ammo || 
                    InMarkData.ActorType == EMarkActor::Weapon || 
                    InMarkData.ActorType == EMarkActor::Medical || 
                    InMarkData.ActorType == EMarkActor::Valueable || 
                    InMarkData.ActorType == EMarkActor::Supplies ||
                    InMarkData.ActorType == EMarkActor::Box)
        {
            return GetMarkVoiceConfig(FName("MarkSupply")).AkEvent;
        }

        return GetMarkVoiceConfig(FName("MarkEmpty")).AkEvent;
    }

    /**根据标记信息，获取音频人声配置 */
    FMarkVoiceCfg GetAKAudioEventByMarkData(FPlayerMarkData InMarkData)
    {
        //常规标记类型
        FMarkValueConfig MarkValueCfg = MarkUtil::GetMarkValueConfig();
        if(InMarkData.InputType == EMarkInput::MMBClick)
        {
            if(InMarkData.ActorType == EMarkActor::None)
            {
                return GetMarkVoiceConfig(FName("1"));//常规提示音
            }
            else if (InMarkData.ActorType == EMarkActor::Enemy)
            {
                if(InMarkData.SizeType < ENeonMonsterSizeType::Medium) //非重型
                {
                    if (InMarkData.Distance <= MarkValueCfg.DividingDis)
                    {
                        return GetMarkVoiceConfig(FName("11"));//近处敌人
                    }
                    else
                    {
                        return GetMarkVoiceConfig(FName("13"));//远处敌人
                    }
                }
                else
                {
                    if (InMarkData.Distance <= MarkValueCfg.DividingDis)
                    {
                        return GetMarkVoiceConfig(FName("12"));//近处重型敌人
                    }
                    else
                    {
                        return GetMarkVoiceConfig(FName("14"));//远处重型敌人
                    }
                }
            }
           
        }
        else if(InMarkData.InputType == EMarkInput::MMBDoubleClick)
        {
            if(InMarkData.ActorType == EMarkActor::None)
            {
                return GetMarkVoiceConfig(FName("2"));
            }
            else if(InMarkData.ActorType == EMarkActor::Enemy)
            {
                return GetMarkVoiceConfig(FName("10"));
            }
        }
        
        //非常规标记类型
        if(InMarkData.ActorType == EMarkActor::Medical)
        {
            return GetMarkVoiceConfig(FName("MarkMedical"));
        }
        else if(InMarkData.ActorType == EMarkActor::Ammo)
        {
            return GetMarkVoiceConfig(FName("MarkAmmo"));
        }
        else if(InMarkData.ActorType == EMarkActor::Valueable)
        {
            return GetMarkVoiceConfig(FName("MarkValuable"));
        }
        else if(InMarkData.ActorType == EMarkActor::Supplies)
        {
            return GetMarkVoiceConfig(FName("MarkSupplies"));
        }
        else if(InMarkData.ActorType == EMarkActor::Weapon)
        {
            return GetMarkVoiceConfig(FName("MarkWeapon"));
        }
        else if(InMarkData.ActorType == EMarkActor::TaskLocation)
        {
            return GetMarkVoiceConfig(FName("MarkTaskLocation"));
        }
        else if(InMarkData.ActorType == EMarkActor::TaskProps)
        {
            return GetMarkVoiceConfig(FName("MarkTaskProps"));
        }
        else if(InMarkData.ActorType == EMarkActor::Box)
        {
            return GetMarkVoiceConfig(FName("MarkBoxContain"));
        }
       
        return GetMarkVoiceConfig(FName("1"));
    }
   
//# enregion 音频相关

   void ShowCommonMarkDot()
   {
        ViewUtil::ShowWnd(GameMainWndName::CommonMarkDot);
   }

   void HideCommonMarkDot()
   {
        if(ViewUtil::IsShowWnd(GameMainWndName::CommonMarkDot))
        {
            ViewUtil::HideWnd(GameMainWndName::CommonMarkDot);
        }
   }
    

   /**检测水体相对深度 */
   float GetWaterDepth(float MaxLineRace = 500.f)
   {
        float RelativeDepth = -1;
        auto PC = Gameplay::GetPlayerController(0);
        if(IsValid(PC))
        {
            //1.计算相对水深
            FHitResult HitWaterSurface;//脚底位置向上碰撞水面
            FCollisionQueryParams Params;

            if(IsValid(PC.GetControlledPawn()))
            {
                Params.AddIgnoredActor(PC.GetControlledPawn());
                FVector End = PC.GetControlledPawn().GetNavAgentLocation();//脚底
                FVector Start = End + FVector(0, 0, MaxLineRace);//脚底向上5m
                float Distance = Start.Distance(End) / 100.f;
                // Log(f"GetWaterRelativeDepth Start:{Start} End:{End} Distance:{Distance}");
                //如果有水体碰撞
                // System::DrawDebugLine(Start, End, FLinearColor::Blue, 10.0f, 1);
                if (System::LineTraceSingleByProfile(HitWaterSurface, Start, End, n"WaterBodyCollision", Params))
                {
                    float StartToWaterSurface = Start.Distance(HitWaterSurface.Location) / 100.f;
                    RelativeDepth = Distance - StartToWaterSurface;
                    // Log(f"GetWaterRelativeDepth Start:{Start} HitLocation:{HitWaterSurface.Location} RelativeDepth:{RelativeDepth}");
                }
                else
                {
                    RelativeDepth = -1;//无水体
                }
            }
        
            // Log(f"GetWaterRelativeDepth RelativeDepth:{RelativeDepth}");
        }

        return RelativeDepth;
   }

}