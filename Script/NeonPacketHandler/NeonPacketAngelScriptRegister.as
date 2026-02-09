// 自动生成，请勿修改！

UCLASS(Abstract)
class UNeonMsgPacketFactoryBase : UObject
{
    UFUNCTION(BlueprintEvent)
    UNeonBasePacketHandler Create(UObject outer){ return nullptr; }
}

class UNeonCSChatChannelMsgRspPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, UCSChatChannelMsgRspAngelScriptHandler); 
    }
}

class UNeonCSChatSetWorldChannelRspPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, UCSChatSetWorldChannelRspAngelScriptHandler); 
    }
}

class UNeonCSChatFriendMsgListRspPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, UCSChatFriendMsgListRspAngelScriptHandler); 
    }
}

class UNeonCSChatFriendMsgReadRspPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, UCSChatFriendMsgReadRspAngelScriptHandler); 
    }
}

class UNeonCSChatNewFriendMsgRspPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, UCSChatNewFriendMsgRspAngelScriptHandler); 
    }
}

class UNeonCSChatChannelMsgNtfPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, UCSChatChannelMsgNtfAngelScriptHandler); 
    }
}

class UNeonS2CReqStartDSMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CReqStartDSMsgAngelScriptHandler); 
    }
}

class UNeonS2CReqStopDSMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CReqStopDSMsgAngelScriptHandler); 
    }
}

class UNeonS2CReqDSListMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CReqDSListMsgAngelScriptHandler); 
    }
}

class UNeonS2CReqMatchMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CReqMatchMsgAngelScriptHandler); 
    }
}

class UNeonS2CNtyGameBeginMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CNtyGameBeginMsgAngelScriptHandler); 
    }
}

class UNeonS2CDSNtyPullUpMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CDSNtyPullUpMsgAngelScriptHandler); 
    }
}

class UNeonS2CNtyMemberInfoChangeMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CNtyMemberInfoChangeMsgAngelScriptHandler); 
    }
}

class UNeonS2CDSNtyJoinMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CDSNtyJoinMsgAngelScriptHandler); 
    }
}

class UNeonS2CDSNtyLeaveMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CDSNtyLeaveMsgAngelScriptHandler); 
    }
}

class UNeonS2CDSNtyExitMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CDSNtyExitMsgAngelScriptHandler); 
    }
}

class UNeonS2CDSNtyHeartBeatMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CDSNtyHeartBeatMsgAngelScriptHandler); 
    }
}

class UNeonS2CDSQueryEquipMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CDSQueryEquipMsgAngelScriptHandler); 
    }
}

class UNeonS2CDSNtyReadyMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CDSNtyReadyMsgAngelScriptHandler); 
    }
}

class UNeonS2CDSNtySettlementMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CDSNtySettlementMsgAngelScriptHandler); 
    }
}

class UNeonS2CGSNtyCommandMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CGSNtyCommandMsgAngelScriptHandler); 
    }
}

class UNeonS2CNtyKickOutMemberMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CNtyKickOutMemberMsgAngelScriptHandler); 
    }
}

class UNeonS2CDSLogBIReportMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CDSLogBIReportMsgAngelScriptHandler); 
    }
}

class UNeonCSDSATaskUnitProgressUpdateRspPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, UCSDSATaskUnitProgressUpdateRspAngelScriptHandler); 
    }
}

class UNeonCSDSATaskUnitFinishRspPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, UCSDSATaskUnitFinishRspAngelScriptHandler); 
    }
}

class UNeonCSFriendQueryDataRspPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, UCSFriendQueryDataRspAngelScriptHandler); 
    }
}

class UNeonCSFriendQueryApplyInfoRspPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, UCSFriendQueryApplyInfoRspAngelScriptHandler); 
    }
}

class UNeonCSFriendApplyAddRspPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, UCSFriendApplyAddRspAngelScriptHandler); 
    }
}

class UNeonCSFriendApplyAddNtfPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, UCSFriendApplyAddNtfAngelScriptHandler); 
    }
}

class UNeonCSFriendRemoveRspPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, UCSFriendRemoveRspAngelScriptHandler); 
    }
}

class UNeonCSFriendReplyRspPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, UCSFriendReplyRspAngelScriptHandler); 
    }
}

class UNeonCSFriendChangeNtfPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, UCSFriendChangeNtfAngelScriptHandler); 
    }
}

class UNeonCSFriendInviteRoomRspPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, UCSFriendInviteRoomRspAngelScriptHandler); 
    }
}

class UNeonCSFriendInviteRoomNtfPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, UCSFriendInviteRoomNtfAngelScriptHandler); 
    }
}

class UNeonCSFriendReplyRoomRspPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, UCSFriendReplyRoomRspAngelScriptHandler); 
    }
}

class UNeonCSFriendReplyRoomNtfPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, UCSFriendReplyRoomNtfAngelScriptHandler); 
    }
}

class UNeonCSFriendQueryFriendRoomRspPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, UCSFriendQueryFriendRoomRspAngelScriptHandler); 
    }
}

class UNeonCSFriendStatusNtfPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, UCSFriendStatusNtfAngelScriptHandler); 
    }
}

class UNeonS2CInventoryItemListReadMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CInventoryItemListReadMsgAngelScriptHandler); 
    }
}

class UNeonS2CInventoryItemListNotifyPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CInventoryItemListNotifyAngelScriptHandler); 
    }
}

class UNeonS2CInventoryItemMoveMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CInventoryItemMoveMsgAngelScriptHandler); 
    }
}

class UNeonS2CInventorySortMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CInventorySortMsgAngelScriptHandler); 
    }
}

class UNeonS2CSellItemFromDepotByPosMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CSellItemFromDepotByPosMsgAngelScriptHandler); 
    }
}

class UNeonS2CInventoryBatchSellItemMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CInventoryBatchSellItemMsgAngelScriptHandler); 
    }
}

class UNeonCSCraftItemListRspPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, UCSCraftItemListRspAngelScriptHandler); 
    }
}

class UNeonCSCraftUnlockRspPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, UCSCraftUnlockRspAngelScriptHandler); 
    }
}

class UNeonCSCraftItemRspPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, UCSCraftItemRspAngelScriptHandler); 
    }
}

class UNeonCSRecycleItemRspPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, UCSRecycleItemRspAngelScriptHandler); 
    }
}

class UNeonCSRepairItemRspPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, UCSRepairItemRspAngelScriptHandler); 
    }
}

class UNeonS2CTestPbMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CTestPbMsgAngelScriptHandler); 
    }
}

class UNeonS2CAccountLoginMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CAccountLoginMsgAngelScriptHandler); 
    }
}

class UNeonS2CInternalAccountLoginMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CInternalAccountLoginMsgAngelScriptHandler); 
    }
}

class UNeonS2CCreateAccountRoleMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CCreateAccountRoleMsgAngelScriptHandler); 
    }
}

class UNeonS2CModifyPlayerNameMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CModifyPlayerNameMsgAngelScriptHandler); 
    }
}

class UNeonS2CHeartbeatMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CHeartbeatMsgAngelScriptHandler); 
    }
}

class UNeonS2CFinishSyncRoleInitDataMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CFinishSyncRoleInitDataMsgAngelScriptHandler); 
    }
}

class UNeonS2CCharacterSelectMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CCharacterSelectMsgAngelScriptHandler); 
    }
}

class UNeonS2CServerCheatMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CServerCheatMsgAngelScriptHandler); 
    }
}

class UNeonS2CReconnectLoginMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CReconnectLoginMsgAngelScriptHandler); 
    }
}

class UNeonS2CNotifyLogoutMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CNotifyLogoutMsgAngelScriptHandler); 
    }
}

class UNeonCSRoleSearchRspPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, UCSRoleSearchRspAngelScriptHandler); 
    }
}

class UNeonCSRoleSetNewbieMarkRspPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, UCSRoleSetNewbieMarkRspAngelScriptHandler); 
    }
}

class UNeonCSQueryCharacterListRspPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, UCSQueryCharacterListRspAngelScriptHandler); 
    }
}

class UNeonCSEquipCharacterSkillRspPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, UCSEquipCharacterSkillRspAngelScriptHandler); 
    }
}

class UNeonCSRoleBattleRecordListRspPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, UCSRoleBattleRecordListRspAngelScriptHandler); 
    }
}

class UNeonCSRoleBattleRecordNtfPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, UCSRoleBattleRecordNtfAngelScriptHandler); 
    }
}

class UNeonCSQueryTalentListRspPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, UCSQueryTalentListRspAngelScriptHandler); 
    }
}

class UNeonCSUpgradeTalentRspPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, UCSUpgradeTalentRspAngelScriptHandler); 
    }
}

class UNeonS2CQueryRoomListMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CQueryRoomListMsgAngelScriptHandler); 
    }
}

class UNeonS2CCreateRoomMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CCreateRoomMsgAngelScriptHandler); 
    }
}

class UNeonS2CJoinRoomMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CJoinRoomMsgAngelScriptHandler); 
    }
}

class UNeonS2CModifueRoomMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CModifueRoomMsgAngelScriptHandler); 
    }
}

class UNeonS2CNotifyModifueRoomMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CNotifyModifueRoomMsgAngelScriptHandler); 
    }
}

class UNeonS2CNotifyRoomMemberMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CNotifyRoomMemberMsgAngelScriptHandler); 
    }
}

class UNeonS2CLeaveRoomMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CLeaveRoomMsgAngelScriptHandler); 
    }
}

class UNeonS2CRoomReadyMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CRoomReadyMsgAngelScriptHandler); 
    }
}

class UNeonS2CRoomStartMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CRoomStartMsgAngelScriptHandler); 
    }
}

class UNeonS2CNotifyRoomStartMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CNotifyRoomStartMsgAngelScriptHandler); 
    }
}

class UNeonS2COpenGameMidwayMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2COpenGameMidwayMsgAngelScriptHandler); 
    }
}

class UNeonS2CQueryRoomMemberMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CQueryRoomMemberMsgAngelScriptHandler); 
    }
}

class UNeonS2CCommandMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CCommandMsgAngelScriptHandler); 
    }
}

class UNeonS2CNotifyRoomDsAbnormalExitMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CNotifyRoomDsAbnormalExitMsgAngelScriptHandler); 
    }
}

class UNeonS2CPreRoomSelectMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CPreRoomSelectMsgAngelScriptHandler); 
    }
}

class UNeonS2CQueryPlayModeCfgMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CQueryPlayModeCfgMsgAngelScriptHandler); 
    }
}

class UNeonCSReportPcgStepRspPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, UCSReportPcgStepRspAngelScriptHandler); 
    }
}

class UNeonS2CShopPurchaseRecordListReadMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CShopPurchaseRecordListReadMsgAngelScriptHandler); 
    }
}

class UNeonS2CShopItemPurchaseMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CShopItemPurchaseMsgAngelScriptHandler); 
    }
}

class UNeonS2CShopBatchItemPurchaseMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CShopBatchItemPurchaseMsgAngelScriptHandler); 
    }
}

class UNeonS2CShopGoodsShelvesOffListReadMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CShopGoodsShelvesOffListReadMsgAngelScriptHandler); 
    }
}

class UNeonS2CSlotListReadMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CSlotListReadMsgAngelScriptHandler); 
    }
}

class UNeonS2CSlotEquipMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CSlotEquipMsgAngelScriptHandler); 
    }
}

class UNeonS2CSlotUnequipMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CSlotUnequipMsgAngelScriptHandler); 
    }
}

class UNeonS2CSlotListNotifyMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CSlotListNotifyMsgAngelScriptHandler); 
    }
}

class UNeonS2CSlotBatchEquipMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CSlotBatchEquipMsgAngelScriptHandler); 
    }
}

class UNeonCSStrategicSkillListRspPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, UCSStrategicSkillListRspAngelScriptHandler); 
    }
}

class UNeonCSStrategicSkillUnlockRspPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, UCSStrategicSkillUnlockRspAngelScriptHandler); 
    }
}

class UNeonCSStrategicSkillListNtfPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, UCSStrategicSkillListNtfAngelScriptHandler); 
    }
}

class UNeonS2CTaskListReadMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CTaskListReadMsgAngelScriptHandler); 
    }
}

class UNeonS2CTaskFinishMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CTaskFinishMsgAngelScriptHandler); 
    }
}

class UNeonS2CTaskRewardMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CTaskRewardMsgAngelScriptHandler); 
    }
}

class UNeonS2CTaskActivateNotifyPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CTaskActivateNotifyAngelScriptHandler); 
    }
}

class UNeonS2CTaskProgressUpdateMsgPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, US2CTaskProgressUpdateMsgAngelScriptHandler); 
    }
}

class UNeonCSTaskListReadRspPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, UCSTaskListReadRspAngelScriptHandler); 
    }
}

class UNeonCSTaskAcceptRspPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, UCSTaskAcceptRspAngelScriptHandler); 
    }
}

class UNeonCSTaskRewardRspPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, UCSTaskRewardRspAngelScriptHandler); 
    }
}

class UNeonCSTaskUpdateNtfPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, UCSTaskUpdateNtfAngelScriptHandler); 
    }
}

class UNeonCSTaskUnitFinishRspPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, UCSTaskUnitFinishRspAngelScriptHandler); 
    }
}

class UNeonCSTraceSysRspPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, UCSTraceSysRspAngelScriptHandler); 
    }
}

class UNeonCSTraceSettingRspPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, UCSTraceSettingRspAngelScriptHandler); 
    }
}

class UNeonCSTraceCancelRspPacketFactory : UNeonMsgPacketFactoryBase
{
    UFUNCTION(BlueprintOverride)
    UNeonBasePacketHandler Create(UObject outer) 
    { 
        return NewObject(outer, UCSTraceCancelRspAngelScriptHandler); 
    }
}

class UNeonPacketHandlerDispatch : UObject
{
    TMap<int32, UNeonMsgPacketFactoryBase> HandlerMap;

    UNeonPacketHandlerDispatch()
    {
        RegisterHandlers();
    }

    UFUNCTION()
    void RegisterHandlers()
    {
        HandlerMap.Add(UProtoMsgId::MSG_ID_CSChatChannelMsgRsp(), UNeonCSChatChannelMsgRspPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_CSChatSetWorldChannelRsp(), UNeonCSChatSetWorldChannelRspPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_CSChatFriendMsgListRsp(), UNeonCSChatFriendMsgListRspPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_CSChatFriendMsgReadRsp(), UNeonCSChatFriendMsgReadRspPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_CSChatNewFriendMsgRsp(), UNeonCSChatNewFriendMsgRspPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_CSChatChannelMsgNtf(), UNeonCSChatChannelMsgNtfPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CReqStartDSMsg(), UNeonS2CReqStartDSMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CReqStopDSMsg(), UNeonS2CReqStopDSMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CReqDSListMsg(), UNeonS2CReqDSListMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CReqMatchMsg(), UNeonS2CReqMatchMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CNtyGameBeginMsg(), UNeonS2CNtyGameBeginMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CDSNtyPullUpMsg(), UNeonS2CDSNtyPullUpMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CNtyMemberInfoChangeMsg(), UNeonS2CNtyMemberInfoChangeMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CDSNtyJoinMsg(), UNeonS2CDSNtyJoinMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CDSNtyLeaveMsg(), UNeonS2CDSNtyLeaveMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CDSNtyExitMsg(), UNeonS2CDSNtyExitMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CDSNtyHeartBeatMsg(), UNeonS2CDSNtyHeartBeatMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CDSQueryEquipMsg(), UNeonS2CDSQueryEquipMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CDSNtyReadyMsg(), UNeonS2CDSNtyReadyMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CDSNtySettlementMsg(), UNeonS2CDSNtySettlementMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CGSNtyCommandMsg(), UNeonS2CGSNtyCommandMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CNtyKickOutMemberMsg(), UNeonS2CNtyKickOutMemberMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CDSLogBIReportMsg(), UNeonS2CDSLogBIReportMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_CSDSATaskUnitProgressUpdateRsp(), UNeonCSDSATaskUnitProgressUpdateRspPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_CSDSATaskUnitFinishRsp(), UNeonCSDSATaskUnitFinishRspPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_CSFriendQueryDataRsp(), UNeonCSFriendQueryDataRspPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_CSFriendQueryApplyInfoRsp(), UNeonCSFriendQueryApplyInfoRspPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_CSFriendApplyAddRsp(), UNeonCSFriendApplyAddRspPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_CSFriendApplyAddNtf(), UNeonCSFriendApplyAddNtfPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_CSFriendRemoveRsp(), UNeonCSFriendRemoveRspPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_CSFriendReplyRsp(), UNeonCSFriendReplyRspPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_CSFriendChangeNtf(), UNeonCSFriendChangeNtfPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_CSFriendInviteRoomRsp(), UNeonCSFriendInviteRoomRspPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_CSFriendInviteRoomNtf(), UNeonCSFriendInviteRoomNtfPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_CSFriendReplyRoomRsp(), UNeonCSFriendReplyRoomRspPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_CSFriendReplyRoomNtf(), UNeonCSFriendReplyRoomNtfPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_CSFriendQueryFriendRoomRsp(), UNeonCSFriendQueryFriendRoomRspPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_CSFriendStatusNtf(), UNeonCSFriendStatusNtfPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CInventoryItemListReadMsg(), UNeonS2CInventoryItemListReadMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CInventoryItemListNotify(), UNeonS2CInventoryItemListNotifyPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CInventoryItemMoveMsg(), UNeonS2CInventoryItemMoveMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CInventorySortMsg(), UNeonS2CInventorySortMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CSellItemFromDepotByPosMsg(), UNeonS2CSellItemFromDepotByPosMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CInventoryBatchSellItemMsg(), UNeonS2CInventoryBatchSellItemMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_CSCraftItemListRsp(), UNeonCSCraftItemListRspPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_CSCraftUnlockRsp(), UNeonCSCraftUnlockRspPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_CSCraftItemRsp(), UNeonCSCraftItemRspPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_CSRecycleItemRsp(), UNeonCSRecycleItemRspPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_CSRepairItemRsp(), UNeonCSRepairItemRspPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CTestPbMsg(), UNeonS2CTestPbMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CAccountLoginMsg(), UNeonS2CAccountLoginMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CInternalAccountLoginMsg(), UNeonS2CInternalAccountLoginMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CCreateAccountRoleMsg(), UNeonS2CCreateAccountRoleMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CModifyPlayerNameMsg(), UNeonS2CModifyPlayerNameMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CHeartbeatMsg(), UNeonS2CHeartbeatMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CFinishSyncRoleInitDataMsg(), UNeonS2CFinishSyncRoleInitDataMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CCharacterSelectMsg(), UNeonS2CCharacterSelectMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CServerCheatMsg(), UNeonS2CServerCheatMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CReconnectLoginMsg(), UNeonS2CReconnectLoginMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CNotifyLogoutMsg(), UNeonS2CNotifyLogoutMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_CSRoleSearchRsp(), UNeonCSRoleSearchRspPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_CSRoleSetNewbieMarkRsp(), UNeonCSRoleSetNewbieMarkRspPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_CSQueryCharacterListRsp(), UNeonCSQueryCharacterListRspPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_CSEquipCharacterSkillRsp(), UNeonCSEquipCharacterSkillRspPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_CSRoleBattleRecordListRsp(), UNeonCSRoleBattleRecordListRspPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_CSRoleBattleRecordNtf(), UNeonCSRoleBattleRecordNtfPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_CSQueryTalentListRsp(), UNeonCSQueryTalentListRspPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_CSUpgradeTalentRsp(), UNeonCSUpgradeTalentRspPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CQueryRoomListMsg(), UNeonS2CQueryRoomListMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CCreateRoomMsg(), UNeonS2CCreateRoomMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CJoinRoomMsg(), UNeonS2CJoinRoomMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CModifueRoomMsg(), UNeonS2CModifueRoomMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CNotifyModifueRoomMsg(), UNeonS2CNotifyModifueRoomMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CNotifyRoomMemberMsg(), UNeonS2CNotifyRoomMemberMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CLeaveRoomMsg(), UNeonS2CLeaveRoomMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CRoomReadyMsg(), UNeonS2CRoomReadyMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CRoomStartMsg(), UNeonS2CRoomStartMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CNotifyRoomStartMsg(), UNeonS2CNotifyRoomStartMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2COpenGameMidwayMsg(), UNeonS2COpenGameMidwayMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CQueryRoomMemberMsg(), UNeonS2CQueryRoomMemberMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CCommandMsg(), UNeonS2CCommandMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CNotifyRoomDsAbnormalExitMsg(), UNeonS2CNotifyRoomDsAbnormalExitMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CPreRoomSelectMsg(), UNeonS2CPreRoomSelectMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CQueryPlayModeCfgMsg(), UNeonS2CQueryPlayModeCfgMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_CSReportPcgStepRsp(), UNeonCSReportPcgStepRspPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CShopPurchaseRecordListReadMsg(), UNeonS2CShopPurchaseRecordListReadMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CShopItemPurchaseMsg(), UNeonS2CShopItemPurchaseMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CShopBatchItemPurchaseMsg(), UNeonS2CShopBatchItemPurchaseMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CShopGoodsShelvesOffListReadMsg(), UNeonS2CShopGoodsShelvesOffListReadMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CSlotListReadMsg(), UNeonS2CSlotListReadMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CSlotEquipMsg(), UNeonS2CSlotEquipMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CSlotUnequipMsg(), UNeonS2CSlotUnequipMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CSlotListNotifyMsg(), UNeonS2CSlotListNotifyMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CSlotBatchEquipMsg(), UNeonS2CSlotBatchEquipMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_CSStrategicSkillListRsp(), UNeonCSStrategicSkillListRspPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_CSStrategicSkillUnlockRsp(), UNeonCSStrategicSkillUnlockRspPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_CSStrategicSkillListNtf(), UNeonCSStrategicSkillListNtfPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CTaskListReadMsg(), UNeonS2CTaskListReadMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CTaskFinishMsg(), UNeonS2CTaskFinishMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CTaskRewardMsg(), UNeonS2CTaskRewardMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CTaskActivateNotify(), UNeonS2CTaskActivateNotifyPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_S2CTaskProgressUpdateMsg(), UNeonS2CTaskProgressUpdateMsgPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_CSTaskListReadRsp(), UNeonCSTaskListReadRspPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_CSTaskAcceptRsp(), UNeonCSTaskAcceptRspPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_CSTaskRewardRsp(), UNeonCSTaskRewardRspPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_CSTaskUpdateNtf(), UNeonCSTaskUpdateNtfPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_CSTaskUnitFinishRsp(), UNeonCSTaskUnitFinishRspPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_CSTraceSysRsp(), UNeonCSTraceSysRspPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_CSTraceSettingRsp(), UNeonCSTraceSettingRspPacketFactory());
        HandlerMap.Add(UProtoMsgId::MSG_ID_CSTraceCancelRsp(), UNeonCSTraceCancelRspPacketFactory());
    }

    UNeonBasePacketHandler Dispatch(int32 MsgId, UObject outer)
    {
        UNeonMsgPacketFactoryBase handler;
        if(!HandlerMap.Find(MsgId, handler))
        {
            Log("UNeonPacketHandlerDispatch, Packet Handler Not Found! MsgId = " + MsgId);
            return nullptr;
        }
        return handler.Create(outer);
    }
}
