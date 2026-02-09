

UCLASS()
class UPickContain : UWndBase
{
    private ULoopScrollGrid LoopScrollGrid;
    private UCommonTextBlock Txt_Title;
    private USizeBox SizeList;
    private UImage ImgBgLeft;

    int32 SelectIndex = -1;

    TArray<UBackpackItemEntry> ItemList;
    TArray<FBagItemShowTimeData> ShowTimeList;
    TArray<FGameplayMessageListenerHandle> HandleList;

    TWeakObjectPtr<ANeonBoxContain> BoxContain = nullptr;

    int64 LoadingLastTime = -1;

    private const FName _TickDrag = n"_TickDrag";
    bool bIsInPickContainZone = false;

    ANeonBoxContain GetCurBoxContain()
    {
        return BoxContain.Get();
    }

    UFUNCTION(BlueprintOverride)
    void OnCreated()
    {
        LoopScrollGrid = Cast<ULoopScrollGrid>(UMGWidget.FindChildWidget(n"LoopScrollGrid"));
        Txt_Title = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"Txt_Title"));
        SizeList = Cast<USizeBox>(UMGWidget.FindChildWidget(n"SizeList"));
        ImgBgLeft = Cast<UImage>(UMGWidget.FindChildWidget(n"ImgBgLeft"));
    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        LoopScrollGrid.OnRefreshItem.AddUFunction(this, FName("UpdatePickItem"));
        LoopScrollGrid.bDelayLoad = false;
        LoopScrollGrid.OnReleaseItem.AddUFunction(this, FName("ReleasePickItem"));
        RemoveEventFuc();
        FGameplayMessageListenerHandle Handle1 = UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::ItemTag_BoxContain_Change,this,n"BoxContainChange",FBoxContainChangeMessage());
        HandleList.Add(Handle1);

        UPickContainWndData ThisWndData = Cast<UPickContainWndData>(WndData);
        if(IsValid(ThisWndData))
        {
            SetData(ThisWndData.SpawnItemIDList, ThisWndData.BoxContain, ThisWndData.IsFirst);
        }

        auto TickMgr = GetOrCreateTickContainer();
        TickMgr.UnRegisterTick(_TickDrag);
        TickMgr.RegisterTick(_TickDrag, 0, FOnCommonTickFired(this, n"_UpdateItemPosition"));
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        LoopScrollGrid.SetItemCount(0);
        LoopScrollGrid.OnRefreshItem.Unbind(this, FName("UpdatePickItem"));
        RemoveEventFuc();

        ANeonBoxContain_as CurBoxContain = Cast<ANeonBoxContain_as>(GetCurBoxContain());
        ALyraCharacter Character = TaskUtil::GetLyraCharacter();
        if (nullptr != CurBoxContain && nullptr != Character)
        {   
            CurBoxContain.CancelBoxContainInteractingAbility(Character);
            int64 CurTime = TaskUtil::GetServerMillTime();
            CurBoxContain.SetIsCloseNotOpenover(LoadingLastTime > CurTime);
            LoadingLastTime = -1;
        }
        UPickContainWndData ThisWndData = Cast<UPickContainWndData>(WndData);
        ThisWndData.BoxContain = nullptr;
        ThisWndData.IsFirst = false;
        ThisWndData.SpawnItemIDList.Empty();
        LoopScrollGrid.ReleaseAllItems();
        LoopScrollGrid.OnReleaseItem.Unbind(this, FName("ReleasePickItem"));
    }


    void RemoveEventFuc()
    {
        UGameplayMessageSubsystem GPMSubSystem = UGameplayMessageSubsystem::Get();
        if(IsValid(GPMSubSystem))
        {
            for(auto KeyValue : HandleList)
            {
                UGameplayMessageSubsystem::Get().UnregisterListener(KeyValue);
            }
        }
        HandleList.Empty();
    }

    UFUNCTION()
    void BoxContainChange(FGameplayTag GameTag,FBoxContainChangeMessage Message)
    {
        if(BoxContain.IsValid() && BoxContain.Get() != Message.BoxContain)
        {
            return;
        }
        BoxContain = Message.BoxContain;
        if(Message.IsFirst)
        {
            SetData(BoxContain.Get().GetSpawnItemIDList(TaskUtil::GetLyraCharacter()), BoxContain, true);
        }
        else
        {
            Refresh(BoxContain.Get().GetSpawnItemIDList(TaskUtil::GetLyraCharacter()));
        }
        
    }

    void SetData(TArray<FBoxSpawnItemData> SpawnItemIDList,ANeonBoxContain M_BoxContain, bool IsFirst = false)
    {
        BoxContain = M_BoxContain;
        int64 ShowTime = TaskUtil::GetServerMillTime();
        ItemList.Empty();
        if(IsFirst)
        {
            ShowTimeList.Empty();
        }
        
        int64 LastDelayTime = 0;
        for(auto KeyValue:SpawnItemIDList)
        {
            UBackpackItemEntry ItemEntry = NewObject(this,UBackpackItemEntry);
            ItemEntry.SetItemID(KeyValue.ItemID);
            ItemEntry.SetItemNum(KeyValue.ItemNum);
            ItemList.Add(ItemEntry);
            if(!IsFirst) continue;
            float delayTime = 0.f;
            if(KeyValue.ItemNum > 0)
            {
                delayTime = GetDelayTime(ItemEntry);
            }
            ShowTime += LastDelayTime;
            LastDelayTime = int64(delayTime * 1000);
            ShowTimeList.Add(FBagItemShowTimeData(ShowTime, LastDelayTime));
            LoadingLastTime = ShowTime + LastDelayTime;
        }

        // if(IsFirst)
        // {
        //     SetSizeList(SpawnItemIDList.Num());
        // }
        LoopScrollGrid.SetItemCount(ItemList.Num()); 

        FBoxContainData BoxContainData = FBoxContainData();
        bool bHasGet = Neon::GetFBoxContainDataByID( BoxContain.Get().GetID(), BoxContainData);
        Txt_Title.SetText(BoxContainData.Name);

        ANeonBoxContain_as CurBoxContain = Cast<ANeonBoxContain_as>(GetCurBoxContain());
        ALyraCharacter Character = TaskUtil::GetLyraCharacter();
        if (nullptr != CurBoxContain && nullptr != Character)
        {   
            CurBoxContain.ActiveBoxContainInteractingAbility(Character);
        }
        
    }


    void SetSizeList(int32 Num)
    {
        if(Num <= 8)
        {
            SizeList.SetHeightOverride(SizeList.MinDesiredHeight);
        }
        else if(Num <= 20)
        {   
            float Wnum = Math::RoundToFloat(SizeList.WidthOverride /(LoopScrollGrid.ItemSize.X + LoopScrollGrid.Padding.X));
            float SizeY = LoopScrollGrid.ItemSize.Y;
            float PaddY = LoopScrollGrid.Padding.Y;
            float hight = SizeY + (SizeY + PaddY) * Math::CeilToInt(Num / Wnum) - PaddY;
            SizeList.SetHeightOverride(hight);
        }
        else
        {
            SizeList.SetHeightOverride(SizeList.MaxDesiredHeight);
        }
       
    }

    void Refresh(TArray<FBoxSpawnItemData> SpawnItemIDList)
    {
        ItemList.Empty();
        for(auto KeyValue:SpawnItemIDList)
        {
            UBackpackItemEntry ItemEntry = NewObject(this,UBackpackItemEntry);
            ItemEntry.SetItemID(KeyValue.ItemID);
            ItemEntry.SetItemNum(KeyValue.ItemNum);
            ItemList.Add(ItemEntry);
        }
        LoopScrollGrid.RefreshAllItems();
    }


    UFUNCTION()
    void UpdatePickItem(UWidget Item, int32 Index)
    {
        UBackpackComponent BackpackComponent = BagUtil::GetBackpackComponent(BagUtil::GetLyraPlayerState());
        if(nullptr == BackpackComponent)  return;
        UBagItem BagItem = Cast<UBagItem>(Item);
        if(nullptr == BagItem) return;
        if(Index < ItemList.Num())
        {
            int64 initDelayTime = 200;//int64(BagItem.GetAnimInactiveTime() * 1000);
            UBackpackItemEntry ItemEntry = ItemList[Index];
            if(ItemEntry.GetEntryStackCount() > 0)
            {
                if(ShowTimeList.IsValidIndex(Index))
                {
                    BagItem.SetData(ItemEntry, Index, SelectIndex,EItemFromtype::TYPE_PICK, ShowTimeList[Index].ShowTime + initDelayTime, ShowTimeList[Index].delayTime);
                }
                else
                {
                    BagItem.SetData(ItemEntry, Index, SelectIndex,EItemFromtype::TYPE_PICK, 0, 0.f);
                }
                
                return;
            }
        }
        BagItem.SetData(nullptr,Index,SelectIndex,EItemFromtype::TYPE_PICK);
    }

    UFUNCTION()
    void ReleasePickItem(UWidget Item, int32 Index)
    {
        UBagItem BagItem = Cast<UBagItem>(Item);
        if(nullptr == BagItem) return;
        BagItem.OnCustomRelease();
    }   


    float GetDelayTime(UBackpackItemEntry &ItemEntry)
    {
        float DelayTime = 1.0;
        FTableCfg_Item ItemConfig = FTableCfg_Item();
        bool HasGet = Neon::GetFItemConfigByItemID( ItemEntry.GetItemID(), ItemConfig);
        if(!HasGet) return DelayTime;
        
        UItemTableMgr TableMgr = UItemTableMgr::Get();
        if(nullptr == TableMgr) return DelayTime;
        FItemQualityLoadingConfig ItemQualityLoadingData;
        bool bHas = TableMgr.GetItemQualityLoadingCfg(ItemQualityLoadingData);  
        if(!bHas)
        {
            return DelayTime;
        }

        if(!ItemQualityLoadingData.ItemQualityLoadingConfig.Contains(ItemConfig.Quality))
        {
            return DelayTime;
        }
        return ItemQualityLoadingData.ItemQualityLoadingConfig[ItemConfig.Quality].LoadingTime;
    }

    // UFUNCTION(BlueprintOverride)
    // void Tick(FGeometry MyGeometry, float InDeltaTime)
    // {
    //     /*
    //     if(BoxContain != nullptr)
    //     {
    //         FVector Position = BoxContain.GetActorLocation();
    //         ACharacter Character = Gameplay::GetPlayerCharacter(0);
    //         if(Character != nullptr)
    //         {
    //             FVector CharacterPosition = Character.GetActorLocation();
    //             float Len = CharacterPosition.Distance(Position)/100;
    //             if(Len > 4)
    //             {
    //                 ViewUtil::Hide("PickContain");
    //             }
    //         }
            
    //     }
    //     */
    // }

    UFUNCTION()
    private void _UpdateItemPosition(float32 DeltaSec)
    {
        //鼠标拖拽不在背包区域
        FVector2D CurPosition = FVector2D::ZeroVector;
        float ScreenScale = WidgetLayout::GetViewportScale();
        auto DragItemWnd = Cast<UBagDragItem>(ViewUtil::GetWndBaseByWndName(GameMainWndName::DragItem));
        if(DragItemWnd !=nullptr)
        {
            CurPosition = ViewUtil::GetPosition(DragItemWnd.ContentPanel) * ScreenScale;
            bIsInPickContainZone = BagUtil::PositionInWidget(ImgBgLeft, CurPosition);
        }
    }

    bool GetIsInPickContainZone()
    {
        //鼠标拖拽不在背包区域
        FVector2D CurPosition = FVector2D::ZeroVector;
        float ScreenScale = WidgetLayout::GetViewportScale();
        auto DragItemWnd = Cast<UBagDragItem>(ViewUtil::GetWndBaseByWndName(GameMainWndName::DragItem));
        if(DragItemWnd !=nullptr)
        {
            CurPosition = ViewUtil::GetPosition(DragItemWnd.ContentPanel) * ScreenScale;
            bIsInPickContainZone = BagUtil::PositionInWidget(ImgBgLeft, CurPosition);
        }
        return bIsInPickContainZone;
    }

    UFUNCTION(BlueprintOverride)
    FEventReply OnMouseMove(FGeometry InGeometry, FPointerEvent InMouseEvent)
    {
        FEventReply BackData;
        
        UBagPanel BagPanelWnd = Cast<UBagPanel>(ViewUtil::GetWndBaseByWndName(GameMainWndName::BagPanel));
        if(BagPanelWnd !=nullptr && BagPanelWnd.DargItemEntry !=nullptr)
        {
            BagPanelWnd.BagItemDargData.MouseInfo = InMouseEvent;
            UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::Event_Bag_BagItemMoveDarg, BagPanelWnd.BagItemDargData);
            BagPanelWnd.SetSwitchDeleteMode();
        }
        
        return BackData;
    }
}