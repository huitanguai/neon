class UNeonMapMarkerManager : UObject
{

    private UNeonMapSubsystem MapSubsystem;

    TWeakObjectPtr<UScriptNeonMapComponent> MapComponent = nullptr;

    TMap<int64, TWeakObjectPtr<UIndicatorDescriptor>> IndicatorArr;

    TMap<int64,TSoftObjectPtr<UNeonMapPointMarkerTips>>  PlayerMarkerWidgetDic; //玩家标记点对应的指示器UI

    TMap<int64,FGuid> PlayerMarkerGuidDic; //如果传进来的MarkerDataArray中玩家的FGuid不存在，那么就说明这个玩家是新添加的标记点

    //玩家标记空Actor管理
    TMap<int64,TWeakObjectPtr<AActor>> EmptyActorDic;

    //Client
    TMap<int64,FNeonPlayerMapMarkerData> PlayerMarkerDataDic;

    TSoftClassPtr<UUserWidget> IndicatorWidgetClass = nullptr;

    TObjectPtr<UAkAudioEvent> MapMarkAudio;

    TObjectPtr<UAkAudioEvent> MapMarkVoiceAudio;

    FTimerHandle TickTimerHandle;

    TWeakObjectPtr<ALyraCharacter> LocalCharacter = nullptr;

    void Initialize(UScriptNeonMapComponent InMapComponent)
    {
        MapComponent = InMapComponent;

        MapSubsystem = UNeonMapSubsystem::Get();
        if(MapSubsystem != nullptr && MapSubsystem.MapCommonDataAsset != nullptr)
        {
            IndicatorWidgetClass = MapSubsystem.MapCommonDataAsset.MapMarkerWidgetClass;
            MapMarkAudio = MapSubsystem.MapCommonDataAsset.MapMarkerAudio;
            MapMarkVoiceAudio = MapSubsystem.MapCommonDataAsset.MapMarkerVoice;
        }

        MapComponent.Get().OnMarkerDataChanged.AddUFunction(this, n"OnMarkerDataChangedEvent");
        
        if(Neon::IsClientOrStandalone(this))
        {
            TickTimerHandle = System::SetTimerByName(this, n"TickTimer", 0.01f, true);
        }

    }


    void Deinitialize()
    {
        if(Neon::IsClientOrStandalone(this))
        {
            LocalCharacter = nullptr;
            MapSubsystem = nullptr;
            System::ClearAndInvalidateTimerHandle(TickTimerHandle);

            //移除所有指示器UI
            TArray<int64> KeyArr;
            IndicatorArr.GetKeys(KeyArr);
            for(int64 Key : KeyArr)
            {
                RemoveIndicator(Key);
            }
            IndicatorArr.Empty();
        }

        MapComponent.Get().OnMarkerDataChanged.Unbind(this, n"OnMarkerDataChangedEvent");
        IndicatorWidgetClass = nullptr;
        MapComponent = nullptr;
    }

    UFUNCTION()
    void TickTimer()
    {
        if(IndicatorArr.Num() <= 0) return;

        if(LocalCharacter == nullptr || !IsValid(LocalCharacter.Get())) 
        {
            APlayerController PC = Gameplay::GetPlayerController(0);
            if(IsValid(PC))
            {
                LocalCharacter = Cast<ALyraCharacter>(PC.GetControlledPawn());
            }
        }

        if(LocalCharacter == nullptr || !IsValid(LocalCharacter.Get())) return;

        FVector LocalLocation = LocalCharacter.Get().GetActorLocation();

        for (TMapIterator<int64,TSoftObjectPtr<UNeonMapPointMarkerTips>>& KVP : PlayerMarkerWidgetDic)
        {
            int64 PlayerUID = KVP.GetKey();
            if(!PlayerMarkerDataDic.Contains(PlayerUID)) continue;

            FNeonPlayerMapMarkerData MarkerData = PlayerMarkerDataDic[PlayerUID];
            FVector MarkerLocation = MarkerData.WorldLocation;
            float Distance = LocalLocation.Distance(MarkerLocation) / 100.0f; //转换为米
            FString DistanceText = FString::Format("{0}m", Math::FloorToInt(Distance));
            if(KVP.GetValue().Get() != nullptr)
            {
                KVP.GetValue().Get().SetDistanceText(DistanceText);
            }
        }

    }


    UFUNCTION()
    void OnMarkerDataChangedEvent(TArray<FNeonPlayerMapMarkerData> MarkerDataArray)
    {
        for(const FNeonPlayerMapMarkerData& Data : MarkerDataArray)
        {
            FGuid MarkerGuid = Data.MarkerGuid;
            int64 PlayerUID = Data.PlayerUID;
            PlayerMarkerDataDic.Add(PlayerUID, Data);
            if(!PlayerMarkerGuidDic.Contains(PlayerUID) || PlayerMarkerGuidDic[PlayerUID] != MarkerGuid)
            {
                //说明是新添加的标记点，需要创建指示器UI
                PlayerMarkerGuidDic.Add(PlayerUID, MarkerGuid);
                RemoveIndicator(PlayerUID);
                CreateIndicatorWidget(Data);
            }
        }

        //如果PlayerMarkerGuidDic存在PlayerUID，但是传入的数组中没有这个PlayerUID，说明这个标记点被移除了，需要移除指示器UI
        TArray<int64> KeyArr;
        PlayerMarkerGuidDic.GetKeys(KeyArr);
        for(int64 Key : KeyArr)
        {
            bool bFound = false;
            for(const FNeonPlayerMapMarkerData& CheckData : MarkerDataArray)
            {
                if(CheckData.PlayerUID == Key)
                {
                    bFound = true;
                    break;
                }
            }
            if(!bFound)
            {
                //移除指示器UI
                RemoveIndicator(Key);
                PlayerMarkerGuidDic.Remove(Key);
                PlayerMarkerDataDic.Remove(Key);
            }
        }
    }

    
    /**创建指示器UI */
    UFUNCTION()
    void CreateIndicatorWidget(const FNeonPlayerMapMarkerData& Data)
    {
        if(IndicatorWidgetClass.IsNull()) return;

        APlayerController PC = Gameplay::GetPlayerController(0);
        if(!IsValid(PC)) return;
        ALyraPlayerController LyraPC = Cast<ALyraPlayerController>(PC);
        if(!IsValid(LyraPC)) return;

        ULyraIndicatorManagerComponent IndicatorManager =  LyraPC.GetComponent(ULyraIndicatorManagerComponent);
        if (!IsValid(IndicatorManager)) return;
        
        TWeakObjectPtr<UIndicatorDescriptor> Indicator =  GetIndicatorByPlayerUID(IndicatorManager, Data.PlayerUID);

        AActor EmptyActor = GetEmptyActorByMarkPlayerUID(Data.PlayerUID);
        EmptyActor.SetActorLocation(Data.WorldLocation);

        if(!IsValid(EmptyActor) || !IsValid(EmptyActor.GetRootComponent())) return;

        Indicator.Get().SetSceneComponent(EmptyActor.GetRootComponent());
        Indicator.Get().SetIndicatorClass(IndicatorWidgetClass);
        Indicator.Get().SetProjectionMode(EActorCanvasProjectionMode::ComponentBoundingBox);
        Indicator.Get().SetDataObject(this);
        Indicator.Get().SetVAlign(EVerticalAlignment::VAlign_Bottom);
        Indicator.Get().SetAutoRemoveWhenIndicatorComponentIsNull(true);
        Indicator.Get().SetClampToScreen(true);

        IndicatorManager.AddIndicator(Indicator.Get());

        UE_LOG(n"LogNeonMap",ELogVerbosity::Log, "UNeonMapMarkerManager CreateIndicatorWidget PlayerUID: " + Data.PlayerUID);

        if(LocalCharacter.Get().IsValid_())
        {
            FVector LocalLocation = LocalCharacter.Get().GetActorLocation();
            FVector MarkerLocation = Data.WorldLocation;
            float Distance = LocalLocation.Distance(MarkerLocation) / 100.0f; //转换为米
            FString DistanceText = FString::Format("{0}m", Math::FloorToInt(Distance));
            UE_LOG(n"LogNeonMap",ELogVerbosity::Log, "UNeonMapMarkerManager CreateIndicatorWidget Initial CharacterLoc = " + LocalLocation + "MarkerLocation = " + MarkerLocation + "  Distance: " + DistanceText);
        }   

    }


    //移除Indicator
    UFUNCTION()
    bool RemoveIndicator(int64 MarkPlayerUID)
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
        if(!IsValid(PC)) return false;
        ALyraPlayerController LyraPC = Cast<ALyraPlayerController>(PC);
        if(!IsValid(LyraPC)) return false;

        ULyraIndicatorManagerComponent IndicatorManager = LyraPC.GetComponent(ULyraIndicatorManagerComponent);
        if (!IsValid(IndicatorManager)) return false;

        if(IndicatorArr.Contains(MarkPlayerUID))
        {
            IndicatorManager.RemoveIndicator(IndicatorArr[MarkPlayerUID]);
            IndicatorArr[MarkPlayerUID] = nullptr;
            IndicatorArr.Remove(MarkPlayerUID);
            UE_LOG(n"LogNeonMap",ELogVerbosity::Log, "UNeonMapMarkerManager RemoveIndicator PlayerUID:" + MarkPlayerUID);
            return true;
        }

        return false;
    }

    /**获取指标描述器 */
    UFUNCTION()
    TWeakObjectPtr<UIndicatorDescriptor> GetIndicatorByPlayerUID(UObject Outer, int64 MarkPlayerUID)
    {
        TWeakObjectPtr<UIndicatorDescriptor> Indicator = nullptr;
        if (!IndicatorArr.Contains(MarkPlayerUID) || IndicatorArr[MarkPlayerUID] == nullptr)
        {
            Indicator = NewObject(Outer, UIndicatorDescriptor);
            IndicatorArr.Add(MarkPlayerUID, Indicator);
        }
        Indicator = IndicatorArr[MarkPlayerUID];
        return Indicator;
    }


    UFUNCTION()
    AActor GetEmptyActorByMarkPlayerUID(int64 MarkPlayerUID)
    {
        if(!EmptyActorDic.Contains(MarkPlayerUID) || EmptyActorDic[MarkPlayerUID] == nullptr)
        {
            return CreateEmptyActorByMarkPlayerUID(MarkPlayerUID);
        }
        return EmptyActorDic[MarkPlayerUID];
    }

    UFUNCTION()
    AActor CreateEmptyActorByMarkPlayerUID(int64 MarkPlayerUID)
    {
        FName EmptyActorName = FName(FString::Format("MapMarkerActor{0}", MarkPlayerUID));
        if(!EmptyActorDic.Contains(MarkPlayerUID))
        {
            AActor Actor = SpawnActor(AActor, FVector::ZeroVector, FRotator::ZeroRotator, EmptyActorName);
            USceneComponent RootComponent = NewObject(this, USceneComponent);
            Actor.RootComponent = RootComponent;
            EmptyActorDic.Add(MarkPlayerUID, Actor);
            return Actor;
        }
        else
        {
            if(EmptyActorDic[MarkPlayerUID] == nullptr)
            {
                AActor Actor = SpawnActor(AActor, FVector::ZeroVector, FRotator::ZeroRotator, EmptyActorName);
                USceneComponent RootComponent = NewObject(this, USceneComponent);
                Actor.RootComponent = RootComponent;
                EmptyActorDic[MarkPlayerUID] = Actor;
                return Actor;
            }
        }
        return nullptr;
    }

    UFUNCTION()
    FNeonPlayerMapMarkerData GetPlayerMarkerDataByIndicator(const UIndicatorDescriptor Indicator)
    {

        for (TMapIterator<int64, TWeakObjectPtr<UIndicatorDescriptor>>& KVP : IndicatorArr)
        {
            if(KVP.GetValue().Get() == Indicator)
            {
                int64 PlayerUID = KVP.GetKey();
                if(PlayerMarkerDataDic.Contains(PlayerUID))
                {
                    return PlayerMarkerDataDic[PlayerUID];
                }
            }
        }
        return FNeonPlayerMapMarkerData();
    }



    //指示器UI创建回调
    UFUNCTION()
    void OnCreateIndicatorWidget(UIndicatorDescriptor Indicator,UNeonMapPointMarkerTips Widget)
    {
        FNeonPlayerMapMarkerData MarkerData = GetPlayerMarkerDataByIndicator(Indicator);
        int64 PlayerUID = MarkerData.PlayerUID;
        FLinearColor MarkerColor = MarkerData.MarkerColor;
        Widget.SetWidgetColor(MarkerColor);
        Widget.PlayStartAnim();
        PlayerMarkerWidgetDic.Add(PlayerUID, Widget);

        if(LocalCharacter.Get().IsValid_())
        {
            FVector LocalLocation = LocalCharacter.Get().GetActorLocation();
            FVector MarkerLocation = MarkerData.WorldLocation;
            float Distance = LocalLocation.Distance(MarkerLocation) / 100.0f; //转换为米
            FString DistanceText = FString::Format("{0}m", Math::FloorToInt(Distance));
            Widget.SetDistanceText(DistanceText);
            UE_LOG(n"LogNeonMap",ELogVerbosity::Log, "UNeonMapMarkerManager OnCreateIndicatorWidget Initial Widget DistanceText = " + DistanceText);
        }  

        //播放标记音效
        if(MapMarkAudio.Get() != nullptr)
        {
            AkGameplay::PostEvent(MapMarkAudio.Get(),nullptr,0);
        }

        //播放标记语音
        if(MapMarkVoiceAudio.Get() != nullptr)
        {
            AkGameplay::PostEvent(MapMarkVoiceAudio.Get(),nullptr,0);

        }

    }

    UFUNCTION()
    void OnRemoveIndicatorWidget(const UIndicatorDescriptor Indicator,UNeonMapPointMarkerTips Widget)
    {
        FNeonPlayerMapMarkerData MarkerData = GetPlayerMarkerDataByIndicator(Indicator);
        if(LocalCharacter.Get().IsValid_())
        {
            FVector LocalLocation = LocalCharacter.Get().GetActorLocation();
            FVector MarkerLocation = MarkerData.WorldLocation;
            float Distance = LocalLocation.Distance(MarkerLocation) / 100.0f; //转换为米
            FString DistanceText = FString::Format("{0}m", Math::FloorToInt(Distance));
            UE_LOG(n"LogNeonMap",ELogVerbosity::Log, "UNeonMapMarkerManager OnRemoveIndicatorWidget Widget DistanceText = " + DistanceText);
        } 

        int64 RemoveKey = -1;
        for (TMapIterator<int64,TSoftObjectPtr<UNeonMapPointMarkerTips>>& KVP : PlayerMarkerWidgetDic)
        {
            if(KVP.GetValue().Get() == Widget)
            {
                RemoveKey = KVP.GetKey();
                break;
            }
        }
        if(RemoveKey != -1)
        {
            PlayerMarkerWidgetDic.Remove(RemoveKey);
        }
    }
    

}