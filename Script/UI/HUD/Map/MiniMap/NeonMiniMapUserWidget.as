class UNeonMiniMapUserWidget : UUserWidget
{

    //小地图UI控件  BEGIN
    UPROPERTY(BindWidget)
    UCanvasPanel Canvas_Main;

    UPROPERTY(BindWidget)
    UCanvasPanel Canvas_OffMapMark;

    UPROPERTY(BindWidget)
    UOverlay Overlay_Player;

    UPROPERTY(BindWidget)
    UImage Img_Self;

    // UPROPERTY(BindWidget)
    // UImage Image_Test;

    UPROPERTY(BindWidget)
    UCanvasPanel Canvas_TeamMate;

    UPROPERTY(BindWidget)
    UCanvasPanel CanvasPanel_POI;

    UPROPERTY(BindWidget)
    UCanvasPanel CanvasPanel_DropBox;

    UPROPERTY(BindWidget)
    UCanvasPanel CanvasPanel_Mark;

    UPROPERTY(BindWidget)
    URetainerBox RetainerBox_Task;

    UPROPERTY(BindWidget)
    UCanvasPanel Canvas_Interest;

    UPROPERTY(BindWidget)
    UCanvasPanel Canvas_Supplies;

    UPROPERTY(BindWidget)
    UCanvasPanel Canvas_Enemy;

    UPROPERTY(BindWidget)
    UCanvasPanel Canvas_Ability;

    UPROPERTY(BindWidget)
    UImage Img_Terrain;

    UPROPERTY(BindWidget)
    UOverlay FrameInvade;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimScanningLoop;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimOnInvadeLoop;

    UPROPERTY(Category = "Item Classes")
    TSubclassOf<UNeonMiniMap_MarkItem> MarkItemClass;

    UPROPERTY(Category = "Item Classes")
    TSubclassOf<UNeonMiniMap_OffMapMarkItem> OffMapMarkItemClass;

    UPROPERTY(Category = "Item Classes")
    TSubclassOf<UNeonMiniMap_OffMapMarkItem> OffMapMarkItemPOIClass;

    UPROPERTY(Category = "Item Classes")
    TSubclassOf<UNeonMiniMap_MarkItem_Main> MainTaskItemClass;

    UPROPERTY(Category = "Item Classes")
    TSubclassOf<UNeonMiniMap_MarkItem_Branch> BranchTaskItemClass;

    UPROPERTY(Category = "Item Classes")
    TSubclassOf<UNeonMiniMap_MarkItem_Branch> HiveTaskItemClass;

    UPROPERTY(Category = "Item Classes")
    TSubclassOf<UNeonMiniMap_MarkItem_Branch> RadarBeaconTaskItemClass;

    UPROPERTY(Category = "Item Classes")
    TSubclassOf<UNeonMiniMap_PointMark> PointMarkClass;

    UPROPERTY(Category = "Item Classes")
    TSubclassOf<UNeonMapDeathContainerWidget> DeathContainerItemClass;

    // UPROPERTY(Category = "Item Classes")
    // TSubclassOf<UNeonMiniMap_MapMark_Monster> MonsterMapMarkClass;

    UPROPERTY(Category = "Terrain")
    UDataTable TerrainDataTable;

    float TimeSinceLastUpdate = 0.f;

    UPROPERTY(Category="Config",Meta=(ToolTip="小地图更新频率"))
    float UpdateInterval = 0.033f; // 30 FPS 


    UPROPERTY(Category="Config", Meta=(ToolTip="小地图能显示的世界半径"))
    double WorldDisplayRadius = 10000.f;

    UPROPERTY(Category="Config", Meta=(ToolTip="小地图UI半径"))
    double DisplayRadiusPixels = 173.f; 

    UPROPERTY(Category="Config")
    FAnchors OffMapMarkAnchor = FAnchors(0.f, 0.f, 1.f, 1.f);

    UPROPERTY(Category="Config")
    FAnchors MarkItemAnchor = FAnchors(0.5f, 0.5f, 0.5f, 0.5f);

    UPROPERTY(Category="Config",Meta=(ToolTip="方向偏移角度(以负X轴为北向)"))
    double DirectionOffset = 180.f;

    double Proportion = 0.18518f;
    double MapSize = 201600.0;

    UMaterialInstanceDynamic TerrainDynamicInstance;

    private UScriptNeonMapComponent MapComponent;

    private ALyraCharacter LocalPlayer;//本地玩家角色

    private FVector LocalPlayerLocation = FVector::ZeroVector;//本地玩家位置

    private TMap<AActor,UNeonMiniMap_MarkItem_TeamMate> TeamMateItemWidgets;//队友图标缓存

    private TMap<AActor,UNeonMiniMap_OffMapMarkItem> OffMapMarkItemWidgets;//离屏指示器图标缓存
    private TMap<FGuid,UNeonMiniMap_OffMapMarkItem> OffMapPOIMarkItemWidgets;//POI离屏指示器图标缓存

    private TMap<FGuid,UNeonMiniMap_MarkItem> POIItemWidgets;//POI图标缓存

    // private TMap<UNeonMiniMap_MarkItem, bool> POIItemWidgetsVisiblity;//POI图标可见性缓存

    private TMap<FGuid, FVector> POILocationCache;//POI位置缓存

    private TArray<FGameplayMessageListenerHandle> MessageHandleList;
    
    private TMap<int64, UNeonMiniMap_PointMark> PointMarkMap;//标记 playerid : markitem
    private TArray<UNeonMiniMap_PointMark> FreePointMarkItems;//标记图标缓存

    private TArray<FNeonMapDroppedData> PlayerDeathDroppedDatas;
    private TMap<FGuid,UNeonMapDeathContainerWidget> DroppedItemCache; //玩家死亡掉落箱UI缓存

    private TArray<int32> MaxOffMapMarkCountPerType;
    
    // private TMap<AActor, UNeonMiniMap_MapMark_Monster> MonsterPointMarkMap;//怪物标记 怪物actor : markitem
    // private TArray<UNeonMiniMap_MapMark_Monster> FreeMonsterPointMarkItems;//怪物标记缓存

    UFUNCTION(BlueprintOverride)
    void OnInitialized()
    {
        ClearAllDatas();
        InitOffMapMarkMaxCounts();
        UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"NeonMiniMapUserWidget OnInitialized");
    }


    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        ClearAllDatas();
        InitOffMapMarkMaxCounts();
        // ChangeTerrainTexByLevel();
        UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"NeonMiniMapUserWidget Construct");
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"NeonMiniMapUserWidget Destruct");
        ClearAllDatas();
        for(auto Handle : MessageHandleList)
        {
            UGameplayMessageSubsystem GPMSubSystem = UGameplayMessageSubsystem::Get();
            if(IsValid(GPMSubSystem))
            {
                GPMSubSystem.UnregisterListener(Handle);
            }
        }
    }

    void ChangeTerrainTexByLevel()
    {
        if(TerrainDataTable == nullptr)
        {
            UE_LOG(n"LogNeonMap",ELogVerbosity::Warning,"WBP MiniMap TerrainDataTable is null");
            return;
        }

        FString LevelName = Gameplay::GetCurrentLevelName();
        UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"WBP MiniMap Current Level Name is " + LevelName);
        if(IsValid(Img_Terrain))
        {
            FNeonMapTerrainData OutTerrainData;
            TerrainDataTable.FindRow(FName(LevelName),OutTerrainData);
            FSlateBrush TerrainBrush = Img_Terrain.Brush;
            TerrainDynamicInstance = Widget::GetDynamicMaterial(TerrainBrush);
            Img_Terrain.SetBrushFromMaterial(TerrainDynamicInstance);
            MapSize = TerrainDynamicInstance.GetScalarParameterValue(n"MapSize");
            Proportion = TerrainDynamicInstance.GetScalarParameterValue(n"Proportion");
            UpdateRetainerSize();

            if(OutTerrainData.MiniMapTexture != nullptr)
            {
                TerrainDynamicInstance.SetTextureParameterValue(n"VirtualMap",OutTerrainData.MiniMapTexture);
                TerrainDynamicInstance.SetTextureParameterValue(n"Map",OutTerrainData.MiniMapTexture);
                TerrainDynamicInstance.SetTextureParameterValue(n"FOW",MapComponent.SourceTexture);
            }
        }
    }

    void ClearAllDatas()
    {

        for(auto& Item : TeamMateItemWidgets)
        {   
            auto Value = Item.GetValue();
            Value.RemoveFromParent();
        }
        for(auto& Item : OffMapMarkItemWidgets)
        {
            auto Value = Item.GetValue();
            Value.RemoveFromParent();
        }

        for(auto& Item : POIItemWidgets)
        {
            auto Value = Item.GetValue();
            Value.RemoveFromParent();
        }
        for(auto& Item : OffMapPOIMarkItemWidgets)
        {
            auto Value = Item.GetValue();
            Value.RemoveFromParent();
        }

        TeamMateItemWidgets.Empty();
        OffMapMarkItemWidgets.Empty();
        POIItemWidgets.Empty();
        // POIItemWidgetsVisiblity.Empty();
        POILocationCache.Empty();
        OffMapPOIMarkItemWidgets.Empty();
    }


    UFUNCTION(BlueprintOverride)
    void Tick(FGeometry MyGeometry, float InDeltaTime)
    {
        TimeSinceLastUpdate += InDeltaTime;
        if(TimeSinceLastUpdate >= UpdateInterval)
        {
            if(MapComponent == nullptr)
            {
                FindMapComponent();
            }
            else
            {
                UpdateMiniMap();
            }
            TimeSinceLastUpdate = 0.f;
        }
    }

    void UpdateRetainerSize(){
        UCanvasPanelSlot RetainerTaskSlot = WidgetLayout::SlotAsCanvasSlot(RetainerBox_Task);
        UCanvasPanelSlot ImageTerrainSlot = WidgetLayout::SlotAsCanvasSlot(Img_Terrain);
        FVector2D terrainSize = ImageTerrainSlot.GetSize();
        terrainSize = terrainSize * (1 / Proportion);
        RetainerTaskSlot.SetSize(terrainSize);
    }

    void DebugShowFOW()
    {
        if(IsValid(MapComponent))
        {
            UImage FOWImage = Cast<UImage>(NewObject(this, UImage));
            if(IsValid(FOWImage))
            {
                FOWImage.SetBrushFromTexture(MapComponent.SourceTexture);
                Canvas_Main.AddChild(FOWImage);
                
                UCanvasPanelSlot MarkItemSlot = WidgetLayout::SlotAsCanvasSlot(FOWImage);
                // MarkItemSlot.SetAnchors(MarkItemAnchor);
                MarkItemSlot.SetSize(FVector2D(512.f, 512.f));
                MarkItemSlot.SetAlignment(FVector2D(0.5f, 0.5f));
                MarkItemSlot.SetPosition(FVector2D(-256.f, 256.f));
            }
        }
    }

    UFUNCTION()
    void FindMapComponent()
    {
        AGameStateBase GameState = Gameplay::GetGameState();
        if(IsValid(GameState))
        {
           TArray<UScriptNeonMapComponent> MapComponents = LyraSystem::FindComponentsByClass(GameState,UScriptNeonMapComponent,true);
            if(MapComponents.Num() > 0)
            {
                MapComponent = MapComponents[0];

                // Image_Test.SetBrushFromTexture(MapComponent.SourceTexture);
                // DebugShowFOW();

                //临时放在这里，不知道什么原因。Construct的日志没有打印
                ChangeTerrainTexByLevel();

                if(!MapComponent.OnActorBeScannedDelegete.IsBound())
                {
                    MapComponent.OnActorBeScannedDelegete.AddUFunction(this,n"OnActorBeScanned");

                    UGameplayMessageSubsystem GPMSubSystem = UGameplayMessageSubsystem::Get();
                    if(IsValid(GPMSubSystem))
                    {
                        FGameplayMessageListenerHandle POIFinishedHandle = GPMSubSystem.RegisterListener(GameplayTags::Event_Map_TaskFinished,this,n"OnTaskFinished",FTaskMessageStruct());
                        FGameplayMessageListenerHandle PlayerDeathStartedHandle = GPMSubSystem.RegisterListener(GameplayTags::Event_Player_OnDeathStarted,this,n"OnPlayerDeathStarted",FLyraVerbMessage());
                        FGameplayMessageListenerHandle POIAcceptedHandle = GPMSubSystem.RegisterListener(GameplayTags::Event_Map_TaskAccepted,this,n"OnTaskAcceped",FTaskMessageStruct());
                        MessageHandleList.Add(POIFinishedHandle);
                        MessageHandleList.Add(PlayerDeathStartedHandle);
                        MessageHandleList.Add(POIAcceptedHandle);
                    }
                }

                MapComponent.OnMarkerDataChanged.AddUFunction(this, n"OnMarkerDataChangedEvent");

                //获取玩家死亡掉落箱数据
                PlayerDeathDroppedDatas = MapComponent.PlayerDeathDroppedDatas;
                MapComponent.OnPlayerDeathDropped.AddUFunction(this, n"OnPlayerDeathDropEvent");
            }
        }
    }

    UNeonMiniMap_PointMark GetMarkItem(){
        if (FreePointMarkItems.Num() > 0)
        {
            UNeonMiniMap_PointMark MarkItem = FreePointMarkItems[0];
            FreePointMarkItems.RemoveAt(0);

            MarkItem.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
            return MarkItem;
        }

        UNeonMiniMap_PointMark MarkItem = Cast<UNeonMiniMap_PointMark>(NewObject(this, PointMarkClass));
        CanvasPanel_Mark.AddChild(MarkItem);
        UCanvasPanelSlot MarkItemSlot = WidgetLayout::SlotAsCanvasSlot(MarkItem);
        MarkItemSlot.SetAnchors(MarkItemAnchor);
        MarkItemSlot.SetSize(FVector2D(100.f, 100.f));
        MarkItemSlot.SetAlignment(FVector2D(0.5f, 0.5f));
        MarkItem.OnAnimationFinishDelegate.AddUFunction(this, n"OnPointMarkAnimationFinish");
        return MarkItem;
    }

    UFUNCTION()
    void OnPointMarkAnimationFinish(UNeonMiniMap_PointMark MarkItem, UWidgetAnimation Animation)
    {
        if (Animation == MarkItem.AnimOut)
        {
            MarkItem.SetVisibility(ESlateVisibility::Collapsed);
            FreePointMarkItems.Add(MarkItem);
        }
    }


    FVector2D CalcRetainerPos(FVector WorldPos)
    {
        return CalcRetainerPos(FVector2D(WorldPos.X, WorldPos.Y));
    }

    FVector2D CalcRetainerPos(FVector2D WorldPos)
    {
        FVector2D RetainerPos = WorldPos / MapSize;
        UCanvasPanelSlot RetainerTaskSlot = WidgetLayout::SlotAsCanvasSlot(RetainerBox_Task);
        RetainerPos = RetainerPos * RetainerTaskSlot.GetSize();

        return FVector2D(-RetainerPos.Y, RetainerPos.X);
    }

    UFUNCTION()
    void OnMarkerDataChangedEvent(TArray<FNeonPlayerMapMarkerData> NewMarkerDatas)
    {
        UCanvasPanelSlot RetainerTaskSlot = WidgetLayout::SlotAsCanvasSlot(RetainerBox_Task);
        TSet<int64> PlayerIds;
        for(auto& MarkerData : NewMarkerDatas)
        {
            PlayerIds.Add(MarkerData.PlayerUID);

            if (PointMarkMap.Contains(MarkerData.PlayerUID))
            {
                if (PointMarkMap[MarkerData.PlayerUID].MarkerGuid != MarkerData.MarkerGuid)
                {
                    //玩家标记了新的mark, 旧的淡出
                    PointMarkMap[MarkerData.PlayerUID].PlayAnimationOut();
                }else{
                    continue;
                }
            }

            FVector2D MarkPointLoc2D = FVector2D(MarkerData.WorldLocation.X, MarkerData.WorldLocation.Y);
            FVector2D off = MarkPointLoc2D / MapSize;
            off = off * RetainerTaskSlot.GetSize();
            FVector2D offPos = FVector2D(-off.Y, off.X);

            UNeonMiniMap_PointMark MarkItem = Cast<UNeonMiniMap_PointMark>(GetMarkItem());
            MarkItem.MarkerGuid = MarkerData.MarkerGuid;
            MarkItem.SetRenderTranslation(offPos);
            MarkItem.PlayAnimationStart();
            MarkItem.IconMapPoinMark.SetColorAndOpacity(MarkerData.MarkerColor);
            PointMarkMap.Add(MarkerData.PlayerUID, MarkItem);
        }

        for(auto& MarkItem : PointMarkMap)
        {
            if(!PlayerIds.Contains(MarkItem.GetKey()))
            {
                MarkItem.GetValue().PlayAnimationOut();
            }
        }
    }

    UFUNCTION()
    void OnActorBeScanned(FGuid ActorGuid)
    {
        PlayAnimation(AnimScanningLoop, 0.f, 1, EUMGSequencePlayMode::Forward, 1.25f, false);
        if(POIItemWidgets.Contains(ActorGuid))
        {
            // auto TaskSubjectDatas = MapComponent.GetMapTaskSubjectDatas();
            auto TaskData = UTaskDataProvider::Get().GetTaskData(ActorGuid);
            FNeonMapTaskSubjectData SubjectData;

            //不可做的主线任务
            if (TaskData.RuntimeTaskType == TaskStateTreeType::ETaskType::MainLine && TaskData.TaskState == TaskStateTreeType::ETaskState::Init)
            {
                POIItemWidgets[ActorGuid].PlayAnimLock();
                return;
            }
            // if (TaskSubjectDatas.Find(ActorGuid, SubjectData)){
            //     ENeonMapSubjectState SubjectState = SubjectData.State;
            //     TaskStateTreeType::ETaskState TaskState = TaskData.TaskState;
            //     if(TaskState == TaskStateTreeType::ETaskState::Init && SubjectState == ENeonMapSubjectState::Normal)
            //     {
            //         POIItemWidgets[ActorGuid].PlayAnimActive();
            //         return;
            //     }
            // }

            POIItemWidgets[ActorGuid].PlayAnimOn();
        }
    }

    UFUNCTION()
    void OnTaskAcceped(FGameplayTag GameTag, FTaskMessageStruct Msg)
    {
        FGuid TaskGuid = Msg.TaskActorId;
        if(POIItemWidgets.Contains(TaskGuid))
        {
            auto TaskData = UTaskDataProvider::Get().GetTaskData(TaskGuid);
            // TaskStateTreeType::ETaskState TaskState = TaskData.TaskState;
            if (TaskData.RuntimeTaskType == TaskStateTreeType::ETaskType::MainLine)
            {
                POIItemWidgets[TaskGuid].PlayAnimOn();
            }
        }
    }

    UFUNCTION()
    void OnTaskFinished(FGameplayTag GameTag, FTaskMessageStruct Msg)
    {
        FGuid TaskGuid = Msg.TaskActorId;

        if(POIItemWidgets.Contains(TaskGuid))
        {
            POIItemWidgets[TaskGuid].PlayCompleteAnim();
            UE_LOG(n"LogNeonMap",ELogVerbosity::Log," MiniMap OnTaskFinished TaskGuid: " + TaskGuid.ToString());
        }
    }

    //监听角色死亡事件，死亡后清除玩家数据
    UFUNCTION()
    void OnPlayerDeathStarted(FGameplayTag GameTag, FLyraVerbMessage Msg)
    {
        AActor Character = Cast<AActor>(Msg.Instigator);
        if(IsValid(Character))
        {
            if(Character == LocalPlayer)
            {
                LocalPlayer = nullptr;
                UE_LOG(n"LogNeonMap",ELogVerbosity::Log," MiniMap LocalPlayer is null");
                return;
            }

            for(TMapIterator<AActor,UNeonMiniMap_MarkItem_TeamMate>& It : TeamMateItemWidgets)
            {
                AActor Key = It.GetKey();
                UNeonMiniMap_MarkItem_TeamMate Value = It.GetValue();
                if (IsValid(Key) && (Key == Character))
                {
                    Value.RemoveFromParent();
                    It.RemoveCurrent();
                    break;
                }
            }

            for(TMapIterator<AActor,UNeonMiniMap_OffMapMarkItem>& It : OffMapMarkItemWidgets)
            {
                AActor Key = It.GetKey();
                UNeonMiniMap_OffMapMarkItem Value = It.GetValue();
                if (IsValid(Key) && (Key == Character))
                {
                    Value.RemoveFromParent();
                    It.RemoveCurrent();
                    break;
                }
            }
        }
    }


    UFUNCTION()
    void UpdateMiniMap()
    {
        UpdatePlayerPosition();
        UpdatePOIPosition();
        // UpdateMonsterPoints();
    }

    //Player Position Update Start
    UFUNCTION()
    void UpdatePlayerPosition()
    {
        auto PlayerDatas = MapComponent.GetMapPlayerDatas();
        
        for(auto& Data :PlayerDatas)
        {
            ALyraCharacter Character = Data.Player.Get();
            FLinearColor PlayerColor = Data.PlayerColor;

            if(!IsValid(Character) || !Character.IsAlive()) continue;

            if(!IsValid(LocalPlayer))
            {
                AController PC = Character.GetController();
                if(!IsValid(PC)) continue;
                ALyraPlayerController LPC = Cast<ALyraPlayerController>(PC);
                if(IsValid(LPC))
                {
                    UE_LOG(n"LogNeonMap",ELogVerbosity::Log," MiniMap LocalPlayer is not valid, set to Character");
                    LocalPlayer = Character;
                    Img_Self.SetColorAndOpacity(PlayerColor);
                }
            }
            FNeonMapPlayerMovementData PlayerMovementData = MapComponent.GetMapPlayerMovementData(Character);
            if(LocalPlayer == Character)
            {
                UpdateLocalPlayerDirection(PlayerMovementData);
            }
            else
            {
                UTexture2D PlayerIcon = Data.Icon;
                UpdateTeamMatePosition(PlayerMovementData,Character,PlayerColor,PlayerIcon);
            }
        }
    }

    //更新本地玩家方向
    // UFUNCTION()
    void UpdateLocalPlayerDirection(FNeonMapPlayerMovementData Data)
    {
        LocalPlayerLocation = Data.Position;
        Overlay_Player.SetRenderTransformAngle(Data.FacingDirection);
    }


    //更新队友位置和方向
    UFUNCTION()
    void UpdateTeamMatePosition(FNeonMapPlayerMovementData MovementData,ALyraCharacter Character,FLinearColor PlayerColor,UTexture2D PlayerIcon)
    {
        if(TeamMateItemWidgets.Num() > 0 && TeamMateItemWidgets.Contains(Character))
        {
            //更新队友位置
            FVector TeamMateLoc = MovementData.Position;
            FVector2D TeamMateLoc2D = FVector2D(TeamMateLoc.X, TeamMateLoc.Y);
            FVector2D LocalPlayerLoc2D = FVector2D(LocalPlayerLocation.X, LocalPlayerLocation.Y);
            FVector2D OffsetUnScaled2D = TeamMateLoc2D - LocalPlayerLoc2D;
            FVector OffsetUnScaled = TeamMateLoc - LocalPlayerLocation;

            //检查距离并设置可见性
            double DistanceSquared = OffsetUnScaled2D.SizeSquared();
            double MaxDistanceSquared = WorldDisplayRadius * WorldDisplayRadius;
            const bool bIsOffMap = DistanceSquared > MaxDistanceSquared;

            if(bIsOffMap)
            {
                TeamMateItemWidgets[Character].SetVisibility(ESlateVisibility::Collapsed);
                OffMapMarkItemWidgets[Character].SetVisibility(ESlateVisibility::SelfHitTestInvisible);
                UpdateOffMapMarkPosition(Character, OffsetUnScaled);
            }
            else
            {
                TeamMateItemWidgets[Character].SetVisibility(ESlateVisibility::SelfHitTestInvisible);
                OffMapMarkItemWidgets[Character].SetVisibility(ESlateVisibility::Collapsed);
                double Scale = DisplayRadiusPixels / WorldDisplayRadius;
                FVector2D ScaledOffset = OffsetUnScaled2D * Scale;
                FVector2D TeamMatePosition = FVector2D(-ScaledOffset.Y,ScaledOffset.X);
                TeamMateItemWidgets[Character].SetRenderTranslation(TeamMatePosition);
                //更新队友方向
                double DirectionYaw = MovementData.FacingDirection + DirectionOffset;
                TeamMateItemWidgets[Character].UpdateTeamMateDirection(DirectionYaw);
            }
        }
        else
        {
            RemoveUnValidItem();
            UNeonMiniMap_MarkItem_TeamMate TeamMateItem = Cast<UNeonMiniMap_MarkItem_TeamMate>(NewObject(this, MarkItemClass));
            UNeonMiniMap_OffMapMarkItem OffMapMarkItem = Cast<UNeonMiniMap_OffMapMarkItem>(NewObject(this, OffMapMarkItemClass));

            //设置队友图标
            Canvas_TeamMate.AddChild(TeamMateItem);
            TeamMateItemWidgets.Add(Character, TeamMateItem);
            UpdateMarkItemOffset(TeamMateItem);

            //设置贴边图标
            Canvas_OffMapMark.AddChild(OffMapMarkItem);
            OffMapMarkItemWidgets.Add(Character, OffMapMarkItem);
            UpdateOffMapMarkOffset(OffMapMarkItem);
            
            //设置图标颜色
            TeamMateItem.SetTeamMateIconColor(PlayerColor);
            TeamMateItem.SetTeamMateIconBrush(PlayerIcon);
            OffMapMarkItem.SetIconColor(PlayerColor);
        }
    }


    UFUNCTION()
    void RemoveUnValidItem()
    {
        for(TMapIterator<AActor,UNeonMiniMap_MarkItem_TeamMate>& It : TeamMateItemWidgets)
        {
            AActor Key = It.GetKey();
            UNeonMiniMap_MarkItem_TeamMate Value = It.GetValue();
            if (!IsValid(Key))
            {
                Value.RemoveFromParent();
                It.RemoveCurrent();
            }
        }

        for(TMapIterator<AActor,UNeonMiniMap_OffMapMarkItem>& It : OffMapMarkItemWidgets)
        {
            AActor Key = It.GetKey();
            UNeonMiniMap_OffMapMarkItem Value = It.GetValue();
            if (!IsValid(Key))
            {
                Value.RemoveFromParent();
                It.RemoveCurrent();
            }
        }

    }

    //Player Position Update End


    //POI Position Update Start
    UFUNCTION()
    void UpdatePOIPosition()
    {
        TArray<FMapPOIDistanceCandidate> POIDistanceCandidates;
        auto TaskSubjectDatas = MapComponent.GetMapTaskSubjectDatas();
        auto Subsystem = UNeonMapSubsystem::Get();
        if (!IsValid(Subsystem)) return;

        for(auto SubjectData : TaskSubjectDatas)
        {
            FGuid TaskGuid = SubjectData.GetKey();
            ENeonMapSubjectState SubjectState = SubjectData.GetValue().State;

            auto TaskData = UTaskDataProvider::Get().GetTaskData(TaskGuid);
            auto TaskInfo = Subsystem.GetMapTaskInfoByGuid(TaskGuid);

            //判断当前任务类型，如果是主线并且没有在任务列表里，就不显示

            // //旧的任务状态逻辑，三种状态 TODO ： 修改为四种状态
            // if(MapComponent.MainTaskArray.Num() > 0 && MapComponent.MainTaskArray.Contains(TaskGuid))
            // {
            //     if(TaskState == TaskStateTreeType::ETaskState::Init && SubjectState == ENeonMapSubjectState::Normal)
            //     {
            //         //应该是不可做但显示在地图上
            //     }
            //     else
            //     {
            //         continue;
            //     }
            // }

            if(POIItemWidgets.Contains(TaskGuid))
            {
                if(SubjectState != ENeonMapSubjectState::Hidden)
                {
                    //获取POI的2D位置并缓存
                    FVector POILoc;
                    if(POILocationCache.Contains(TaskGuid))
                    {
                        POILoc = POILocationCache[TaskGuid];
                    }
                    else
                    {
                        POILoc = TaskData.TaskActorServerLocation;
                        POILocationCache.Add(TaskGuid, POILoc);
                    }
                    FVector2D POILoc2D = FVector2D(POILoc.X, POILoc.Y);

                    //获取本人位置
                    FVector2D LocalPlayerLoc2D = FVector2D(LocalPlayerLocation.X, LocalPlayerLocation.Y);
                    FVector2D OffsetUnScaled2D = POILoc2D - LocalPlayerLoc2D;
                    double DistanceSquared = OffsetUnScaled2D.SizeSquared();
                    double MaxDistanceSquared = WorldDisplayRadius * WorldDisplayRadius;
                    const bool bIsOffMap = DistanceSquared > MaxDistanceSquared;
                    if(bIsOffMap)
                    {
                        POIItemWidgets[TaskGuid].SetVisibility(ESlateVisibility::Collapsed);
                        OffMapPOIMarkItemWidgets[TaskGuid].SetVisibility(ESlateVisibility::SelfHitTestInvisible);
                        UpdatePOIOffMapMarkPosition(TaskGuid, POILoc - LocalPlayerLocation);
                        POIDistanceCandidates.Add(FMapPOIDistanceCandidate(TaskGuid, DistanceSquared));
                    }
                    else
                    {
                        POIItemWidgets[TaskGuid].SetVisibility(ESlateVisibility::SelfHitTestInvisible);
                        OffMapPOIMarkItemWidgets[TaskGuid].SetVisibility(ESlateVisibility::Collapsed);
                        // double Scale = DisplayRadiusPixels / WorldDisplayRadius;
                        // FVector2D ScaledOffset = OffsetUnScaled2D * Scale;
                        // FVector2D POIPosition = FVector2D(-ScaledOffset.Y,ScaledOffset.X);
                        // POIPosition = CanvasPanel_POI.GetCachedGeometry().LocalToRoundedLocal(POIPosition);
                        // POIItemWidgets[TaskGuid].SetRenderTranslation(POIPosition);

                        UCanvasPanelSlot RetainerTaskSlot = WidgetLayout::SlotAsCanvasSlot(RetainerBox_Task);
                        FVector2D off = POILoc2D / MapSize;
                        off = off * RetainerTaskSlot.GetSize();
                        FVector2D offPos = FVector2D(-off.Y, off.X);
                        POIItemWidgets[TaskGuid].SetRenderTranslation(offPos);
                    }
                }
            }
            else
            {
                TSubclassOf<UNeonMiniMap_MarkItem> TaskItemClass = GetTaskWidgetClass(TaskGuid);
                if(TaskItemClass == nullptr) continue;
                UNeonMiniMap_MarkItem POIItem = Cast<UNeonMiniMap_MarkItem>(NewObject(this, TaskItemClass));
                UNeonMiniMap_OffMapMarkItem OffMapMarkItem = Cast<UNeonMiniMap_OffMapMarkItem>(NewObject(this, OffMapMarkItemPOIClass));
                OffMapPOIMarkItemWidgets.Add(TaskGuid, OffMapMarkItem);
                CanvasPanel_POI.AddChild(POIItem);
                Canvas_OffMapMark.AddChild(OffMapMarkItem);

                //设置贴边图标
                OffMapMarkItem.SetIconTexture(TaskInfo.TaskIcon);
                FLinearColor IconColor;
                POIItem.GetIconColorAndOpacity(IconColor);
                OffMapMarkItem.SetIconColor(IconColor);
                UpdateOffMapMarkOffset(OffMapMarkItem);
                OffMapMarkItem.SetVisibility(ESlateVisibility::Collapsed);

                //设置POI图标
                POIItemWidgets.Add(TaskGuid, POIItem);
                POIItem.SetRenderScale(FVector2D(POIItem.IconScale, POIItem.IconScale));
                UpdateMarkItemOffset(POIItem);

                //设置POI图标颜色
                POIItem.SetTaskIconBrush(TaskInfo.TaskIcon);
                POIItem.SetTaskCornerColor(TaskInfo.AwardColor);

                //默认隐藏
                POIItem.SetVisibility(ESlateVisibility::Collapsed);
                // POIItemWidgetsVisiblity.Add(POIItem, false);

                //主线任务，前置任务未完成, 并且已被扫描
                if (TaskData.RuntimeTaskType == TaskStateTreeType::ETaskType::MainLine 
                    && TaskData.TaskState == TaskStateTreeType::ETaskState::Init 
                    && SubjectState != ENeonMapSubjectState::Hidden)
                {
                    POIItem.PlayAnimLock();
                }
            }
        }

        if(Subsystem != nullptr)
        {
            POIDistanceCandidates.Sort();
            TArray<int32> OffMapMarkCounts;
            OffMapMarkCounts.SetNum(ENeonMapPOIType::Max);
            for(int32 i = 0; i < POIDistanceCandidates.Num(); i++)
            {
                auto POIType = Subsystem.GetPOITypeByGuid(POIDistanceCandidates[i].Guid);

                OffMapMarkCounts[POIType]++;
                if (OffMapMarkCounts[POIType] > MaxOffMapMarkCountPerType[POIType])
                {
                    FMapPOIDistanceCandidate Candidate = POIDistanceCandidates[i];
                    UNeonMiniMap_OffMapMarkItem OffMapMarkItem = OffMapPOIMarkItemWidgets[Candidate.Guid];
                    OffMapMarkItem.SetVisibility(ESlateVisibility::Collapsed);
                }
            }
        }

    }
    //POI Position Update End

    TSubclassOf<UNeonMiniMap_MarkItem> GetTaskWidgetClass(FGuid TaskGuid)
    {

        UNeonMapSubsystem Subsystem = UNeonMapSubsystem::Get();
        if(Subsystem == nullptr) return nullptr;

        auto TaskType = Subsystem.GetPOITypeByGuid(TaskGuid);
        switch(TaskType)
        {
            case ENeonMapPOIType::BranchTask:
                return BranchTaskItemClass;
            case ENeonMapPOIType::MainTask:
                return MainTaskItemClass;
            case ENeonMapPOIType::Threat:
                return HiveTaskItemClass;
            case ENeonMapPOIType::Special:
                return RadarBeaconTaskItemClass;
            default:
                break;
        }
        return nullptr;
    }

    //更新离屏指示器位置
    UFUNCTION()
    void UpdateOffMapMarkPosition(AActor InActotr,FVector InOffsetUnScaled)
    {
        UNeonMiniMap_OffMapMarkItem OffMapMarkItem = OffMapMarkItemWidgets[InActotr];
        UpdateOffMapMarkPositionImpl(OffMapMarkItem, InOffsetUnScaled);
    }

    UFUNCTION()
    void UpdatePOIOffMapMarkPosition(FGuid TaskGuid,FVector InOffsetUnScaled)
    {
        UNeonMiniMap_OffMapMarkItem OffMapMarkItem = OffMapPOIMarkItemWidgets[TaskGuid];
        UpdateOffMapMarkPositionImpl(OffMapMarkItem, InOffsetUnScaled);
    }

    //更新离屏指示器位置
    UFUNCTION()
    void UpdateOffMapMarkPositionImpl(UNeonMiniMap_OffMapMarkItem OffMapMarkItem,FVector InOffsetUnScaled)
    {
        FVector DirectionOnMap =  InOffsetUnScaled.GetSafeNormal2D(0.0001f);
        double AngleRad  = Math::Atan2(DirectionOnMap.Y, DirectionOnMap.X);//获取弧度
        double AngelDeg = Math::RadiansToDegrees(AngleRad);//将弧度转换为角度
        double FinalAngel = AngelDeg + DirectionOffset;
        if (IsValid(OffMapMarkItem))
        {
            OffMapMarkItem.SetRenderTransformAngle(FinalAngel);
            OffMapMarkItem.SetIconRenderTransformAngle(FinalAngel);
        }
    }

    UFUNCTION()
    void UpdateOffMapMarkOffset(UNeonMiniMap_OffMapMarkItem OffMapMarkItem)
    {
        UCanvasPanelSlot OffMapMarkItemSlot = WidgetLayout::SlotAsCanvasSlot(OffMapMarkItem);
        OffMapMarkItemSlot.SetAnchors(OffMapMarkAnchor);
        FMargin OffSet = OffMapMarkItemSlot.GetOffsets();
        OffSet.Left = 0.f;
        OffSet.Right = 0.f;
        OffSet.Top = 0.f;
        OffSet.Bottom = 0.f;
        OffMapMarkItemSlot.SetOffsets(OffSet);
    }

    UFUNCTION()
    void UpdateMarkItemOffset(UUserWidget MarkItem)
    {
        UCanvasPanelSlot MarkItemSlot = WidgetLayout::SlotAsCanvasSlot(MarkItem);
        MarkItemSlot.SetAnchors(MarkItemAnchor);
        MarkItemSlot.SetSize(FVector2D(100.f, 100.f));
        MarkItemSlot.SetAlignment(FVector2D(0.5f, 0.5f));
    }

    // AI Invasion Event Start+
    UFUNCTION()
    void UpdateInvasionEventState(bool bActivate)
    {
        if (bActivate)
        {
            UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"WBP_MiniMap:UpdateInvasionEventState - AI Invasion Event Activated");
            PlayAnimation(AnimOnInvadeLoop, 0.0, 0, EUMGSequencePlayMode::Forward, 1, false);
            FrameInvade.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        }
        else
        {
            UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"WBP_MiniMap:UpdateInvasionEventState - AI Invasion Event Deactivated");
            StopAnimation(AnimOnInvadeLoop);
            FrameInvade.SetVisibility(ESlateVisibility::Hidden);
        }
    }
    // AI Invasion Event End

    //创建玩家死亡掉落箱UI
    void CreateDroppedItem(FNeonMapDroppedData DroppedData)
    {
        FGuid MarkerGuid = DroppedData.DropMarkerId;
        FVector2D RetainerPos = CalcRetainerPos(DroppedData.DropLocation);
        UNeonMapDeathContainerWidget DroppedItem = Cast<UNeonMapDeathContainerWidget>(NewObject(this, DeathContainerItemClass));
        CanvasPanel_DropBox.AddChild(DroppedItem);
        UCanvasPanelSlot DroppedItemSlot = WidgetLayout::SlotAsCanvasSlot(DroppedItem);
        DroppedItemSlot.SetAnchors(FAnchors(0.5f,0.5f,0.5f,0.5f));
        DroppedItemSlot.SetAlignment(FVector2D(0.5f, 0.5f));
        DroppedItem.SetRenderTranslation(RetainerPos);
        DroppedItem.SetGlobalScale(true);
        DroppedItemCache.Add(MarkerGuid,DroppedItem);
    }

    //移除无效的玩家死亡掉落箱UI
    void RemoveUnvalidDroppedItems()
    {
        TArray<FGuid> Cache;
        for(auto& Item : DroppedItemCache)
        {
            FGuid DropGuid = Item.GetKey();
            bool bIsValid = false;
            for(auto& DroppedData : PlayerDeathDroppedDatas)
            {
                if(DroppedData.DropMarkerId == DropGuid)
                {
                    bIsValid = true;
                    break;
                }
            }
            if(!bIsValid)
            {
                Cache.Add(DropGuid);
            }
        }

        for(auto& UnvalidGuid : Cache)
        {
            if(DroppedItemCache.Contains(UnvalidGuid))
            {
                auto UnvalidItem = DroppedItemCache[UnvalidGuid];
                UnvalidItem.PlayAnimComplete();
                DroppedItemCache.Remove(UnvalidGuid);
            }
        }
    }

    //更新玩家死亡掉落箱UI
    UFUNCTION()
    void UpdatePlayerDeathDroppedItem()
    {
        RemoveUnvalidDroppedItems();

        if(PlayerDeathDroppedDatas.Num() <= 0)
        {
            return;
        }

        for(auto& DroppedData : PlayerDeathDroppedDatas)
        {
            FGuid DropMarkerId = DroppedData.DropMarkerId;
            FVector2D RetainerPos = CalcRetainerPos(DroppedData.DropLocation);
            if(DroppedItemCache.Num() > 0 && DroppedItemCache.Contains(DropMarkerId))
            {
                DroppedItemCache[DropMarkerId].SetRenderTranslation(RetainerPos);
            }
            else
            {
                CreateDroppedItem(DroppedData);
            }
        }
    }

    //玩家死亡掉落箱显示
    UFUNCTION()
    void OnPlayerDeathDropEvent(TArray<FNeonMapDroppedData> NewDroppedDatas)
    {
        PlayerDeathDroppedDatas = NewDroppedDatas;
        UpdatePlayerDeathDroppedItem();
    }

    void InitOffMapMarkMaxCounts()
    {
        UNeonMapSubsystem Subsystem = UNeonMapSubsystem::Get();
        if(Subsystem == nullptr) return;
        MaxOffMapMarkCountPerType.SetNum(ENeonMapPOIType::Max);
        for(int32 i = 0; i < MaxOffMapMarkCountPerType.Num(); i++)
        {
            MaxOffMapMarkCountPerType[i] = Subsystem.GetMiniMapEdgeMaxNumByType(ENeonMapPOIType(i));
        }
    }

    // //获取本队玩家位置
    // TArray<FVector> GetPlayerLocations()
    // {
    //     TArray<FVector> PlayerLocations;
    //     if (MapComponent == nullptr) return PlayerLocations;

    //     auto PlayerDatas = MapComponent.GetMapPlayerDatas();
        
    //     for(auto& Data :PlayerDatas)
    //     {
    //         ALyraCharacter Character = Data.Player.Get();
    //         FLinearColor PlayerColor = Data.PlayerColor;

    //         if(!IsValid(Character) || !Character.IsAlive()) continue;

    //         FNeonMapPlayerMovementData PlayerMovementData = MapComponent.GetMapPlayerMovementData(Character);
    //         PlayerLocations.Add(PlayerMovementData.Position);
    //     }
    //     return PlayerLocations;
    // }

    // UNeonMiniMap_MapMark_Monster GetFreeMonsterPointMarkItem()
    // {
    //     if (FreeMonsterPointMarkItems.Num() > 0)
    //     {
    //         UNeonMiniMap_MapMark_Monster MarkItem = FreeMonsterPointMarkItems[0];
    //         FreeMonsterPointMarkItems.RemoveAt(0);

    //         MarkItem.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    //         return MarkItem;
    //     }

    //     UNeonMiniMap_MapMark_Monster MarkItem = Cast<UNeonMiniMap_MapMark_Monster>(NewObject(this, MonsterMapMarkClass));
    //     CanvasPanel_POI.AddChild(MarkItem);
    //     UCanvasPanelSlot MarkItemSlot = WidgetLayout::SlotAsCanvasSlot(MarkItem);
    //     MarkItemSlot.SetAnchors(MarkItemAnchor);
    //     MarkItemSlot.SetAlignment(FVector2D(0.5f, 0.5f));
    //     return MarkItem;
    // }

    // void UpdateMonsterPoints()
    // {
    //     auto PlayerLocations = GetPlayerLocations();
    //     TArray<AActor> Monsters;
    //     Gameplay::GetAllActorsOfClass(ANeonAICharacter,Monsters);

    //     double PlayerExploreDistance = 10000.f;

    //     TArray<AActor> VisibleMonsters;
    //     TArray<AActor> InvisibleMonsters;
    //     for (AActor Monster : Monsters)
    //     {
    //         ANeonAICharacter AICharacter = Cast<ANeonAICharacter>(Monster);
    //         if (!IsValid(AICharacter) || !AICharacter.IsAlive())
    //         {
    //             continue;
    //         }

    //         FVector MonsterLocation = AICharacter.GetActorLocation();
    //         bool bVisible = false;
    //         for(FVector PlayerLocation : PlayerLocations)
    //         {
    //             double Distance = MonsterLocation.Distance(PlayerLocation);
    //             if(Distance < PlayerExploreDistance)
    //             {
    //                 bVisible = true;
    //                 break;
    //             }
    //         }
    //         if (bVisible)
    //         {
    //             VisibleMonsters.Add(AICharacter);
    //         }
    //         else
    //         {
    //             InvisibleMonsters.Add(AICharacter);
    //         }
    //     }
        
    //     for (AActor Monster : VisibleMonsters)
    //     {
    //         ANeonAICharacter AICharacter = Cast<ANeonAICharacter>(Monster);
    //         if (!IsValid(AICharacter) || !AICharacter.IsAlive())
    //         {
    //             continue;
    //         }
    //         UNeonMiniMap_MapMark_Monster MarkItem = nullptr;
    //         if (MonsterPointMarkMap.Contains(AICharacter))
    //         {
    //             MarkItem = MonsterPointMarkMap[AICharacter];
    //             MarkItem.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    //         }else{
    //             MarkItem = GetFreeMonsterPointMarkItem();
    //             MonsterPointMarkMap.Add(AICharacter, MarkItem);
    //             AICharacter.OnCharacterDeath.AddUFunction(this, n"OnMonsterDeath");
    //         }
    //         FVector2D RetainerPos = CalcRetainerPos(AICharacter.GetActorLocation());
    //         MarkItem.SetRenderTranslation(RetainerPos);
    //         // MarkItem.SetVisibility(ESlateVisibility::Collapsed);
    //     }

    //     for (AActor Monster : InvisibleMonsters)
    //     {
    //         ANeonAICharacter AICharacter = Cast<ANeonAICharacter>(Monster);
    //         if (!IsValid(AICharacter) || !AICharacter.IsAlive())
    //         {
    //             continue;
    //         }

    //         if (MonsterPointMarkMap.Contains(AICharacter))
    //         {
    //             UNeonMiniMap_MapMark_Monster MarkItem = MonsterPointMarkMap[AICharacter];
    //             MarkItem.SetVisibility(ESlateVisibility::Collapsed);
    //         }
    //     }
    // }

    // UFUNCTION()
    // void OnMonsterDeath(ACharacter Character)
    // {
    //     ANeonAICharacter Monster = Cast<ANeonAICharacter>(Character);
    //     if( Monster == nullptr)
    //     {
    //         return;
    //     }

    //     if(MonsterPointMarkMap.Contains(Monster))
    //     {
    //         UNeonMiniMap_MapMark_Monster MarkItem = MonsterPointMarkMap[Monster];
    //         MarkItem.SetVisibility(ESlateVisibility::Collapsed);
    //         FreeMonsterPointMarkItems.Add(MarkItem);
    //         MonsterPointMarkMap.Remove(Monster);
    //     }
    // }

}