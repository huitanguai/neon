
event void FSelectNumChangedEvent(int32 InItemID, int32 NewCount, int32 OldCount);

class UNeonQuantityItem : UUserWidget
{
    UPROPERTY(BindWidget)
    UImage ImgLine;

    UPROPERTY(BindWidget)
    UImage ImgItemIcon;

    UPROPERTY(BindWidget)
    UCommonTextBlock TxtItemName;

    UPROPERTY(BindWidget)
    UCommonTextBlock TxtItemNum;

    UPROPERTY(BindWidget)
    UCommonTextBlock TxtHoldItem;

    UPROPERTY(BindWidget)
    UCommonTextBlock TxtCurrently;

    UPROPERTY(BindWidget)
    UProgressBar BarNum01;

    UPROPERTY(BindWidget)
    UProgressBar BarNum02;

    UPROPERTY(BindWidget)
    USlider SliderCurrently;
    
    UPROPERTY(BindWidget)
    UButton BtnMinus;

    UPROPERTY(BindWidget)
    UButton BtnAdd;

    UPROPERTY(BindWidget)
    UImage ImgIconPrice;

    UPROPERTY(BindWidget)
    UCommonTextBlock TxtPrice;

    UPROPERTY(BindWidget)
    UHorizontalBox HBoxItemNum;

    UPROPERTY(BindWidget)
    UImage ImgBgTitle;

    UPROPERTY(BindWidget)
    UButton BtnFrame;

    //缓存数据
    FQuantityItemData CurItemData;

    EItemQuantityFrom M_ItemQuantityFrom;

    FLinearColor TxtColor = FLinearColor(1.0, 1.0, 1.0,1.0);

    int32 CurSelectNum;
    int32 PreSelectNum;
    int32 CurCost;
    float32 CurSliderValue;
    FNeonWeaponBulletInfo WeaponBulletInfo = FNeonWeaponBulletInfo();//当前Item对应的武器子弹信息

    UNeonCombatPrePackSubsystem CombatPreBagSys;//战备背包数据

    UNeonDepotDataSubsystem DepotSys;//仓库数据

    UNeonEquipmentSubsystem EquipMgr;

    UNeonShoppingCartSubsystem ShoppingCartMgr;

    UShopDataSystem ShopDataSys;

    FSelectNumChangedEvent SelectNumChangedEvent;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        Log("UNeonQuantityItem Construct");
        CombatPreBagSys = UNeonClientSysMgr::Get().NeonCombatPrePackSys;
        DepotSys = UNeonClientSysMgr::Get().NeonDepotSys;
        EquipMgr = UNeonClientSysMgr::Get().NeonEquipmentSys;
        ShoppingCartMgr = UNeonClientSysMgr::Get().NeonShoppingCartSys;
        ShopDataSys = UNeonClientSysMgr::Get().ShopDataSys;

        SliderCurrently.OnValueChanged.AddUFunction(this, FName("OnSliderValueChanged"));
        SliderCurrently.OnMouseCaptureBegin.AddUFunction(this, FName("OnMouseCaptureBegin"));
        SliderCurrently.OnMouseCaptureEnd.AddUFunction(this, FName("OnMouseCaptureEnd"));
        //SliderCurrently.SetIsEnabled(false);

        BtnAdd.OnClicked.AddUFunction(this, n"OnBtnAddClick");
        BtnMinus.OnClicked.AddUFunction(this, n"OnBtnMinusClick");
        DepotSys.InventoryListEvent.AddUFunction(this, n"UpdateDepotData");

        BtnFrame.OnHovered.AddUFunction(this, n"OnBtnFrameHovered");
        BtnFrame.OnUnhovered.AddUFunction(this, n"OnBtnFrameUnhovered");
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        Log("UNeonQuantityItem Destruct");
        SliderCurrently.OnValueChanged.Unbind(this, FName("OnSliderValueChanged"));
        SliderCurrently.OnMouseCaptureBegin.Unbind(this, FName("OnMouseCaptureBegin"));
        SliderCurrently.OnMouseCaptureEnd.Unbind(this, FName("OnMouseCaptureEnd"));

        BtnAdd.OnClicked.Unbind(this, n"OnBtnAddClick");
        BtnMinus.OnClicked.Unbind(this, n"OnBtnMinusClick");

        BtnFrame.OnHovered.Unbind(this, n"OnBtnFrameHovered");
        BtnFrame.OnUnhovered.Unbind(this, n"OnBtnFrameUnhovered");

        ResetData();
    }

    UFUNCTION()
    void OnBtnFrameHovered()
    {
        Log("UNeonQuantityItem OnBtnFrameHovered");
        int32 CurDepotNum = DepotSys.GetDepotItemNumByCfgId(CurItemData.ItemCfgId);

        FItemTipsDetailsData DetailsData01;
        DetailsData01.DetailsType = EItemTipsDetailsType::DepotOwned;
        DetailsData01.DetailsNum = FText::FromString(String::Conv_IntToString(CurDepotNum));

        FItemTipsDetailsData DetailsData02;
        DetailsData02.DetailsType = EItemTipsDetailsType::Carried;
        DetailsData02.DetailsNum = FText::FromString(String::Conv_IntToString(CurSelectNum));

        FItemHoverTipsFrameData HoverTipData;
        HoverTipData.ItemCfgID = CurItemData.ItemCfgId;
        HoverTipData.ItemTipDetailsArr.Add(DetailsData01);
        HoverTipData.ItemTipDetailsArr.Add(DetailsData02);

        ClientGameUitls::ShowCommonHoverTipsFrame(HoverTipData);
    }

    UFUNCTION()
    void OnBtnFrameUnhovered()
    {
        Log("UNeonQuantityItem OnBtnFrameUnhovered");
        ClientGameUitls::HideCommonHoverTipsFrame();
    }

    UFUNCTION()
    void OnSliderValueChanged(float32 InValue)
    {  
        CurSliderValue = InValue;
        CurSelectNum = Math::CeilToInt(InValue * float32(CurItemData.MaxCarryNum));
        Log(f"OnSliderValueChanged: Value:{InValue} CurSelectNum:{CurSelectNum}");
        if (CurSelectNum <= GetCurHoldNum())
        {
            _SetCanBuyProgressBarInternal(0);
            _SetDepotProgressBarInternal(CurSliderValue);
        }
        else
        {
            _SetCanBuyProgressBarInternal(CurSliderValue);
            SetDepotProgressBar(GetCurHoldNum());
        }

        BtnAdd.SetIsEnabled(InValue != 1);
        BtnMinus.SetIsEnabled(InValue != 0);
    }

    UFUNCTION()
    void OnMouseCaptureBegin()
    {
        Log(f"OnMouseCaptureBegin");
        PreSelectNum = CurSelectNum;
    }

    UFUNCTION()
    void OnMouseCaptureEnd()
    {
        bool bAdd = CurSelectNum - PreSelectNum > 0;
        if(bAdd && !CheckMoneyEnough(CurSelectNum - PreSelectNum))
        {
            CurSelectNum = PreSelectNum;
        }

        if(bAdd && M_ItemQuantityFrom == EItemQuantityFrom::CombatPreBag && !CheckBagCapacityEnough(CurSelectNum - PreSelectNum))
        {
            CurSelectNum = PreSelectNum;
        }

        Log(f"OnMouseCaptureEnd, PreSelectNum:{PreSelectNum}, CurSelectNum:{CurSelectNum}");
        SetCurCarry();
        SetItemPrice(); 
        SetSliderValue();
        
        if(M_ItemQuantityFrom == EItemQuantityFrom::CombatPreBag)
        {
            //增加, 仓库 -> 搜打撤
            if( PreSelectNum < CurSelectNum)
            {
                _MoveItemRequest(EItemContainerType::WareHouse, EItemContainerType::SDCBag, CurSelectNum - PreSelectNum);
            }
            //减少
            if(PreSelectNum > CurSelectNum)
            {
                auto ItemNumInSdcBag = CombatPreBagSys.GetCombatBackItemNumByCfgId(CurItemData.ItemCfgId);
                if(ItemNumInSdcBag > 0 && CurSelectNum < ItemNumInSdcBag)
                {
                    _MoveItemRequest(EItemContainerType::SDCBag, EItemContainerType::WareHouse, ItemNumInSdcBag - CurSelectNum);
                }
                
            }
            //缓存购物车数据
            RecordCanBuyData();
        }
        
        if(M_ItemQuantityFrom == EItemQuantityFrom::EquipmentSlot)
        {
             //增加
            if(PreSelectNum < CurSelectNum)
            {
                int32 DepotNum = EquipMgr.GetDepotBulletCountByCfgID(CurItemData.ItemCfgId);//仓库持有
                int NeedEquipNum = CurSelectNum - PreSelectNum;
                
                Log(f"OnMouseCaptureEnd,Add DepotNum:{DepotNum}, NeedEquipNum:{NeedEquipNum} PreSelectNum:{PreSelectNum}, CurSelectNum:{CurSelectNum}");

                //要在装备前判断仓库中是否有足够数量的物品
                if(DepotNum >= NeedEquipNum)
                {
                    //如果仓库中数量足够，则直接装备
                    EquipMgr.EquipToSlot(EquipMgr.GetSlotIDByItemID(CurItemData.ItemCfgId), CurItemData.ItemCfgId, NeedEquipNum);
                }
                else if(NeedEquipNum > DepotNum)
                {
                    //如果仓库中数量足够，则直接装备
                    if(DepotNum > 0)
                    {
                        EquipMgr.EquipToSlot(EquipMgr.GetSlotIDByItemID(CurItemData.ItemCfgId), CurItemData.ItemCfgId, DepotNum);
                    }

                    int32 NeedBuyNum = CurSelectNum - GetCurHoldNum();
                    int32 NeedEquipLocal = Math::Min(NeedEquipNum - DepotNum, NeedBuyNum);
                    if(NeedEquipLocal > 0)
                    {
                        EquipMgr.EquipToLocalSlot(EquipMgr.GetSlotIDByItemID(CurItemData.ItemCfgId), CurItemData.ItemCfgId, NeedEquipLocal);
                    }
                    //对于装备槽位，只有在从仓库数量不够的情况下才缓存购物车数据
                    RecordCanBuyData(); 
                }
                else
                {
                    EquipMgr.EquipToLocalSlot(EquipMgr.GetSlotIDByItemID(CurItemData.ItemCfgId), CurItemData.ItemCfgId, NeedEquipNum);
                    //对于装备槽位，只有在从仓库数量不够的情况下才缓存购物车数据
                    RecordCanBuyData(); 
                }
            }

            //减少
            if(PreSelectNum > CurSelectNum)
            {
                int32 CartNum = ShoppingCartMgr.GetItemCountInCart(CurItemData.ItemCfgId);
                //无需购买时
                if(CartNum <= 0)
                {
                    Log(f"OnMouseCaptureEnd EquipmentSlot UnEquipToSlot: {CurItemData.ItemCfgId} ItemNum:{PreSelectNum - CurSelectNum}");
                    //如果购物车没有该物品，则直接取消装备
                    int32 CurContainerNum = EquipMgr.GetSlotItemCountByItemID(CurItemData.ItemCfgId);//槽位上真实数据
                    int32 NeedUnEquipNum = PreSelectNum - CurSelectNum;
                    int32 CanUnEquipNum = Math::Min(CurContainerNum, NeedUnEquipNum);
                    if(CanUnEquipNum > 0)
                    {
                        EquipMgr.UnEquipToSlot(EquipMgr.GetSlotIDByItemID(CurItemData.ItemCfgId), CanUnEquipNum);
                    }
                }
                else
                {
                    Log(f"OnMouseCaptureEnd EquipmentSlot UnEquipToLocalSlot: {CurItemData.ItemCfgId} ItemNum:{PreSelectNum - CurSelectNum}");
                    
                    int32 NeedUnEquipNum = PreSelectNum - CurSelectNum;
                    int32 CanUnEquipLocalNum = Math::Min(CartNum, NeedUnEquipNum);
                    //优先卸下订单数据
                    if(CanUnEquipLocalNum > 0)
                    {
                        EquipMgr.UnEquipToLocalSlot(EquipMgr.GetSlotIDByItemID(CurItemData.ItemCfgId), CanUnEquipLocalNum);
                    }

                    //再卸下真实数据
                    if(NeedUnEquipNum > CartNum)
                    {
                        int32 CurContainerNum = EquipMgr.GetSlotItemCountByItemID(CurItemData.ItemCfgId);//槽位上真实数据
                        int32 CanUnEquipRealNum = Math::Min(CurContainerNum, NeedUnEquipNum - CartNum);
                        if(CanUnEquipRealNum > 0)
                        {
                            EquipMgr.UnEquipToSlot(EquipMgr.GetSlotIDByItemID(CurItemData.ItemCfgId), CanUnEquipRealNum);
                        }
                    }

                    //缓存购物车数据
                    RecordCanBuyData();
                }
            }
            SetCurHoldText();
        }
    }

    UFUNCTION()
    void UpdateDepotData(UItemContainer Container)
    {
        SetDepotHoldNum();
    }

    UFUNCTION()
    void OnBtnAddClick()
    {
        if(!CheckMoneyEnough()) return;

        if(M_ItemQuantityFrom == EItemQuantityFrom::CombatPreBag && !CheckBagCapacityEnough())
        {
            return;
        }

        PreSelectNum = CurSelectNum;
        CurSelectNum++;
        Log(f"OnBtnAddClick: {CurSelectNum}");
        BtnMinus.SetIsEnabled(true);
        if(CurSelectNum > CurItemData.MaxCarryNum)
        {
            CurSelectNum = CurItemData.MaxCarryNum;
            BtnAdd.SetIsEnabled(false);
        }

        SetCurCarry();
        SetSliderValue();
        SetCanBuyProgressBar();
        SetDepotProgressBar(CurSelectNum);
        SetItemPrice();

        if (M_ItemQuantityFrom == EItemQuantityFrom::EquipmentSlot)
        {

            //子弹默认向下取整
            float DepotNum = EquipMgr.GetDepotBulletCountByCfgID(CurItemData.ItemCfgId);

            //TODO 得计算身上的数量+仓库里的数量
            if(DepotNum >= 1)
            {
                //如果仓库中数量足够，则直接装备
                EquipMgr.EquipToSlot(EquipMgr.GetSlotIDByItemID(CurItemData.ItemCfgId), CurItemData.ItemCfgId,  1);
            }
            else
            {
                EquipMgr.EquipToLocalSlot(EquipMgr.GetSlotIDByItemID(CurItemData.ItemCfgId), CurItemData.ItemCfgId, 1);

                //对于装备槽位，只有在从仓库数量不够的情况下才缓存购物车数据
                RecordCanBuyData(); 
            }
            SetCurHoldText();
        }
        else
        {
            //物品迁移协议
            bool bRequestMove = _MoveItemRequest(EItemContainerType::WareHouse, EItemContainerType::SDCBag, 1);

            //缓存购物车数据
            RecordCanBuyData(bRequestMove);
        }


        SelectNumChangedEvent.Broadcast(CurItemData.ItemCfgId, CurSelectNum, PreSelectNum);
    }

    UFUNCTION()
    void OnBtnMinusClick()
    {
        PreSelectNum = CurSelectNum;
        CurSelectNum--;
        Log(f"OnBtnMinusClick: {CurSelectNum}");
        BtnAdd.SetIsEnabled(true);
        if(CurSelectNum <=0)
        {
            CurSelectNum = 0;
            BtnMinus.SetIsEnabled(false);
        }

        SetCurCarry();
        SetSliderValue();
        SetCanBuyProgressBar();
        SetDepotProgressBar(CurSelectNum);
        SetItemPrice();

        if (M_ItemQuantityFrom == EItemQuantityFrom::EquipmentSlot)
        {

            int32 CartNum = ShoppingCartMgr.GetItemCountInCart(CurItemData.ItemCfgId);
            Log(f"OnBtnMinusClick EquipmentSlot  CartNum = : {CartNum}");
            if(CartNum <= 0)
            {
                //如果购物车没有该物品，则直接取消装备
                EquipMgr.UnEquipToSlot(EquipMgr.GetSlotIDByItemID(CurItemData.ItemCfgId), 1);
                Log(f"OnBtnMinusClick EquipmentSlot UnEquipToSlot: {CurItemData.ItemCfgId}");
            }
            else
            {
                EquipMgr.UnEquipToLocalSlot(EquipMgr.GetSlotIDByItemID(CurItemData.ItemCfgId), 1);
                Log(f"OnBtnMinusClick EquipmentSlot UnEquipToLocalSlot: {CurItemData.ItemCfgId}");
                
                //缓存购物车数据
                RecordCanBuyData();
            }
            SetCurHoldText();
        }
        else
        {
            //物品迁移协议
            auto ItemNumInSdcBag = CombatPreBagSys.GetCombatBackItemNumByCfgId(CurItemData.ItemCfgId);
            bool bRequestMove = false;
            if(ItemNumInSdcBag > 0 && CurSelectNum < ItemNumInSdcBag)
            {
                bRequestMove = _MoveItemRequest(EItemContainerType::SDCBag, EItemContainerType::WareHouse, 1);
            }
            //缓存购物车数据
            RecordCanBuyData(bRequestMove);
        }

        SelectNumChangedEvent.Broadcast(CurItemData.ItemCfgId, CurSelectNum, PreSelectNum);
    }


    /**根据背包类型取库存 */
    int32 CheckMoveItemCountValid(EItemContainerType FromType)
    {
        int32 ItemNum = 0;
        if(FromType == EItemContainerType::WareHouse)
        {
            ItemNum = DepotSys.GetDepotItemNumByCfgId(CurItemData.ItemCfgId);
        }
       
        if(FromType == EItemContainerType::SDCBag)
        {
            ItemNum = CombatPreBagSys.GetCombatBackItemNumByCfgId(CurItemData.ItemCfgId);
        }
        
        return ItemNum;
    }
    
    /**单个物品迁移 */
    private bool _MoveItemRequest(EItemContainerType FromType, EItemContainerType ToTargetType, int InMoveItemNum)
    {
        if (M_ItemQuantityFrom != EItemQuantityFrom::CombatPreBag || InMoveItemNum < 1) return false;

        auto MaxCanMoveNum = CheckMoveItemCountValid(FromType);
        auto MoveNum = Math::Min(MaxCanMoveNum, InMoveItemNum);
        if(MoveNum > 0)
        {
            // Error(f"MoveItemRequest, {FromType} -> {ToTargetType}, Num:{MoveNum}");
            TArray<FInventoryItemInfo> ItemList;
            FInventoryItemInfo Item;
            Item.ItemCfgID = CurItemData.ItemCfgId;
            Item.ItemNum = MoveNum;
            ItemList.Add(Item);
            CombatPreBagSys.RequestC2SInventoryItemMoveMsg(ItemList, FromType, ToTargetType);
            return true;
        }

        return false;
    }

    void ResetData()
    {
        BtnAdd.SetIsEnabled(true);
        BtnMinus.SetIsEnabled(true);
    }

    /**检查金币不足 */
    bool CheckMoneyEnough(int32 Count = 1)
    {
        int32 CurDepotNum = DepotSys.GetDepotItemNumByCfgId(CurItemData.ItemCfgId);
        if(Count > CurDepotNum)
        {
            int32 CartTotalCost = CurItemData.ItemPrice * Count + ShoppingCartMgr.GetTotalCartValue();
            int32 TicketCost = UNeonClientSysMgr::Get().NeonRoomMgrSys.GetCurRoomTicketCost();
            int32 MoneyCount = ClientGameUitls::GetMoneyCount(EMoneyType::Common);
            if(CartTotalCost + TicketCost > MoneyCount)
            {   
                FText Str1 = ViewUtil::GetCodeText("MoneyNotEnough");
                if(TicketCost > 0)
                {
                    Str1 = ViewUtil::GetCodeText("MoneyNotEnoughForTicket");
                    Str1 = FText::Format(Str1, FText::FromString(String::Conv_IntToString(TicketCost)));
                }
                FCommonHoverTipData TipData;
                TipData.TxtContent = Str1;
                ClientGameUitls::ShowCommonHoverTips(TipData);
                System::SetTimerByName(this, n"HideTips", 2.f, false);
                return false;
            }
        } 
        
        return true;
    }

    //检查背包格子是否足够
    bool CheckBagCapacityEnough(int32 Count = 1)
    {   
        if(!CombatPreBagSys.CheckBagCapacityEnough(CurItemData.ItemCfgId, Count))
        {
            FCommonHoverTipData TipData;
            TipData.TxtContent = NeonL10N::GetCodeText("BagFull");;
            ClientGameUitls::ShowCommonHoverTips(TipData);
            System::SetTimerByName(this, n"HideTips", 2.f, false);
            return false;
        }
        
        return true;
    }

    UFUNCTION()
    void HideTips()
    {
        ClientGameUitls::HideCommonHoverTips();
    }

    //监听背包本地数据变更
    void OnCombatPreBagDataChange()
    {
        if(M_ItemQuantityFrom == EItemQuantityFrom::CombatPreBag)
        {
            CombatPreBagSys.LocalItemChangeEvent.Broadcast();
        }
    }

    //记录当前购物车清单数据
    private void RecordCanBuyData(bool bRequestMove = false)
    {
        int32 NeedBuyNum = CurSelectNum - GetCurHoldNum();
        Log(f"RecordCanBuyData ItemCfgID:{CurItemData.ItemCfgId} NeedBuyNum:{NeedBuyNum}");
        bool bRemoveSuccess = ShoppingCartMgr.RemoveItemFromCart(CurItemData.ItemCfgId);
        if (CurSelectNum <= GetCurHoldNum()) 
        {
            if(bRemoveSuccess && !bRequestMove)
            {
                // Log(f"InitBagItemList Container====3333333");
                OnCombatPreBagDataChange();
            }
            return;
        }
        bool bAddSuccess = ShoppingCartMgr.AddItemToCart(CurItemData.ItemCfgId, NeedBuyNum, EquipMgr.GetSlotIDByItemID(CurItemData.ItemCfgId), M_ItemQuantityFrom);
        if(bAddSuccess)
        {
            // Log(f"InitBagItemList Container====44444444");
            OnCombatPreBagDataChange();
        }
    }

    //获取当前持有数量(仓库 + 装备数量)
    int32 GetCurHoldNum()
    {
        int32 CurDepotNum = 0;
        int32 CurContainerNum = 0;

        if(M_ItemQuantityFrom == EItemQuantityFrom::CombatPreBag)
        {
            //战备背包
            CurDepotNum = DepotSys.GetDepotItemNumByCfgId(CurItemData.ItemCfgId);
            CurContainerNum = CombatPreBagSys.GetCombatBackItemNumByCfgId(CurItemData.ItemCfgId);
        }
        else if(M_ItemQuantityFrom == EItemQuantityFrom::EquipmentSlot)
        {
            //装备槽  获取服务器上实际的子弹数量，加购物车时采取覆盖策略
            CurDepotNum = EquipMgr.GetDepotBulletCountByCfgID(CurItemData.ItemCfgId);
            CurContainerNum = EquipMgr.GetSlotItemCountByItemID(CurItemData.ItemCfgId);
        }
        
        //(仓库 + 其他地方数量)
        return CurDepotNum + CurContainerNum;
    }

    UFUNCTION()
    void SetData(FQuantityItemData InItemData, EItemQuantityFrom InItemQuantityFrom = EItemQuantityFrom::CombatPreBag)
    {
        CurItemData = InItemData;
        M_ItemQuantityFrom = InItemQuantityFrom;

        if(InItemData.WeaponID > 0)
        {
            WeaponBulletInfo.WeaponCfgID = InItemData.WeaponID;
            WeaponBulletInfo.BulletBoxConversionRatio = DTConfigUtil::GetWeaponAdditionalDataByID(InItemData.WeaponID).BulletBoxConversionRatio;
            WeaponBulletInfo.MaxDurability = DTConfigUtil::GetItemCfgByID(InItemData.ItemCfgId).MaxDurability;
        }

        ResetData();
        SetCurSelectNum(InItemData.CurCarryNum);

        //静态数据
        SetCurHoldText();
        SetItemName();
        SetItemIcon();
        
        //动态数据
        SetDepotProgressBarDefault();
        SetCanBuyProgressBar();
        SetSliderValue();
        SetItemPrice();
        SetCurCarry();
        SetDepotHoldNum();
        SetBoxItemNum();
        SetImgBgTitle();
    }

    void SetCurSelectNum(int32 InSelectNum)
    {
        CurSelectNum = InSelectNum;
        if(CurSelectNum > CurItemData.MaxCarryNum)
        {
            CurSelectNum = CurItemData.MaxCarryNum;
            BtnAdd.SetIsEnabled(false);
        }

        if(CurSelectNum == 0)
        {
            BtnMinus.SetIsEnabled(false);
        }
    }

    //子弹数量显示
    void SetBoxItemNum()
    {
        ViewUtil::SetActive(HBoxItemNum, M_ItemQuantityFrom == EItemQuantityFrom::EquipmentSlot);
    }

    //设置当前持有数量文本
    void SetCurHoldText()
    {
        bool bShow = M_ItemQuantityFrom == EItemQuantityFrom::EquipmentSlot;
        ViewUtil::SetActive(TxtItemNum, bShow);

        if(bShow)
        {
            int32 BulletID = CurItemData.ItemCfgId;
            if(WeaponBulletInfo.BulletBoxConversionRatio.Contains(BulletID))
            {
                //根据子弹盒耐久度子弹转换率和计算需要的子弹数量
                int32 ConversionRatio = int32(WeaponBulletInfo.BulletBoxConversionRatio[BulletID] * WeaponBulletInfo.MaxDurability);
                int32 BulletConversionNum =  ConversionRatio * CurSelectNum;
                FText CurTxt = FText::FromString("" + BulletConversionNum);
                Log(f"NeonQuantityItem BulletConversionNum = {BulletConversionNum}");
                TxtItemNum.SetText(CurTxt);
            }
        }
    }

    //道具名称
    void SetItemName()
    {
        TxtItemName.SetText(CurItemData.ItemName);
    }

    //道具图标
    void SetItemIcon()
    {
        //TODO 读物品配置修改
        FTableCfg_Item ItemCfg = DTConfigUtil::GetItemCfgByID(CurItemData.ItemCfgId);
        if(!ItemCfg.SmallIcon.IsNone())
        {
            WidgetFunc::SetImageBrushByUIResID(ImgItemIcon, ItemCfg.SmallIcon, true);
        }

        //TODO 为弹药充能盒时，同样需要根据对应的品质给予品质色（弹药充能盒是啥？）
        // if(ItemCfg.ItemType == EItemType::None){
        //     ImgItemIcon.SetColorAndOpacity(BagUtil::GetItemQuality(ItemCfg.Quality, 1.0));
        // }
    }

    //道具价格
    void SetItemPrice()
    {
        auto HBoxPrice = Cast<UHorizontalBox>(FindChildWidget(n"HBoxPrice"));
        if(GetCurHoldNum() >= CurSelectNum)
        {
            CurCost = 0;
            ViewUtil::SetActive(HBoxPrice, false);
        }
        else
        {
            ViewUtil::SetActive(HBoxPrice, true);
            CurCost = CurItemData.ItemPrice * (CurSelectNum - GetCurHoldNum());
            TxtPrice.SetText(FText::FromString(String::Conv_IntToString(CurCost)));
        }
    }

    //仓库持有
    void SetDepotHoldNum()
    {
        int32 CurDepotNum = DepotSys.GetDepotItemNumByCfgId(CurItemData.ItemCfgId);

        FTableCfg_Item ItemCfg = DTConfigUtil::GetItemCfgByID(CurItemData.ItemCfgId);
        if(ItemCfg.DetailType == EItemDetailType::Small_Weapon_Bullet || ItemCfg.DetailType == EItemDetailType::Heavy_Weapon_Bullet)
        {
            //子弹需要根据耐久度向下取整
            CurDepotNum = EquipMgr.GetDepotBulletCountByCfgID(CurItemData.ItemCfgId);
            Log(f"NeonQuantityItem SetDepotHoldNum CurBulletDepotNum = {CurDepotNum}");
        }

        TxtHoldItem.SetText(FText::FromString(String::Conv_IntToString(CurDepotNum)));
    }

    //当前携带数量
    void SetCurCarry()
    {

        // if(M_ItemQuantityFrom == EItemQuantityFrom::EquipmentSlot)
        // {
        //     CurSelectNum = EquipMgr.GetAllSlotItemCountByItemID(CurItemData.ItemCfgId);
        // }
        
        FText CurCarryNumStr = FText::FromString("" + CurSelectNum + "/" + CurItemData.MaxCarryNum);
        Log(n"NeonQuantityItem SetCurCarry CurCarryNumStr = " + CurCarryNumStr.ToString() + "  ItemQuantityFrom = " + String::Conv_IntToString(int32(M_ItemQuantityFrom)));
        TxtCurrently.SetText(CurCarryNumStr);
    }

    //物品品质线
    void SetImgLine()
    {
        FLinearColor ImgLineColor = FLinearColor(1.0, 1.0, 1.0, 1.0);
        ImgLine.SetColorAndOpacity(ImgLineColor);
    }

    void SetImgBgTitle()
    {   
        FTableCfg_Item ItemCfg = DTConfigUtil::GetItemCfgByID(CurItemData.ItemCfgId);
        FLinearColor ImgLineColor = BagUtil::GetItemQuality(ItemCfg.Quality, 1.0);
        ImgBgTitle.SetColorAndOpacity(ImgLineColor);
    }

    //需购买进度
    void SetCanBuyProgressBar()
    {
        float32 Per = SliderCurrently.GetValue();
        _SetCanBuyProgressBarInternal(Per);
    }

    private void _SetCanBuyProgressBarInternal(float32 InValue)
    {
        Log(f"NeonQuantityItem SetCanBuyProgressBar InValue = {InValue}  ItemQuantityFrom = {M_ItemQuantityFrom}");
        BarNum01.SetPercent(InValue);
    }

    //背包持有进度
    void SetDepotProgressBarDefault()
    {
        if(EItemQuantityFrom::EquipmentSlot == M_ItemQuantityFrom)
        {
            int32 CurEquipNum = EquipMgr.GetAllSlotItemCountByItemID(CurItemData.ItemCfgId);
            SetDepotProgressBar(CurEquipNum);
            return;
        }
        else
        {
            int32 CurBagNum = CombatPreBagSys.GetCombatBackItemNumByCfgId(CurItemData.ItemCfgId);
            SetDepotProgressBar(CurBagNum);
        }

    }

    void SetDepotProgressBar(int32 InSelectNum)
    {
        if (CurItemData.MaxCarryNum !=0)
        {
            int32 TmpNum = InSelectNum;
            if(TmpNum > CurItemData.MaxCarryNum)
            {
                TmpNum = CurItemData.MaxCarryNum;
            }
            if(TmpNum > GetCurHoldNum())
            {
                TmpNum = GetCurHoldNum();
            }
            float32 Per = float32(TmpNum) / float32(CurItemData.MaxCarryNum); 
            _SetDepotProgressBarInternal(Per);
        }       
    }

    private void _SetDepotProgressBarInternal(float32 InValue)
    {
        Log(f"NeonQuantityItem SetDepotProgressBar InValue = {InValue}  ItemQuantityFrom = {M_ItemQuantityFrom}");
        BarNum02.SetPercent(InValue);
    }

    //滑动条进度
    void SetSliderValue()
    {
        if(CurItemData.MaxCarryNum !=0)
        {
            float32 SliderValue = float32(CurSelectNum) / float32(CurItemData.MaxCarryNum);
            SliderCurrently.SetValue(SliderValue);
            CurSliderValue = SliderValue;
            Log(f"NeonQuantityItem SetSliderValue SliderValue = {SliderValue}  ItemQuantityFrom = {M_ItemQuantityFrom}");
        }
    }

}