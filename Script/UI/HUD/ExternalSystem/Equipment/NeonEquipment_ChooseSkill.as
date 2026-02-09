event void FOnSkillSelectedEvent(int32 SkillID, bool bIsUltimateSkill);

class UNeonEquipment_ChooseSkill : UUserWidget
{
    UPROPERTY(BindWidget)
    private ULoopScrollGrid LoopListSkill;

    private UNeonEquipmentSubsystem EquipMgr = nullptr;
    private UNeonCharDataSubSystem CharDataMgr = nullptr;
    private UNeonUltimateSubsystem UltimateMgr = nullptr;
    private UNeonShoppingCartSubsystem ShoppingCartMgr = nullptr;
    private UShopDataSystem ShopMgr = nullptr;
    private TArray<int32> SkillIDArr = TArray<int32>();
    private bool bIsUltimateSkill = false;

    private int32 SlotID = 0;

    FOnSkillSelectedEvent OnSkillSelectedEvent;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        EquipMgr = UNeonClientSysMgr::Get().NeonEquipmentSys;
        if(!IsValid(EquipMgr))
        {
            Log("UNeonEquipment_ChooseSkill::Construct EquipMgr is null");
        }

        CharDataMgr = UNeonClientSysMgr::Get().NeonCharDataSys;
        if(!IsValid(CharDataMgr))
        {
            Log("UNeonEquipment_ChooseSkill::Construct CharDataMgr is null");
        }

        UltimateMgr = UNeonClientSysMgr::Get().NeonUltimateSys;
        if(!IsValid(UltimateMgr))
        {
            Log("UNeonEquipment_ChooseSkill::Construct UltimateMgr is null");
        }

        ShopMgr = UNeonClientSysMgr::Get().ShopDataSys;
        if(!IsValid(ShopMgr))
        {
            Log("UNeonEquipment_ChooseWeapon::Construct ShopMgr is null");
        }

        ShoppingCartMgr = UNeonClientSysMgr::Get().NeonShoppingCartSys;
        if(!IsValid(ShoppingCartMgr))
        {
            Log("UNeonEquipment_ChooseSkill::Construct ShoppingCartMgr is null");
        }

        if(IsValid(LoopListSkill))
        {
            LoopListSkill.OnRefreshItem.AddUFunction(this, n"UpdateSkillItem");
            LoopListSkill.OnRefreshItemByStep.AddUFunction(this, n"UpdateSkillItem");
        }
        else
        {
            Log("UNeonEquipment_ChooseSkill::Construct LoopListSkill is null");
        }
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        if(IsValid(LoopListSkill))
        {
            LoopListSkill.ReleaseAllItems();
            LoopListSkill.SetItemCount(0);
            LoopListSkill.OnRefreshItem.Unbind(this, n"UpdateSkillItem");
            LoopListSkill.OnRefreshItemByStep.Unbind(this, n"UpdateSkillItem");
        }

        EquipMgr = nullptr;
        CharDataMgr = nullptr;
        UltimateMgr = nullptr;
        ShoppingCartMgr = nullptr;
        ShopMgr = nullptr;
    }

    void SetData(int32 InSlotID, bool InIsUltimateSkill)
    {
        SlotID = InSlotID;
        bIsUltimateSkill = InIsUltimateSkill;

        //获取Slot可选技能ID数组
        SkillIDArr.Empty();
        if(InIsUltimateSkill)
        {
            SkillIDArr = GetUltimateSkillIDList();
        }
        else
        {
            FNeonHeroConfig HeroCfg = CharDataMgr.GetCurHeroConfig();
            SkillIDArr = HeroCfg.ReplaceableSkillIDs;
        }
        
        ClearListSkill();
        CreateListSkill();
    }

    private TArray<int32> GetUltimateSkillIDList()
    {
        TArray<int32> Res = UltimateMgr.GetUltimateSkillIDList();

        //TODO: 从商店获取未购买的战略技能
        auto ShopDataSys = UNeonClientSysMgr::Get().ShopDataSys;
        TSet<EItemDetailType> DetailTypeArr;
        DetailTypeArr.Add(EItemDetailType::Ultimate_Skill);
        TArray<FShopItemQueryData> UltimateShopItemArr = ShopDataSys.QueryDataByItemDetailTypeInShops(DetailTypeArr);

        for(const FShopItemQueryData& ShopItem : UltimateShopItemArr)
        {
            if(ShopItem.ItemCfgID > 0 && !Res.Contains(ShopItem.ItemCfgID))
            {
                Res.Add(ShopItem.ItemCfgID);
            }
        }

        return Res;
    }

    private void ClearListSkill()
    {
        if(!IsValid(LoopListSkill))
        {
            return;
        }

        LoopListSkill.ReleaseAllItems();
        LoopListSkill.SetItemCount(0);
    }

    private void CreateListSkill()
    {
        if(!IsValid(LoopListSkill))
        {
            Log("UNeonEquipment_ChooseSkill::CreateListSkill LoopListSkill is null");
            return;
        }

        LoopListSkill.SetItemCount(SkillIDArr.Num());
    }

    UFUNCTION()
    private void UpdateSkillItem(UWidget InWidget, int32 InIndex)
    {
        UNeonEquipment_RoleSkill_Item Item = Cast<UNeonEquipment_RoleSkill_Item>(InWidget);
        if(!IsValid(Item))
        {
            Log("UNeonEquipment_ChooseSkill::UpdateSkillItem Item is null");
            return;
        }

        if(!SkillIDArr.IsValidIndex(InIndex))
        {
            return;
        }

        int32 SkillID = SkillIDArr[InIndex];
        FText SkillTypeText = bIsUltimateSkill ? NeonL10N::GetCodeText("Skill_type_Ultimate") : NeonL10N::GetCodeText("Skill_type_tactical");
        Item.SetData(SkillID, bIsUltimateSkill, SkillTypeText);
        Item.OnRoleSkillItemClickEvent.Unbind(this, n"OnSkillClick");
        Item.OnRoleSkillItemClickEvent.AddUFunction(this, n"OnSkillClick");
    }

    private int32 SelectedSkillID = 0;
    UFUNCTION()
    private void OnSkillClick(UWidget InWidget)
    {
        UNeonEquipment_RoleSkill_Item Item = Cast<UNeonEquipment_RoleSkill_Item>(InWidget);
        if(!IsValid(Item))
        {
            Log("UNeonEquipment_ChooseSkill::OnSkillClick Item is null");
            return;
        }
        
        if(!IsValid(UltimateMgr))
        {
            Log("UNeonEquipment_ChooseSkill::OnSkillClick UltimateMgr is null");
            return;
        }

        
        if(!IsValid(ShopMgr))
        {
            Log("UNeonEquipment_ChooseWeapon::Construct ShopMgr is null");
        }

        Log(f"UNeonEquipment_ChooseSkill::OnSkillClick Equip SkillID:{Item.SkillID}, SkillType:{Item.SkillType}");
        

        if(SlotID == EquipMgr.UltimateSkillSlotID)  //大招
        {
            FSlotItemInfo SlotItemInfo = EquipMgr.GetLocalSlotItemInfoBySlotID(SlotID);
            if(SlotItemInfo.ItemID == Item.SkillID && SlotItemInfo.SlotID == SlotID)    //已装备
            {
                FText TipsText = NeonL10N::GetCodeText("Equipment_SkillEquipped");
                ClientGameUitls::ShowCommonTips(TipsText);
            }
            else
            {
                if(UltimateMgr.HasUltimateSkill(Item.SkillID))
                {
                    EquipHaveUltimateSkill(SlotID, Item.SkillID);   //拥有的大招
                }
                else
                {
                    EquipUnHaveUltimateSkill(SlotID, Item.SkillID);     //未拥有的大招
                }
            }
        }
        else    //Q技能
        {
            FSlotItemInfo SlotItemInfo = EquipMgr.GetAllSlotItemInfoBySlotID(SlotID);
            if(SlotItemInfo.ItemID == Item.SkillID && SlotItemInfo.SlotID == SlotID)    //已装备
            {
                FText TipsText = NeonL10N::GetCodeText("Equipment_SkillEquipped");
                ClientGameUitls::ShowCommonTips(TipsText);
            }
            else    //未装备
            {
                EquipMgr.EquipToSlot(SlotID, Item.SkillID);
                SelectedSkillID = Item.SkillID;
            }
        }

        System::SetTimer(this, "OnSkillSelectedDelay", 0.1, false);

        ViewUtil::SetActive(this, false);
    }

    private void EquipHaveUltimateSkill(const int32& InSlotID, const int32& InSkillID)
    {
        FSlotItemInfo SlotItemInfo = EquipMgr.GetLocalSlotItemInfoBySlotID(InSlotID);
        if(SlotItemInfo.ItemID != -1)
        {
            // 购物车已存在物品，先移除
            ShoppingCartMgr.RemoveItemFromCart(SlotItemInfo.ItemID, 1);

            // 卸下本地装备
            EquipMgr.UnEquipToLocalSlot(InSlotID, 1);
        }

        EquipMgr.EquipToSlot(InSlotID, InSkillID);
        SelectedSkillID = InSkillID;
    }

    private void EquipUnHaveUltimateSkill(const int32& InSlotID, const int32& InSkillID)
    {
        int32 ItemGoodsID = ShopMgr.GetItemGoodsIDInShop(InSkillID);
        if(!ShopMgr.CheckCanBuyInShop(ItemGoodsID, 1, true, InSlotID))
        {
            Log("商店剩余物品数量不足，无法购买技能!");
            return;
        }

        FSlotItemInfo LocalSlotItemInfo = EquipMgr.GetLocalSlotItemInfoBySlotID(InSlotID);
        if(LocalSlotItemInfo.ItemID != -1)
        {
            // 购物车已存在技能，先移除
            ShoppingCartMgr.RemoveItemFromCart(LocalSlotItemInfo.ItemID, 1);
        }

        FSlotItemInfo NewSlotItemInfo;
        NewSlotItemInfo.SlotID = InSlotID;
        NewSlotItemInfo.ItemID = InSkillID;
        NewSlotItemInfo.Count = 1;

        // 添加到购物车
        if(!ShoppingCartMgr.AddItemToCart(InSkillID, 1,InSlotID,EItemQuantityFrom::EquipmentSlot))
        {
            Log("添加到购物车失败!");
            return;
        }
        
        SelectedSkillID = InSkillID;
        EquipMgr.UnEquipToLocalSlot(InSlotID, 1);
        EquipMgr.EquipToLocalSlot(InSlotID, InSkillID, 1);
    }

    UFUNCTION()
    private void OnSkillSelectedDelay()
    {
        OnSkillSelectedEvent.Broadcast(SelectedSkillID, bIsUltimateSkill);
    }
}