event void FNeonLargeMapTick();

class UNeonLargeMapDetailsWnd : UWndBase
 {
    UNeonLargeMapWidget_Details LargeMapWidget;

    private UNeonMapSubsystem MapSubsystem; //地图子系统

    FNeonMapTaskItemEvent OnMapItemHoveredEvent;// 任务图标悬停事件

    FNeonMapTaskItemEvent OnMapItemUnHoveredEvent;// 任务图标取消悬停事件

    const FName _TickTag = n"NeonLargeMapWidget_Details_Tick";

    // Task Item Cache
    TMap<FGuid,UNeonLargeMapUserWidget__MainTask> MainTaskItemCache;

    TMap<FGuid,UNeonLargeMapUserWidget__BranchTask> BranchTaskItemCache;

    TMap<FGuid,UNeonLargeMapUserWidget_Coordinate> CoordinateItemCache; //玩家标记点UI缓存

    TMap<FGuid,UNeonMapDeathContainerWidget> DroppedItemCache; //玩家死亡掉落箱UI缓存

    ANeonLargeMap LargeMap;

    UNeonCommonMouseCursor CursorInGameWidget = nullptr;

     //大地图折叠情况下完成的任务
    TArray<FGuid> FinishedPOITaskGuidCache;

    //大地图折叠情况下，还没有创建出相应UI并已经完成的任务
    TArray<FGuid> UnItemFinishedTaskGuidCache;

    //大地图折叠情况下，玩家标记点数据缓存
    TArray<FNeonPlayerMapMarkerData> PlayerMarkerDatas;

    //大地图折叠情况下，玩家死亡掉落箱数据缓存
    TArray<FNeonMapDroppedData> PlayerDeathDroppedDatas;

    bool bInitItemPos = false; //是否初始化过相关事件更新的Item位置，不在Tick里更新位置

    FNeonLargeMapTick OnPostTickFired;

    UFUNCTION(BlueprintOverride)
    void OnCreated()
    {
        LargeMapWidget = Cast<UNeonLargeMapWidget_Details>(UMGWidget);
        RegisterUIInputActionByTag(GameplayTags::UI_Action_Delete);
        RegisterUIInputActionByTag(GameplayTags::UI_Action_Escape);
    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        OnMapItemHoveredEvent.AddUFunction(this,n"HandleMapItemHovered");
        OnMapItemUnHoveredEvent.AddUFunction(this,n"HandleMapItemUnHovered");

        //使用Software Cursor
        Neon::SetUseSoftwareCursorWidgets(UMGWidget,true);

        PlaySound(true);
        RegisterEvent();
        // Handle widget activation
        UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"Large Map Script Activated");

        bInitItemPos = true; //每次打开UI时初始化玩家标记点位置

        //播放UI隐藏情况下完成的任务的动画(可能存在UI在大地图上未创建出来而任务已经完成的情况，此时UI不会变更任务完成状态)
        for(auto TaskGuid : FinishedPOITaskGuidCache)
        {
            if(MainTaskItemCache.Contains(TaskGuid))
            {
                UE_LOG(n"LogNeonMap",ELogVerbosity::Log," LargeMap PlayTaskFinishedAnim." + "TaskID: " + TaskGuid.ToString());
                MainTaskItemCache[TaskGuid].PlayCompleteAnim();
                UnItemFinishedTaskGuidCache.Remove(TaskGuid); //已经有UI并且任务完成，移除出Cache
            } 
            else if(BranchTaskItemCache.Contains(TaskGuid))
            {
                UE_LOG(n"LogNeonMap",ELogVerbosity::Log," LargeMap PlayTaskFinishedAnim." + "TaskID: " + TaskGuid.ToString());
                BranchTaskItemCache[TaskGuid].PlayCompleteAnim();
                UnItemFinishedTaskGuidCache.Remove(TaskGuid); //已经有UI并且任务完成，移除出Cache
            }
        }
        FinishedPOITaskGuidCache.Empty();

        //判断没有完成动画的任务
        for(auto& Item : MainTaskItemCache)
        {
            auto TaskGuid = Item.GetKey();
            auto& ItemValue = Item.GetValue();
            if (ItemValue.GetTaskFinished())
            {
                if(!ItemValue.GetCompleteAnimFinished())
                {
                    ItemValue.PlayCompleteAnim();
                }
                continue;
            }

            //不可做的主线任务
            auto TaskData = UTaskDataProvider::Get().GetTaskData(TaskGuid);
            if (TaskData.RuntimeTaskType == TaskStateTreeType::ETaskType::MainLine && TaskData.TaskState == TaskStateTreeType::ETaskState::Init)
            {
                if (!ItemValue.bLockAnimPlayed)
                {
                    ItemValue.PlayAnimLock();
                }
                continue;
            }

            if(ItemValue.bStartAnimStarted && !ItemValue.bStartAnimFinished)
            {
                ItemValue.PlayStartAnim();
            }
        }

        for(auto& Item : BranchTaskItemCache)
        {
            auto& ItemValue = Item.GetValue();
            if(ItemValue.GetTaskFinished() && !ItemValue.GetCompleteAnimFinished())
            {
                ItemValue.PlayCompleteAnim();
            }
        }
        CheckPlayScanedAni();
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        OnMapItemHoveredEvent.Unbind(this,n"HandleMapItemHovered");

        Neon::SetUseSoftwareCursorWidgets(UMGWidget,false);
        PlaySound(false);
        UnRegisterEvent();
        bInitItemPos = false;
        UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"Large Map Script Deactivated");
    }

    void RegisterEvent()
    {
        GetOrCreateTickContainer().RegisterTick(_TickTag, 0, FOnCommonTickFired(this, n"WidgetTick"));
    }

    void UnRegisterEvent()
    {
        GetTickContainer().UnRegisterTick(_TickTag);
    }

    UFUNCTION()
    void WidgetTick(float32 RealDeltaSecSinceLastCall)
    {
        UpdateLargeMapUI();
        OnPostTickFired.Broadcast();
    }

    UFUNCTION(BlueprintOverride)
    private void OnReceiveInputActionWithTag(FGameplayTag InputTag)
    {   
        if(InputTag == GameplayTags::UI_Action_Delete)
        {
            HandleMapDeleteDown();
        }

        else if(InputTag == GameplayTags::UI_Action_Escape)
        {
            HandleEscapeDown();
        }
    }

    UFUNCTION(BlueprintOverride)
    FEventReply OnMouseBtnDown(FGeometry InGeometry, FPointerEvent InMouseEvent)
    {
        if(InMouseEvent.GetEffectingButton() == EKeys::MiddleMouseButton)
        {
            //标记点
            return HandleMapMiddleClick(InGeometry, InMouseEvent);
        }
        return FEventReply::Unhandled();
    }

    UFUNCTION(BlueprintOverride)
    FEventReply OnMouseBtnDoubleClick(FGeometry InGeometry, FPointerEvent InMouseEvent)
    {
        if(InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
        {
            //强制捕获鼠标左键双击事件，临时处理双击会开火的问题
            return FEventReply::Handled();
        }
        return FEventReply::Unhandled();
    }

    //获取地图子系统
    UNeonMapSubsystem GetMapSubsystem()
    {
        if(MapSubsystem != nullptr) return MapSubsystem;

        UNeonMapSubsystem Subsystem = UNeonMapSubsystem::Get();
        if(Subsystem != nullptr)
        {
            MapSubsystem = Subsystem;
            return MapSubsystem;
        }
        return nullptr;
    }

    UFUNCTION()
    void OnHighlightPOIEvent()
    {
        if (IsShow())
        {
            CheckPlayScanedAni();
        }
    }

    //播放雷达扫描动效
    void CheckPlayScanedAni()
    {
        if (LargeMap == nullptr || LargeMap.MapComponent == nullptr) return;

        auto ScanedInfos = LargeMap.MapComponent.ScanedInfoCache;

        if (ScanedInfos.IsEmpty()) return;

        for(auto Info : ScanedInfos)
        {
            auto ScanWidget = Cast<UNeonLargeMapUserWidgetScanAnimation>(NewObject(this, LargeMapWidget.ScanAnimationClass));
            if (ScanWidget != nullptr)
            {
                LargeMapWidget.Canvas_ScanAnim.AddChild(ScanWidget);
                ScanWidget.Info = Info;
                ScanWidget.MapDetailsWnd = this;
                ScanWidget.LargeMap = LargeMap;
                UCanvasPanelSlot ScanWidgetSlot = WidgetLayout::SlotAsCanvasSlot(ScanWidget);
                ScanWidgetSlot.SetAnchors(FAnchors(0.5f, 0.5f, 0.5f, 0.5f));
                ScanWidgetSlot.SetAlignment(FVector2D(0.5f, 0.5f));
                ScanWidget.PlayScanningAnim();
            }
        }
    }

    void PlaySound(bool bShow)
    {
        if(bShow)
        {
            if(LargeMapWidget.MapOpenAudio != nullptr)
            {
                AkGameplay::PostEvent(LargeMapWidget.MapOpenAudio,nullptr,0);
            }
        }
        else
        {
            if(LargeMapWidget.MapCloseAudio != nullptr)
            {
                AkGameplay::PostEvent(LargeMapWidget.MapCloseAudio,nullptr,0);
            }
        }
    }

    //地图相关子UI的悬停回调
    UFUNCTION()
    void HandleMapItemHovered(TObjectPtr<UUserWidget> ItemWidget)
    {
        UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"Large Map OnMapItemHoveredEvent. HoveredWidget: " + ItemWidget.Get().GetName());

        if(CursorInGameWidget == nullptr)
        {
            UUserWidget CursorWidget = Neon::GetSoftwareCursorWidget(UMGWidget,EMouseCursor::Default);
            if(CursorWidget != nullptr)
            {
                CursorInGameWidget = Cast<UNeonCommonMouseCursor>(CursorWidget);
                if(CursorInGameWidget != nullptr)
                {
                    UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"Large Map Get Default Cursor Widget");
                    CursorInGameWidget.PlaySelectedAnim();
                }
            }
        }
        else
        {
            CursorInGameWidget.PlaySelectedAnim();
        }

    }

    UFUNCTION()
    void HandleMapItemUnHovered(TObjectPtr<UUserWidget> ItemWidget)
    {
        UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"Large Map OnMapItemUnHoveredEvent. UnHoveredWidget: " + ItemWidget.Get().GetName());

        if(CursorInGameWidget == nullptr)
        {
            UUserWidget CursorWidget = Neon::GetSoftwareCursorWidget(UMGWidget,EMouseCursor::Default);
            if(CursorWidget != nullptr)
            {
                CursorInGameWidget = Cast<UNeonCommonMouseCursor>(CursorWidget);
                if(CursorInGameWidget != nullptr)
                {
                    UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"Large Map Get Default Cursor Widget");
                    CursorInGameWidget.PlayUnselectedAnim();
                }
            }
        }
        else
        {
            CursorInGameWidget.PlayUnselectedAnim();
        }
    }

    UFUNCTION()
    void UpdateLargeMapUI()
    {
        if(LargeMap != nullptr && LargeMap.MapComponent != nullptr)
        {
            UpdatePOIPosition();

            if(bInitItemPos)
            {
                UpdatePlayerMarkers();
                UpdatePlayerDeathDroppedItem();
                bInitItemPos = false;
            }
        }
        else
        {
            TArray<AActor> LargeMapActors;
            Gameplay::GetAllActorsOfClass(ANeonLargeMap,LargeMapActors);
            if(LargeMapActors.Num() > 0)
            {
                LargeMap = Cast<ANeonLargeMap>(LargeMapActors[0]);

                //首次打开UI时获取已经完成的任务数据
                if(LargeMap != nullptr && LargeMap.MapComponent != nullptr)
                {
                    UnItemFinishedTaskGuidCache = LargeMap.MapComponent.FinishedTaskGuidCache;

                    //获取玩家标记点数据
                    PlayerMarkerDatas = LargeMap.MapComponent.PlayerMarkerDatas;
                    LargeMap.MapComponent.OnMarkerDataChanged.AddUFunction(this, n"OnMarkerDataChangedEvent");

                    //获取玩家死亡掉落箱数据
                    PlayerDeathDroppedDatas = LargeMap.MapComponent.PlayerDeathDroppedDatas;
                    LargeMap.MapComponent.OnPlayerDeathDropped.AddUFunction(this, n"OnPlayerDeathDropEvent");

                    //获取雷达点亮poi事件
                    LargeMap.MapComponent.OnHighlightPOI.AddUFunction(this, n"OnHighlightPOIEvent");
                }

                UGameplayMessageSubsystem GPMSubSystem = UGameplayMessageSubsystem::Get();
                if(IsValid(GPMSubSystem))
                {
                    GPMSubSystem.RegisterListener(GameplayTags::Event_UI_OnViewPortResize,this,n"OnViewportResize",FOnViewportResizedParam());
                    GPMSubSystem.RegisterListener(GameplayTags::Event_Map_TaskFinished,this,n"OnTaskFinished",FTaskMessageStruct());
                    GPMSubSystem.RegisterListener(GameplayTags::Event_Map_TaskAccepted,this,n"OnTaskAcceped",FTaskMessageStruct());
                }

            }
            CheckPlayScanedAni();
        }
    }


    UFUNCTION()
    void OnViewportResize(FGameplayTag Tag,FOnViewportResizedParam Params)
    {
        //处理分辨率变化时的UI调整
        UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"Large Map OnViewportResize");

        UpdatePlayerMarkers();
        UpdatePlayerDeathDroppedItem();

    }

    UFUNCTION()
    void UpdatePOIPosition()
    {
        auto Datas = LargeMap.POILocation2D;
        for(auto Data : Datas)
        {
            FGuid TaskGuid = Data.GetKey();
            FVector2D Position = Data.GetValue();

            auto TaskType  = GetMapSubsystem().GetPOITypeByGuid(TaskGuid);

            auto TaskData = UTaskDataProvider::Get().GetTaskData(TaskGuid);
            //判断当前POI是否被扫描到
            ENeonMapSubjectState TaskState = LargeMap.MapComponent.GetTaskSubjectStateByGuid(TaskGuid);
            if(!IsMainTask(TaskType) && TaskState == ENeonMapSubjectState::Hidden)
            {
                continue;
            }

            if(IsMainTask(TaskType) && TaskData.TaskState == TaskStateTreeType::ETaskState::Init && TaskState == ENeonMapSubjectState::Hidden)
            {
                continue;
            }

            //更新POI的2D位置或创建POI的对应UI
            if(IsMainTask(TaskType)) //当前撤离点与主线图标相同
            {   
                if(MainTaskItemCache.Num() > 0 && MainTaskItemCache.Contains(TaskGuid))
                {
                    MainTaskItemCache[TaskGuid].SetRenderTranslation(Position);
                }
                else
                {
                    UNeonLargeMapUserWidget__MainTask MainTaskItem = Cast<UNeonLargeMapUserWidget__MainTask>(NewObject(this, LargeMapWidget.MainTaskItemClass));
                    LargeMapWidget.Canvas_Task.AddChild(MainTaskItem);
                    UCanvasPanelSlot MainTaskItemSlot = WidgetLayout::SlotAsCanvasSlot(MainTaskItem);
                    MainTaskItemSlot.SetAnchors(FAnchors(0.5f,0.5f,0.5f,0.5f));
                    MainTaskItemSlot.SetSize(FVector2D(80.f, 80.f));
                    MainTaskItemSlot.SetAlignment(FVector2D(0.5f, 0.5f));
                    MainTaskItem.SetRenderTranslation(Position);
                    MainTaskItem.SetTaskGuid(TaskGuid);
                    MainTaskItem.SetLargeMapDetailsWnd(this);
                    MainTaskItemCache.Add(TaskGuid,MainTaskItem);

                    bool bHasPlayCompleteAnim = false;
                    TArray<FGuid> Cache;
                    for(auto& UnItemTaskGuid : UnItemFinishedTaskGuidCache)
                    {
                        if(UnItemTaskGuid == TaskGuid)
                        {   
                            //如果任务完成动画没有播放完毕，那么重新播放动画
                            if(!MainTaskItem.GetCompleteAnimFinished())
                            {
                                UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"LargeMap PlayTaskFinishedAnim. MainTask UI Created" + "TaskGuid: " + UnItemTaskGuid.ToString());
                                MainTaskItem.PlayCompleteAnim();
                                bHasPlayCompleteAnim = true;
                                Cache.Add(UnItemTaskGuid);
                                break;
                            }
                        }
                    }

                    for(auto& UnItem : Cache)
                    {
                        UnItemFinishedTaskGuidCache.Remove(UnItem);
                    }

                    if(TaskData.TaskState == TaskStateTreeType::ETaskState::Init)
                    {
                        if (!MainTaskItem.bLockAnimPlayed)
                        {
                            MainTaskItem.PlayAnimLock();
                        }
                    }else if(!bHasPlayCompleteAnim)
                    {
                        //播放任务图标出现的动画
                        MainTaskItem.PlayStartAnim();
                    }
                }
            }
            else if(TaskType == ENeonMapPOIType::BranchTask || TaskType == ENeonMapPOIType::Threat || TaskType == ENeonMapPOIType::Special) //当前支线/威胁/特殊点 的图标一样
            {
                if(BranchTaskItemCache.Num() > 0 && BranchTaskItemCache.Contains(TaskGuid))
                {
                    BranchTaskItemCache[TaskGuid].SetRenderTranslation(Position);
                }
                else
                {
                    auto TaskClass = GetBranchTaskWidgetClass(TaskGuid);

                    UNeonLargeMapUserWidget__BranchTask BranchTaskItem = Cast<UNeonLargeMapUserWidget__BranchTask>(NewObject(this,TaskClass));
                    LargeMapWidget.Canvas_Task.AddChild(BranchTaskItem);
                    UCanvasPanelSlot BranchTaskItemSlot = WidgetLayout::SlotAsCanvasSlot(BranchTaskItem);
                    BranchTaskItemSlot.SetAnchors(FAnchors(0.5f,0.5f,0.5f,0.5f));
                    BranchTaskItemSlot.SetSize(FVector2D(80.f, 80.f));
                    BranchTaskItemSlot.SetAlignment(FVector2D(0.5f, 0.5f));
                    BranchTaskItem.SetRenderTranslation(Position);
                    BranchTaskItem.SetTaskGuid(TaskGuid);
                    BranchTaskItem.SetLargeMapDetailsWnd(this);
                    BranchTaskItemCache.Add(TaskGuid,BranchTaskItem);

                    TArray<FGuid> Cache;;
                    for(auto& UnItemTaskGuid : UnItemFinishedTaskGuidCache)
                    {
                        if(UnItemTaskGuid == TaskGuid)
                        {
                            BranchTaskItem.PlayCompleteAnim();
                            UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"Large Map BranchTask UI Created, Play Complete Anim" + "TaskID: " + UnItemTaskGuid.ToString());
                            Cache.Add(UnItemTaskGuid);
                            break;
                        }
                    }

                    for(auto& UnItem : Cache)
                    {
                        UnItemFinishedTaskGuidCache.Remove(UnItem);
                    }
                }
            }

        }
    }

    //获取支线任务UMG todo ： 将主线也纳入管理，需要在基类实现相同函数
    TSubclassOf<UNeonLargeMapUserWidget__BranchTask> GetBranchTaskWidgetClass(FGuid TaskGuid)
    {
        UNeonMapSubsystem Subsystem = UNeonMapSubsystem::Get();
        if(Subsystem == nullptr) return nullptr;

        auto TaskType = Subsystem.GetPOITypeByGuid(TaskGuid);
        switch(TaskType)
        {
            case ENeonMapPOIType::BranchTask:
                return LargeMapWidget.BranchTaskItemClass;
            case ENeonMapPOIType::Threat:
                return LargeMapWidget.HiveTaskItemClass;
            case ENeonMapPOIType::Special:
                return LargeMapWidget.RadarBeaconTaskItemClass;
            default:
                break;
        }
        return nullptr;
    }

    //是否为主线/撤离任务
    bool IsMainTask(ENeonMapPOIType POIType)
    {
        switch(POIType)
        {
            case ENeonMapPOIType::MainTask:
                return true;
            case ENeonMapPOIType::Evacuation:
                return true;
            default:
                return false;
        }
    }



//#region Region 玩家地图标记点相关
    //更新玩家标记点UI
    UFUNCTION()
    void UpdatePlayerMarkers()
    {
        RemoveUnvalidCoordinateItems();

        if(PlayerMarkerDatas.Num() <= 0)
        {
            return;
        }

        for(auto& MarkerData : PlayerMarkerDatas)
        {
            FGuid MarkerGuid = MarkerData.MarkerGuid;
            double WorldToPixelScale;
            FVector2D Position = NeonMap::ProjectWorldToCaptureUI(LargeMap.SceneCapture,MarkerData.WorldLocation,LargeMap.MapScale,LargeMap.MapSize,WorldToPixelScale);
            if(CoordinateItemCache.Num() > 0 && CoordinateItemCache.Contains(MarkerGuid))
            {
                CoordinateItemCache[MarkerGuid].SetRenderTranslation(Position);
            }
            else
            {
                CreateCoordinateItem(MarkerData);
            }

        }
    }

    //移除无效的玩家标记点UI
    void RemoveUnvalidCoordinateItems()
    {
        TArray<FGuid> Cache;
        for(auto& Item : CoordinateItemCache)
        {
            FGuid MarkerGuid = Item.GetKey();
            bool bIsValid = false;
            for(auto& MarkerData : PlayerMarkerDatas)
            {
                if(MarkerData.MarkerGuid == MarkerGuid)
                {
                    bIsValid = true;
                    break;
                }
            }
            if(!bIsValid)
            {
                Cache.Add(MarkerGuid);
            }
        }

        for(auto& UnvalidGuid : Cache)
        {
            if(CoordinateItemCache.Contains(UnvalidGuid))
            {
                auto UnvalidItem = CoordinateItemCache[UnvalidGuid];
                UnvalidItem.PlayOutAnimation();
                UnvalidItem.RemoveFromParent();
                CoordinateItemCache.Remove(UnvalidGuid);
            }
        }
    }

    //创建玩家标记点UI
    void CreateCoordinateItem(FNeonPlayerMapMarkerData MarkerData)
    {
        FGuid MarkerGuid = MarkerData.MarkerGuid;

        double WorldToPixelScale;
        FVector2D Position = NeonMap::ProjectWorldToCaptureUI(LargeMap.SceneCapture,MarkerData.WorldLocation,LargeMap.MapScale,LargeMap.MapSize,WorldToPixelScale);
        UNeonLargeMapUserWidget_Coordinate CoordinateItem = Cast<UNeonLargeMapUserWidget_Coordinate>(NewObject(this, LargeMapWidget.CoordinateItemClass));
        LargeMapWidget.Canvas_Coordinate.AddChild(CoordinateItem);
        UCanvasPanelSlot CoordinateItemSlot = WidgetLayout::SlotAsCanvasSlot(CoordinateItem);
        CoordinateItemSlot.SetAnchors(FAnchors(0.5f,0.5f,0.5f,0.5f));
        CoordinateItemSlot.SetAlignment(FVector2D(0.5f, 0.5f));
        CoordinateItem.SetRenderTranslation(Position);
        CoordinateItem.SetBorderColor(MarkerData.MarkerColor);
        CoordinateItem.PlayStartAnimation();
        CoordinateItemCache.Add(MarkerGuid,CoordinateItem);
    }

//#endregion Region 玩家地图标记点相关

//#region Region 玩家死亡掉落箱相关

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
            double WorldToPixelScale;
            FVector2D Position = NeonMap::ProjectWorldToCaptureUI(LargeMap.SceneCapture,DroppedData.DropLocation,LargeMap.MapScale,LargeMap.MapSize,WorldToPixelScale);
            if(DroppedItemCache.Num() > 0 && DroppedItemCache.Contains(DropMarkerId))
            {
                DroppedItemCache[DropMarkerId].SetRenderTranslation(Position);
            }
            else
            {
                CreateDroppedItem(DroppedData);
            }

        }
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


    //创建玩家死亡掉落箱UI
    void CreateDroppedItem(FNeonMapDroppedData DroppedData)
    {
        FGuid MarkerGuid = DroppedData.DropMarkerId;

        double WorldToPixelScale;
        FVector2D Position = NeonMap::ProjectWorldToCaptureUI(LargeMap.SceneCapture,DroppedData.DropLocation,LargeMap.MapScale,LargeMap.MapSize,WorldToPixelScale);
        UNeonMapDeathContainerWidget DroppedItem = Cast<UNeonMapDeathContainerWidget>(NewObject(this, LargeMapWidget.DeathContainerItemClass));
        LargeMapWidget.Canvas_Coordinate.AddChild(DroppedItem);
        UCanvasPanelSlot DroppedItemSlot = WidgetLayout::SlotAsCanvasSlot(DroppedItem);
        DroppedItemSlot.SetAnchors(FAnchors(0.5f,0.5f,0.5f,0.5f));
        DroppedItemSlot.SetAlignment(FVector2D(0.5f, 0.5f));
        DroppedItem.SetRenderTranslation(Position);
        DroppedItem.SetGlobalScale(false);
        DroppedItemCache.Add(MarkerGuid,DroppedItem);
    }

//endregion Region 玩家死亡掉落箱相关


    UFUNCTION()
    void OnTaskAcceped(FGameplayTag GameTag, FTaskMessageStruct Msg)
    {
        FGuid TaskGuid = Msg.TaskActorId;
        if(MainTaskItemCache.Contains(TaskGuid))
        {
            auto TaskData = UTaskDataProvider::Get().GetTaskData(TaskGuid);
            if (TaskData.RuntimeTaskType == TaskStateTreeType::ETaskType::MainLine)
            {
                MainTaskItemCache[TaskGuid].PlayStartAnim();
            }
        }
    }

    UFUNCTION()
    void OnTaskFinished(FGameplayTag GameTag, FTaskMessageStruct Msg)
    {
        FGuid TaskGuid = Msg.TaskActorId;
        if(!this.IsShow())
        {
            FinishedPOITaskGuidCache.Add(TaskGuid);
            UnItemFinishedTaskGuidCache.Add(TaskGuid);
            UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"Large Map is not Active, Ignore OnTaskFinished");
            return;
        }

        if(MainTaskItemCache.Contains(TaskGuid))
        {
            UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"Large Map PlayTaskFinishedAnim TaskGuid: " + TaskGuid.ToString());
            MainTaskItemCache[TaskGuid].PlayCompleteAnim();
        }
        else if(BranchTaskItemCache.Contains(TaskGuid))
        {
            UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"Large Map PlayTaskFinishedAnim TaskGuid: " + TaskGuid.ToString());
            BranchTaskItemCache[TaskGuid].PlayCompleteAnim();
        }
    }

    void SpecialTaskItem(FGuid TaskGuid,FVector2D Position,bool bHive)
    {
        if(BranchTaskItemCache.Num() > 0 && BranchTaskItemCache.Contains(TaskGuid))
        {
            BranchTaskItemCache[TaskGuid].SetRenderTranslation(Position);
        }
        else
        {
            UNeonLargeMapUserWidget__BranchTask BranchTaskItem;
            if(bHive)
            {
                BranchTaskItem = Cast<UNeonLargeMapUserWidget__BranchTask>(NewObject(this, LargeMapWidget.HiveTaskItemClass));
            }
            else
            {
                BranchTaskItem = Cast<UNeonLargeMapUserWidget__BranchTask>(NewObject(this, LargeMapWidget.RadarBeaconTaskItemClass));
            }
            auto TaskData = UTaskDataProvider::Get().GetTaskData(TaskGuid);
            LargeMapWidget.Canvas_Task.AddChild(BranchTaskItem);
            UCanvasPanelSlot BranchTaskItemSlot = WidgetLayout::SlotAsCanvasSlot(BranchTaskItem);
            BranchTaskItemSlot.SetAnchors(FAnchors(0.5f,0.5f,0.5f,0.5f));
            BranchTaskItemSlot.SetSize(FVector2D(80.f, 80.f));
            BranchTaskItemSlot.SetAlignment(FVector2D(0.5f, 0.5f));
            BranchTaskItem.SetRenderTranslation(Position);
            BranchTaskItem.SetTaskGuid(TaskGuid);
            BranchTaskItem.SetLargeMapDetailsWnd(this);
            BranchTaskItemCache.Add(TaskGuid,BranchTaskItem);
            UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"Large Map BranchTask UI Created, TaskData: " + TaskData.TaskId + " TaskName: " + TaskData.TaskConfig.Name);

            TArray<FGuid> Cache;
            for(auto& UnItemTaskGuid : UnItemFinishedTaskGuidCache)
            {
                if(UnItemTaskGuid == TaskGuid)
                {
                    BranchTaskItem.PlayCompleteAnim();
                    Cache.Add(UnItemTaskGuid);
                    UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"Large Map BranchTask UI Created, Play Complete Anim" + "TaskID: " + UnItemTaskGuid.ToString());
                    break;
                }
            }

            for(auto& UnItem : Cache)
            {
                UnItemFinishedTaskGuidCache.Remove(UnItem);
            }
        }
    }

    UFUNCTION()
    void OnMarkerDataChangedEvent(TArray<FNeonPlayerMapMarkerData> NewMarkerDatas)
    {
        //更新玩家标记点UI
        if(!this.IsShow())
        {
            PlayerMarkerDatas = NewMarkerDatas;
            UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"Large Map is not Active, Ignore OnMarkerDataChangedEvent");
            return;
        }

        PlayerMarkerDatas = NewMarkerDatas;
        UpdatePlayerMarkers();

    }

    //玩家死亡掉落箱显示
    UFUNCTION()
    void OnPlayerDeathDropEvent(TArray<FNeonMapDroppedData> NewDroppedDatas)
    {
        if(!this.IsShow())
        {
            PlayerDeathDroppedDatas = NewDroppedDatas;
            UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"Large Map is not Active, Ignore OnPlayerDeathDropEvent");
            return;
        }

        PlayerDeathDroppedDatas = NewDroppedDatas;
        UpdatePlayerDeathDroppedItem();
    }



    FEventReply HandleMapMiddleClick(FGeometry MyGeometry, FPointerEvent MouseEvent)
    {
        FVector2D LocalPos = MyGeometry.AbsoluteToLocal(MouseEvent.GetScreenSpacePosition());
        FVector WorldLocation;
        NeonMap::ProjectCaptureUIToWorld(LargeMap.SceneCapture,LocalPos,MyGeometry.GetLocalSize(),LargeMap.MapScale,LargeMap.MapSize,WorldLocation);

        UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"Large Map Right Click Position: " + LocalPos.ToString() + " WorldPosition: " + WorldLocation.ToString());

        FNeonPlayerMapMarkerData NewMarkerData;
        NewMarkerData.MarkerGuid = FGuid::NewGuid();
        NewMarkerData.WorldLocation = WorldLocation;

        if(LargeMap != nullptr)
        {
            LargeMap.AddPlayerMarker(NewMarkerData);
        }

        return FEventReply::Handled();
    }


    private void HandleMapDeleteDown()
    {
        //清除自己的标记
        if(LargeMap != nullptr)
        {
            LargeMap.ClearPlayerMarkers();
        }
    }

    private void HandleEscapeDown()
    {
        //关闭大地图
        if(LargeMap != nullptr)
        {
            if(LargeMap.MapSubjectComp.IsValid())
            {
                LargeMap.MapSubjectComp.Get().CloseLargeMap();
            }
            else
            {
                if(LargeMap.FindMapSubjectComp())
                {
                    LargeMap.MapSubjectComp.Get().CloseLargeMap();
                }
            }
        }
    }


 }