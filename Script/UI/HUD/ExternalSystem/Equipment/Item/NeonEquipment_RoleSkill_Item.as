event void FRoleSkillItemClickEvent(UWidget InWidget);

class UNeonEquipment_RoleSkill_Item : UUserWidget
{
    UPROPERTY(BindWidget)
    private UButton BtnEnter;

    private UNeonEquipmentSubsystem EquipMgr;

	//角色数据子系统
    private UNeonCharDataSubSystem CharDataSys;

	int32 SkillID = 0;
	bool bIsUltimateSkill = false;
	FText SkillType;

	FRoleSkillItemClickEvent OnRoleSkillItemClickEvent;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        BtnEnter.OnClicked.AddUFunction(this, n"OnBtnEnterClick");

        EquipMgr = UNeonClientSysMgr::Get().NeonEquipmentSys;
		CharDataSys = UNeonClientSysMgr::Get().NeonCharDataSys;
		if(!IsValid(EquipMgr))
        {
            Log("UNeonEquipment_RoleSkill_Item::Construct EquipMgr is null");
        }
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        BtnEnter.OnClicked.Unbind(this, n"OnBtnEnterClick");
        
        EquipMgr = nullptr;
    }

    UFUNCTION()
    private void OnBtnEnterClick()
    {
        OnRoleSkillItemClickEvent.Broadcast(this);
    }

    void SetData(int32 InSkillID, bool InIsUltimateSkill, FText InSkillType)
    {
		UDTAccessSystem DTMgr = UDTAccessSystem::Get();
		if(!IsValid(DTMgr))
		{
			Log("UNeonRoomMgrSubSystem::OnPostInit DTMgr Is InValid");
			return;
		}

		UNeonUltimateSubsystem UltimateMgr = UNeonClientSysMgr::Get().NeonUltimateSys;
		if(!IsValid(UltimateMgr))
		{
			Log("UNeonEquipment_RoleSkill_Item::SetData UltimateMgr is null");
			return;
		}

        if (InSkillID > 0)
		{
			auto ShopDataSys = UNeonClientSysMgr::Get().ShopDataSys;
			auto CurShopCfgID = ShopDataSys.DefaultShopCfgID;

			SkillID = InSkillID;
			bIsUltimateSkill = InIsUltimateSkill;
			SkillType = InSkillType;

			SetVisibility(ESlateVisibility::SelfHitTestInvisible);
			FTableCfg_Item ItemCfg = DTConfigUtil::GetItemCfgByID(InSkillID); // 大招及普通技能的名称及描述写在物品表中。

			if (InIsUltimateSkill)
			{
				
				FNeonUltimateSkillData UltimateSkillCfg = DTConfigUtil::GetUltimateSkillCfgByID(InSkillID);
				if(UltimateSkillCfg.ID == 0)
				{
					Log(f"UNeonEquipment_RoleSkill_Item::SetData Find UltimateSkillCfg Fail, SkillID:{InSkillID}");
					return;
				}

				if(UltimateMgr.HasUltimateSkill(InSkillID))
				{
					SetSkillInfo(ItemCfg.Name, SkillType, ItemCfg.DetailedDesc, UltimateSkillCfg.SkillCommonData.SkillIcon, UltimateSkillCfg.SkillCooldown);
				}	
				else
				{
					auto GoodsID = ShopDataSys.GetItemGoodsIDInShop(UltimateSkillCfg.ID);
					FTableCfg_ShopItem ShopItem = DTConfigUtil::GetShopItemCfgByGoodsID(GoodsID);
					if(ShopItem.ID == 0)
					{
						Log(f"UNeonEquipment_RoleSkill_Item::SetData Find ShopItem Fail, GoodsID:{GoodsID}");
						return;
					}

					SetSkillInfo(ItemCfg.Name, SkillType, ItemCfg.DetailedDesc, UltimateSkillCfg.SkillCommonData.SkillIcon, UltimateSkillCfg.SkillCooldown, ShopItem.Price);
				}
					
			}
			else
			{
				auto SkillCfg = DTConfigUtil::GetNormalSkillCfgByID(InSkillID);

				SetSkillInfo(ItemCfg.Name, SkillType, ItemCfg.DetailedDesc, SkillCfg.SkillCommonData.SkillIcon);
			}

			FSlotItemInfo SlotItemInfo = EquipMgr.GetAllSlotItemInfoBySlotID(bIsUltimateSkill ? EquipMgr.UltimateSkillSlotID : EquipMgr.CharacterSkillQSlotID);
			
			UCanvasPanel FrameSelect = Cast<UCanvasPanel>(FindChildWidget(n"FrameSelect"));
			if(IsValid(FrameSelect))
				ViewUtil::SetActive(FrameSelect, SlotItemInfo.ItemID == SkillID);
		}
		else
		{
			SetVisibility(ESlateVisibility::Collapsed);
		}
    }

    private void SetSkillInfo(FText InSkillName, FText InSkillType, FText InSkillDesc, TSoftObjectPtr<UTexture2D> InSkillIcon, int32 InCD = 0, int32 InPrice = 0)
	{
		auto TxtSkillName = Cast<UTextBlock>(FindChildWidget(n"TxtSkillName"));
		if(IsValid(TxtSkillName))
			TxtSkillName.SetText(InSkillName);

		auto TxtSkillDesc = Cast<UTextBlock>(FindChildWidget(n"TxtSkillInfo"));
		if(IsValid(TxtSkillDesc))
			TxtSkillDesc.SetText(InSkillDesc);	

		auto ImgSkillIcon = Cast<UImage>(FindChildWidget(n"ImgIconSkill"));
		if(IsValid(ImgSkillIcon))
			ImgSkillIcon.SetBrushFromSoftTexture(InSkillIcon);

		auto ImgQuality = Cast<UImage>(FindChildWidget(n"ImgQuality"));
		if(IsValid(ImgQuality))
		{
			FTableCfg_Item ItemCfg = DTConfigUtil::GetItemCfgByID(SkillID);
			FLinearColor ItemQuality = BagUtil::GetItemQuality(ItemCfg.Quality,1);
			ImgQuality.SetColorAndOpacity(ItemQuality);
		}

		auto FrameCD = Cast<UCanvasPanel>(FindChildWidget(n"FrameCD"));
		if(IsValid(FrameCD))
		{
			ViewUtil::SetActive(FrameCD, InCD > 0);
			if(InCD > 0)
			{
				auto TxtSkilCD = Cast<UTextBlock>(FindChildWidget(n"TxtSkilCD"));
				if(IsValid(TxtSkilCD))
					TxtSkilCD.SetText(Text::Conv_StringToText("" + InCD + "s"));
			}
		}
		

		auto HBoxPrice = Cast<UHorizontalBox>(FindChildWidget(n"HBoxPrice"));
		if(IsValid(HBoxPrice))
		{
			ViewUtil::SetActive(HBoxPrice, InPrice > 0);
			if(InPrice > 0)
			{
				auto TxtPrice = Cast<UTextBlock>(FindChildWidget(n"TxtPrice"));
				if(IsValid(TxtPrice))
					TxtPrice.SetText(Text::Conv_IntToText(InPrice));
			}
		}
		
	}

}