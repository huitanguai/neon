class UMarkTipContain : UWndBase
{
    UUMGMarkTipContain UMGInstance;

    TMap<FString, UUserWidget> MarkItemList;
    TMap<FString, UUserWidget> ItemPool;
    APlayerController PlayerController = nullptr;
    UMarkMgr MarkMgr;

 
    float ScreenScale = 1;
    float ScreenWidth = 1;
    float ScreenHight = 1;

    const int32 AK_INVALID_PLAYING_ID = 0;
    private const FName _TickTag = n"_TickTag";

    UFUNCTION(BlueprintOverride)
    void OnCreated()
    {
        Log("UMarkTipContain OnCreated");
        UMGInstance = Cast<UUMGMarkTipContain>(UMGWidget);
    }
    
    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        Log("UMarkTipContain OnShow");
        PlayerController = Gameplay::GetPlayerController(0);
        MarkMgr = UMarkMgr::Get();
        _ResizeFuc(GameplayTags::Event_UI_OnViewPortResize, FOnViewportResizedParam());

        ULyraUIManagerSubsystem::Get().OnViewportResizedDelegate.AddUFunction(this, n"_OnViewportResized");

        UGameplayMessageSubsystem::Get().RegisterListener(
            GameplayTags::Event_UI_OnViewPortResize,
            this,
            n"_ResizeFuc",
            FOnViewportResizedParam());

        auto TickMgr = GetOrCreateTickContainer();
        TickMgr.UnRegisterTick(_TickTag);
        TickMgr.RegisterTick(_TickTag, 0, FOnCommonTickFired(this, n"Tick"));
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        Log("UMarkTipContain OnHide");
        GetOrCreateTickContainer().UnRegisterTick(_TickTag);
    }

    UFUNCTION()
    void Tick(float32 InDeltaTime)
    {
        if(PlayerController != nullptr && PlayerController.GetControlledPawn() != nullptr)
        {
            _ShowMarkTip();
        }
    }

    UFUNCTION()
    private void _ResizeFuc(FGameplayTag ActualTag, FOnViewportResizedParam InParam)
    {
        ScreenScale = WidgetLayout::GetViewportScale();
        FVector2D ViewportSize = WidgetLayout::GetViewportSize();
        FVector2D RealViewportSize = ViewportSize / ScreenScale;
        ScreenWidth = Math::FloorToFloat(RealViewportSize.X);
        ScreenHight = Math::FloorToFloat(RealViewportSize.Y);
    }

    UFUNCTION()
    private void _OnViewportResized()
    {
        UGameplayMessageSubsystem GPMSubSystem = UGameplayMessageSubsystem::Get();
        if(IsValid(GPMSubSystem))
        {
            GPMSubSystem.BroadcastMessage(GameplayTags::Event_UI_OnViewPortResize, FOnViewportResizedParam());
        }
    }

    private void _ShowMarkTip()
    {
        if(MarkMgr == nullptr) return;
        _ClearCacheMarkTip();
        _CreateMarkTip();
        _UpdateMarkTipPosition();
    }

    /**检查ActorName数据是否合法 */
    private bool _CheckActorNameValid(FString ActorName)
    {
        if(!MarkMgr.RealActorList.Contains(ActorName) && !MarkMgr.EmptyActorList.Contains(ActorName))
            return false;

        if(MarkMgr.RealActorList.Contains(ActorName))
        {
            AActor Actor = MarkMgr.RealActorList[ActorName];
            if(Neon::IsMonster(Actor))
            {
                ANeonAICharacter Monster = Cast<ANeonAICharacter>(Actor);
                bool bActorValid = IsValid(Monster) && Monster.IsAlive();
                return bActorValid;
            }
            else if(MarkMgr.IsPickable(Actor))
            {
                return true;
            }
            else if(MarkMgr.IsBox(Actor))
            {
                return true;
            }
        }

        if(MarkMgr.EmptyActorList.Contains(ActorName))
        {
            bool bLocationValid = MarkMgr.EmptyActorList[ActorName] != FVector::ZeroVector;
            return bLocationValid;
        }

        return false;
    }

    private void _ReverseItemAnim(UUserWidget Widget, UItemMarkBase InItem)
    {
        if(Widget !=nullptr)
        {
            UItemMarkBase Item = Cast<UItemMarkBase>(Widget);
            if(Item !=nullptr) Item.ReverseAnim();
        }

        if(InItem != nullptr)
        {
            InItem.ReverseAnim();
        }
    }

    private void _PlayeItemAnimIn(UUserWidget Widget, UItemMarkBase InItem)
    {
        if(Widget !=nullptr)
        {
            UItemMarkBase Item = Cast<UItemMarkBase>(Widget);
            if(Item !=nullptr) Item.PlayAnimIn();
        }

        if(InItem != nullptr)
        {
            InItem.PlayAnimIn();
        }
    }

    /**清除缓存标记 */
    private void _ClearCacheMarkTip()
    {
        TArray<FString> KeyList;
        MarkItemList.GetKeys(KeyList);
        for(auto Tmp: KeyList)
        {
            if(!_CheckActorNameValid(Tmp))
            {
                // ItemPool.Add(Tmp, MarkItemList[Tmp]);
                ViewUtil::SetActive(MarkItemList[Tmp], false);
                _ReverseItemAnim(MarkItemList[Tmp], nullptr);
                MarkItemList.Remove(Tmp);
            }
        }
    }

    /**创建需要显示的标记 */
    private void _CreateMarkTip()
    {
        _CreateEmptyActorMarkTip();
        _CreateRealActorMarkTip();
    }

    private void _CreateEmptyActorMarkTip()
    {
        TMap<FString, FVector> LocationList = MarkMgr.EmptyActorList;
        if(LocationList.Num() == 0) return;

        for(auto Tmp: LocationList)
        {
            FString Key = Tmp.GetKey();
            FVector Location = Tmp.GetValue();
            if(!MarkItemList.Contains(Key) || MarkItemList[Key] == nullptr)
            {
                if(ItemPool.Contains(Key) && ItemPool[Key] != nullptr)
                {
                    MarkItemList.Add(Key, ItemPool[Key]);
                    ViewUtil::SetActive(MarkItemList[Key], true);
                    _PlayeItemAnimIn(MarkItemList[Key], nullptr);
                    ItemPool.Remove(Key);
                }
                else
                {
                    //TODO浮标实现
                    FPlayerMarkData OwnerMarkData = MarkMgr.GetPlayerMarkDataByActorName(Key);
                    MarkMgr.CreateIndicatorWidget(UMGInstance.IndicatorWidgetClass, OwnerMarkData.PlayerUID, Key, Location);
                    
                    // UUserWidget Widget = WidgetBlueprint::CreateWidget(BpPath, PlayerController);
                    // MarkItemList.Add(Key, Widget);
                    // if(Widget != nullptr)
                    // {
                    //     Container.AddChild(Widget);
                    //     ViewUtil::SetActive(Widget, true);
                    //     UItemMarkBase Item = Cast<UItemMarkBase>(Widget);
                    //     if(Item != nullptr)
                    //     {
                    //         Item.SetOwnerActor(nullptr);
                    //         //设置ItemTip拥有者
                    //         FPlayerMarkData OwnerMarkData = MarkMgr.GetPlayerMarkDataByActorName(Key);
                    //         Item.SetPlayerMarkData(OwnerMarkData);
                    //     }
                    // }
                }
            }
        }
    }

    private void _CreateRealActorMarkTip()
    {
        TMap<FString, AActor> TmpActorList = MarkMgr.RealActorList;
        if(TmpActorList.Num() == 0) return;

        for(auto Tmp: TmpActorList)
        {
            FString Key = Tmp.GetKey();
            AActor V = Tmp.GetValue();
            if(!MarkItemList.Contains(Key) || MarkItemList[Key] == nullptr)
            {
                if(ItemPool.Contains(Key) && ItemPool[Key] != nullptr)
                {
                    bool bActorAlive = false;
                    if(Neon::IsMonster(V))
                    {
                        ANeonAICharacter Monster = Cast<ANeonAICharacter>(V);
                        bActorAlive = IsValid(Monster) && Monster.IsAlive();
                    }
                    else if(MarkMgr.IsPickable(V))
                    {
                        bActorAlive = true;
                    }
                    else if(MarkMgr.IsBox(V))
                    {
                        bActorAlive = true;
                    }
                    
                    //怪物存在且活着
                    if(bActorAlive)
                    {
                        MarkItemList.Add(Key, ItemPool[Key]);
                        ViewUtil::SetActive(MarkItemList[Key], true);
                        _PlayeItemAnimIn(MarkItemList[Key],nullptr);
                    }
                    else //怪物被销毁
                    {
                        ViewUtil::SetActive(ItemPool[Key], false);
                        MarkMgr.RealActorList.Remove(Key);
                    }

                    ItemPool.Remove(Key);
                }
                else
                {
                    if(Neon::IsMonster(V))
                    {
                        ANeonAICharacter Monster = Cast<ANeonAICharacter>(V);
                        bool bIsMonsterAlive = IsValid(Monster) && Monster.IsAlive();
                        if(!bIsMonsterAlive)
                        {
                            MarkMgr.RealActorList.Remove(Key);
                            return;
                        }
                    }
                    //TODO 浮标实现
                    FPlayerMarkData OwnerMarkData = MarkMgr.GetPlayerMarkDataByActorName(Key);
                    EMarkActor HitType = MarkMgr.GetHitActorType(V);
                    MarkMgr.CreateIndicatorWidget(UMGInstance.IndicatorWidgetClass, OwnerMarkData.PlayerUID, Key, V.GetActorLocation(), HitType , V);

                    // UUserWidget Widget = WidgetBlueprint::CreateWidget(BpPath, PlayerController);
                    // MarkItemList.Add(Key, Widget);
                    // if(Widget != nullptr)
                    // {
                    //     Container.AddChild(Widget);
                    //     ViewUtil::SetActive(Widget, true);
                    //     UItemMarkBase Item = Cast<UItemMarkBase>(Widget);
                    //     if(Item != nullptr)
                    //     {
                    //         Item.SetOwnerActor(V);
                    //         FPlayerMarkData MarkData = MarkMgr.GetPlayerMarkDataByActorName(Key);
                    //         Item.SetPlayerMarkData(MarkData);
                    //     }
                    // }
                }
            }
        }
    }
 
    /**更新所有标记的位置 */
    private void _UpdateMarkTipPosition()
    {
        FVector PlayerLoc = PlayerController.GetControlledPawn().GetActorLocation();
        for(auto Tmp : MarkItemList)
        {
            FString K = Tmp.GetKey();
            UItemMarkBase V = Cast<UItemMarkBase>(Tmp.GetValue());
            // V.SetOwningPlayer(PlayerController);
            if(!_CheckActorNameValid(K)) continue;

            //TODO空物体与实物
            FVector ActorLoc = FVector::ZeroVector;
            //TODO 标记物体描述
            if(MarkMgr.EmptyActorList.Contains(K))
            {
                ActorLoc = MarkMgr.EmptyActorList[K];
            }
            else if (MarkMgr.RealActorList.Contains(K))
            {
                AActor Actor = MarkMgr.RealActorList[K];
                if(Actor != nullptr)
                {
                    ActorLoc = Actor.GetActorLocation();
                }
            }

            FVector2D ScreenLoc = FVector2D(0, 0);
            bool bRes = PlayerController.ProjectWorldLocationToScreen(ActorLoc, ScreenLoc, true);
            //更新UI位置
            V.SetPosition(ScreenLoc);
            //更新距离显示
            float Len = PlayerLoc.Distance(ActorLoc) / 100.0f;
            V.SetItemDis(Len);

            //更新点击按钮显示
            FPlayerMarkData OwnerMarkData = MarkMgr.GetPlayerMarkDataByActorName(K);
            bool bShowItemButtonTip = !MarkMgr.CheckIfShoulderShooting() && MarkMgr.CheckCrossHairInItemRange(V) && !OwnerMarkData.bFirstInItemRange;
            bool bChangeAlpha = MarkMgr.CheckIfShoulderShooting() && MarkMgr.CheckCrossHairInItemRange(V);
            V.SetItemTipUI(bShowItemButtonTip, bChangeAlpha);
            
            // bool bCanShow = false;
            // if(ActorLoc == FVector::ZeroVector || ActorPos == FVector::ZeroVector) bCanShow = false;
            // bool bRes = PlayerController.ProjectWorldLocationToScreen(ActorLoc, ScreenLoc, true);
            // if(Cfg.OffsetZ > 0)
            //     ActorLoc = FVector(ActorLoc.X, ActorLoc.Y, ActorLoc.Z + Cfg.OffsetZ);
        
            // if(bRes &&
            //     ScreenLoc.X > 0 &&
            //     ScreenLoc.X <= ScreenWidth &&
            //     ScreenLoc.Y > 0 &&
            //     ScreenLoc.Y < ScreenHight)
            // {
            //     FVector2D NewPos = FVector2D(ScreenLoc.X /ScreenScale, ScreenLoc.Y /ScreenScale);
            //     ViewUtil::SetPosition(V,NewPos);
            //     V.SetPosition(ScreenLoc);

            //     float Len = PlayerLoc.Distance(ActorPos) / 100.0f;
            //     V.SetItemDis(Len);
            //     bCanShow = (Len > Cfg.ShowDistanceMax || Len < Cfg.ShowDistanceMin) ? false : true;
            // }
            
            // if(bCanShow)
            //     ViewUtil::SetActive(V, true);
            // else
            //     ViewUtil::SetActive(V, false);
        }
    }

    /**更新队友响应事件 */
    void SetMarkResponData(int64 OwnedMarkPlayerUID, int64 ResponPlayerUID, int32 InSelectIndex)
    {
        FString SendUIDStr = String::Conv_Int64ToString(OwnedMarkPlayerUID); 

        for(auto Tmp : MarkItemList)
        {
            FString K = Tmp.GetKey();
            if(!_CheckActorNameValid(K)) continue;

            if(K.Contains(SendUIDStr) && OwnedMarkPlayerUID !=ResponPlayerUID)
            {
                UItemMarkBase V = Cast<UItemMarkBase>(Tmp.GetValue());
                Log("UMarkTipContain SetMarkResponData");
                V.SetMemberRespond(OwnedMarkPlayerUID, ResponPlayerUID, InSelectIndex);
                break;
            }
        }
    }
}