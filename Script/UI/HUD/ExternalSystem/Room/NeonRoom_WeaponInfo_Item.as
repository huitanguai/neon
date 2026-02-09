class UNeonRoom_WeaponInfo_Item : UUserWidget
{
    UPROPERTY(BindWidget)
    private UButton BtnWeapon;
    UPROPERTY(BindWidget)
    private UButton BtnBullet;
    UPROPERTY(BindWidget)
    private UImage ImgIconWeapon;
    UPROPERTY(BindWidget)
    private UImage ImgIconBullet01;
    UPROPERTY(BindWidget)
    private UImage ImgIconBullet02;
    UPROPERTY(BindWidget)
    private UImage ImgIconBullet03;
    UPROPERTY(BindWidget)
    private UCommonTextBlock TxtNumBullet01;
    UPROPERTY(BindWidget)
    private UCommonTextBlock TxtNumBullet02;
    UPROPERTY(BindWidget)
    private UCommonTextBlock TxtNumBullet03;

    private UNeonRoomMgrSubSystem RoomMgr;
    private UNeonEquipmentSubsystem EquipSys;

    int32 SlotID;
    int32 BulletSlotID1;
    int32 BulletSlotID2;
    int32 BulletSlotID3;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        RoomMgr = UNeonClientSysMgr::Get().NeonRoomMgrSys;
        if(!IsValid(RoomMgr))
        {
            Log("[Room] UWeaponInfoItem::Construct RoomMgr Is InValid");
            return;
        }

        EquipSys = UNeonClientSysMgr::Get().NeonEquipmentSys;
        if(!IsValid(EquipSys))
        {
            Log("[Room] UWeaponInfoItem::Construct EquipSys Is InValid");
            return;
        }

    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        RoomMgr = nullptr;
        EquipSys = nullptr;
    }

    void SetData(int32 InItemID, bool InIsSmallWeapon, URoomMemberInfoObject InRoomMemberInfo = nullptr)
    {
        SlotID = InIsSmallWeapon ? EquipSys.SmallWeaponSlotID : EquipSys.HeavyWeaponSlotID;
        BulletSlotID1 = InIsSmallWeapon ? EquipSys.SmallWeaponBulletL1SlotID : EquipSys.HeavyWeaponBulletL1SlotID;
        BulletSlotID2 = InIsSmallWeapon ? EquipSys.SmallWeaponBulletL2SlotID : EquipSys.HeavyWeaponBulletL2SlotID;
        BulletSlotID3 = InIsSmallWeapon ? EquipSys.SmallWeaponBulletL3SlotID : EquipSys.HeavyWeaponBulletL3SlotID;

        SetSlotInfo(RoomMgr.GetSlotInfoBySlotID(InRoomMemberInfo, SlotID), ImgIconWeapon, nullptr);
        
        FSlotItemInfo BulletSlotInfo1 = RoomMgr.GetSlotInfoBySlotID(InRoomMemberInfo, BulletSlotID1);
        SetSlotInfo(BulletSlotInfo1, ImgIconBullet01, TxtNumBullet01);
        
        FSlotItemInfo BulletSlotInfo2 = RoomMgr.GetSlotInfoBySlotID(InRoomMemberInfo, BulletSlotID2);
        SetSlotInfo(BulletSlotInfo2, ImgIconBullet02, TxtNumBullet02);
        
        FSlotItemInfo BulletSlotInfo3 = RoomMgr.GetSlotInfoBySlotID(InRoomMemberInfo, BulletSlotID3);   
        SetSlotInfo(BulletSlotInfo3, ImgIconBullet03, TxtNumBullet03); 
    }

    private void SetSlotInfo(FSlotItemInfo InSlotItemInfo, UImage InImgIconType, UCommonTextBlock InTxtNumBullet)
    {
        Log(f"UWeaponInfoItem::SetSlotInfo SlotID: {InSlotItemInfo.SlotID}, ItemID: {InSlotItemInfo.ItemID}, Count: {InSlotItemInfo.Count}");
        FTableCfg_Item ItemCfg = EquipSys.GetItemCfgByItemID(InSlotItemInfo.ItemID);
        if(IsValid(InImgIconType))
        {
            if(InSlotItemInfo.SlotID == EquipSys.SmallWeaponSlotID || InSlotItemInfo.SlotID == EquipSys.HeavyWeaponSlotID)
                WidgetFunc::SetImageBrushByUIResID(InImgIconType, ItemCfg.SmallIcon);
            else
                WidgetFunc::SetImageBrushByUIResID(InImgIconType, SlotID == EquipSys.SmallWeaponSlotID ? n"T_Com_Icon_BulletType01" : n"T_Com_Icon_BulletType02");
        }
        if(IsValid(InTxtNumBullet))
            InTxtNumBullet.SetText(Text::Conv_IntToText(InSlotItemInfo.Count <= 0 ? 0 : InSlotItemInfo.Count));
    }
}