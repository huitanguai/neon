
class URoomMemberDetailInfo : UUserWidget
{
    UPROPERTY(BindWidget)
    UCommonTextBlock TxtPlayerName;
    UPROPERTY(BindWidget)
    UCommonTextBlock TxtReady;
    UPROPERTY(BindWidget)
    UNeonRoom_WeaponInfo_Item WBPWeaponInfo1;
    UPROPERTY(BindWidget)
    UNeonRoom_WeaponInfo_Item WBPWeaponInfo2;
    UPROPERTY(BindWidget)
    UCanvasPanel FrameUnready;
    UPROPERTY(BindWidget)
    UCanvasPanel FrameReady;
    UPROPERTY(BindWidget)
    UButton BtnSkill01;
    UPROPERTY(BindWidget)
    UButton BtnSkill02;
    UPROPERTY(BindWidget)
    UButton BtnSkill03;
    UPROPERTY(BindWidget)
    UImage ImgIconSkill01;
    UPROPERTY(BindWidget)
    UImage ImgIconSkill02;
    UPROPERTY(BindWidget)
    UImage ImgIconSkill03;

    UPROPERTY(BindWidget)
    UImage ImgPoorNetwork;

    private UNeonRoomMgrSubSystem RoomMgr;
    private UNeonEquipmentSubsystem EquipSys;
    private UNeonCharDataSubSystem CharDataSys;

    URoomMemberInfoObject RoomMemberInfo;
    URoomInfoObject RoomInfo;

    bool bIsLocalPlayerMember = false;
    bool bIsRoomOwnerMember = false;
    bool bIsPlaying = false;
    int32 MemberStatus = 0;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        RoomMgr = UNeonClientSysMgr::Get().NeonRoomMgrSys;
        if(!IsValid(RoomMgr))
        {
            Log("[Room] URoomTeamMemberItem::Construct RoomMgr Is InValid");
            return;
        }

        EquipSys = UNeonClientSysMgr::Get().NeonEquipmentSys;
        if(!IsValid(EquipSys))
        {
            Log("[Room] URoomTeamMemberItem::Construct EquipSys Is InValid");
            return;
        }

        CharDataSys = UNeonClientSysMgr::Get().NeonCharDataSys;
        if(!IsValid(CharDataSys))
        {
            Log("[Room] URoomTeamMemberItem::Construct CharDataSys Is InValid");
            return;
        }
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        RoomMgr = nullptr;
        EquipSys = nullptr;
        CharDataSys = nullptr;
    }

    void SetData(URoomInfoObject InRoomInfo, URoomMemberInfoObject InRoomMemberInfo)
    {
        RoomInfo = InRoomInfo;
        RoomMemberInfo = InRoomMemberInfo;
        if(!RoomMgr.HasPlayer(RoomMemberInfo))
            return;

        int32 RoomStatus = RoomInfo.GetStatus();
        bIsLocalPlayerMember = RoomMgr.IsLocalPlayerMember(RoomMemberInfo);
        bIsRoomOwnerMember = RoomMgr.IsRoomOwnerMember(RoomInfo, RoomMemberInfo);
        bIsPlaying = RoomStatus == 2 || RoomStatus == 4;
        MemberStatus = InRoomMemberInfo.GetReadyStatus();

        TxtPlayerName.SetText(Text::Conv_StringToText(RoomMemberInfo.MutableRoleInfo().GetPlayerName()));
        ViewUtil::SetActive(FrameUnready, MemberStatus != 2);
        ViewUtil::SetActive(FrameReady, MemberStatus == 2);
        ImgPoorNetwork.SetVisibility(MemberStatus == 3 ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed); // 弱网状态
        UpdateWeaponSkillInfo();
    }

    void UpdateWeaponSkillInfo()
    {
        if(!RoomMgr.HasPlayer(RoomMemberInfo))
            return;

        FSlotItemInfo SlotItemInfo;

        SlotItemInfo = RoomMgr.GetSlotInfoBySlotID(RoomMemberInfo, EquipSys.SmallWeaponSlotID);
        WBPWeaponInfo1.SetData(SlotItemInfo.ItemID, true, RoomMemberInfo); 
        
        SlotItemInfo = RoomMgr.GetSlotInfoBySlotID(RoomMemberInfo, EquipSys.HeavyWeaponSlotID);
        WBPWeaponInfo2.SetData(SlotItemInfo.ItemID, false, RoomMemberInfo);

        SlotItemInfo = RoomMgr.GetSlotInfoBySlotID(RoomMemberInfo, EquipSys.UltimateSkillSlotID);
        ImgIconSkill03.SetBrushFromSoftTexture(DTConfigUtil::GetUltimateSkillCfgByID(SlotItemInfo.ItemID).SkillCommonData.SkillIcon);

        SlotItemInfo = RoomMgr.GetSlotInfoBySlotID(RoomMemberInfo, EquipSys.CharacterSkillQSlotID);
        ImgIconSkill01.SetBrushFromSoftTexture(DTConfigUtil::GetNormalSkillCfgByID(SlotItemInfo.ItemID).SkillCommonData.SkillIcon);

        FNeonHeroConfig HeroCfg = DTConfigUtil::GetHeroConfigByID(RoomMemberInfo.GetCharacterConfigID());
        int32 CoreSkillID = HeroCfg.CoreSkillID;
        ImgIconSkill02.SetBrushFromSoftTexture(DTConfigUtil::GetNormalSkillCfgByID(CoreSkillID).SkillCommonData.SkillIcon);
    }

    
}