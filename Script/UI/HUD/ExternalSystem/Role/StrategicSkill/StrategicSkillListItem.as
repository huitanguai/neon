event void FStrategicSkillSelectEvent(int32 SkillID);

enum EStrategicSkillStatus
{
    None = 0,
    Locked = 1,
    UnEquip = 2,
    Equip = 3
}


class UStrategicSkillListItem : UUserWidget
{

    UPROPERTY(BindWidget) 
    private UButton BtnItem;
    UPROPERTY(BindWidget) 
    private UCanvasPanel FrameSelect;
    UPROPERTY(BindWidget) 
    private UImage ImgIconSkill;
    UPROPERTY(BindWidget) 
    private UCommonTextBlock TxtName;
    UPROPERTY(BindWidget) 
    private UCanvasPanel FrameLock;
    UPROPERTY(BindWidget) 
    private UCanvasPanel FrameEquip;

    private UNeonUltimateSubsystem UltimateMgr = nullptr;
    private UNeonEquipmentSubsystem EquipMgr = nullptr;
    private int32 SkillID = 0;
    private EStrategicSkillStatus SkillStatus;

    FStrategicSkillSelectEvent StrategicSkillSelectEvent;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        UltimateMgr = UNeonClientSysMgr::Get().NeonUltimateSys;
        if(!IsValid(UltimateMgr))
        {
            Log("UStrategicSkillListItem::Construct UltimateMgr is null");
            return;
        }

        EquipMgr = UNeonClientSysMgr::Get().NeonEquipmentSys;
        if(!IsValid(UltimateMgr))
        {
            Log("UStrategicSkillListItem::Construct EquipMgr is null");
            return;
        }

        BtnItem.OnClicked.AddUFunction(this, n"OnBtnItemClicked");

    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {

    }

    void SetData(int32 InSkillID)
    {
        SkillID = InSkillID;

        FNeonUltimateSkillData UltimateSkillCfg = DTConfigUtil::GetUltimateSkillCfgByID(InSkillID);
		if(UltimateSkillCfg.ID == 0)
		{
			Log(f"UStrategicSkillListItem::SetData Find UltimateSkillCfg Fail, SkillID:{InSkillID}");
			return;
		}

        FTableCfg_Item ItemCfg = DTConfigUtil::GetItemCfgByID(SkillID);

        ImgIconSkill.SetBrushFromSoftTexture(UltimateSkillCfg.SkillCommonData.SkillIcon);
        TxtName.SetText(ItemCfg.Name);

        int32 SlotID = EquipMgr.UltimateSkillSlotID;
        FSlotItemInfo SlotItemInfo = EquipMgr.GetLocalSlotItemInfoBySlotID(SlotID);
        if(SlotItemInfo.ItemID == SkillID && SlotItemInfo.SlotID == SlotID)    
        {
            SetSkillStaus(EStrategicSkillStatus::Equip);    //已装备大招
        }
        else
        {
            if(UltimateMgr.HasUltimateSkill(SkillID))
            {
                SetSkillStaus(EStrategicSkillStatus::UnEquip);   //拥有大招
            }
            else
            {
                SetSkillStaus(EStrategicSkillStatus::Locked);     //未拥有大招
            }
        }

    }

    private void SetSkillStaus(EStrategicSkillStatus InSkillStatus)
    {
        SkillStatus = InSkillStatus;

        if(SkillStatus == EStrategicSkillStatus::Locked)
        {
            ViewUtil::SetActive(FrameLock, true);
            ViewUtil::SetActive(FrameEquip, false);
        }
        else if(SkillStatus == EStrategicSkillStatus::UnEquip)
        {
            ViewUtil::SetActive(FrameLock, false);
            ViewUtil::SetActive(FrameEquip, false);
        }
        else if(SkillStatus == EStrategicSkillStatus::Equip)
        {
            ViewUtil::SetActive(FrameLock, false);
            ViewUtil::SetActive(FrameEquip, true);
        }
    }

    void SetItemSelected(bool InSelected)
    {
        ViewUtil::SetActive(FrameSelect, InSelected);
    }

    UFUNCTION()
    void OnBtnItemClicked()
    {
        StrategicSkillSelectEvent.Broadcast(SkillID);
    }

};