#pragma once
// 自动生成，请勿修改！
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"

#include "ProtobufMesg/ProtoWrapper/Chat/CSChatChannelMsgRspObject.h"
#include "ProtobufMesg/ProtoWrapper/Chat/CSChatSetWorldChannelRspObject.h"
#include "ProtobufMesg/ProtoWrapper/Chat/CSChatFriendMsgListRspObject.h"
#include "ProtobufMesg/ProtoWrapper/Chat/CSChatFriendMsgReadRspObject.h"
#include "ProtobufMesg/ProtoWrapper/Chat/CSChatNewFriendMsgRspObject.h"
#include "ProtobufMesg/ProtoWrapper/Chat/CSChatChannelMsgNtfObject.h"
#include "ProtobufMesg/ProtoWrapper/Dedicated/S2CReqStartDSMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Dedicated/S2CReqStopDSMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Dedicated/S2CReqDSListMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Dedicated/S2CReqMatchMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Dedicated/S2CNtyGameBeginMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Dedicated/S2CDSNtyPullUpMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Dedicated/S2CNtyMemberInfoChangeMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Dedicated/S2CDSNtyJoinMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Dedicated/S2CDSNtyLeaveMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Dedicated/S2CDSNtyExitMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Dedicated/S2CDSNtyHeartBeatMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Dedicated/S2CDSQueryEquipMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Dedicated/S2CDSNtyReadyMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Dedicated/S2CDSNtySettlementMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Dedicated/S2CGSNtyCommandMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Dedicated/S2CNtyKickOutMemberMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Dedicated/S2CDSLogBIReportMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Dedicated/CSDSATaskUnitProgressUpdateRspObject.h"
#include "ProtobufMesg/ProtoWrapper/Dedicated/CSDSATaskUnitFinishRspObject.h"
#include "ProtobufMesg/ProtoWrapper/Friend/CSFriendQueryDataRspObject.h"
#include "ProtobufMesg/ProtoWrapper/Friend/CSFriendQueryApplyInfoRspObject.h"
#include "ProtobufMesg/ProtoWrapper/Friend/CSFriendApplyAddRspObject.h"
#include "ProtobufMesg/ProtoWrapper/Friend/CSFriendApplyAddNtfObject.h"
#include "ProtobufMesg/ProtoWrapper/Friend/CSFriendRemoveRspObject.h"
#include "ProtobufMesg/ProtoWrapper/Friend/CSFriendReplyRspObject.h"
#include "ProtobufMesg/ProtoWrapper/Friend/CSFriendChangeNtfObject.h"
#include "ProtobufMesg/ProtoWrapper/Friend/CSFriendInviteRoomRspObject.h"
#include "ProtobufMesg/ProtoWrapper/Friend/CSFriendInviteRoomNtfObject.h"
#include "ProtobufMesg/ProtoWrapper/Friend/CSFriendReplyRoomRspObject.h"
#include "ProtobufMesg/ProtoWrapper/Friend/CSFriendReplyRoomNtfObject.h"
#include "ProtobufMesg/ProtoWrapper/Friend/CSFriendQueryFriendRoomRspObject.h"
#include "ProtobufMesg/ProtoWrapper/Friend/CSFriendStatusNtfObject.h"
#include "ProtobufMesg/ProtoWrapper/Inventory/S2CInventoryItemListReadMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Inventory/S2CInventoryItemListNotifyObject.h"
#include "ProtobufMesg/ProtoWrapper/Inventory/S2CInventoryItemMoveMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Inventory/S2CInventorySortMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Inventory/S2CSellItemFromDepotByPosMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Inventory/S2CInventoryBatchSellItemMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Inventory/CSCraftItemListRspObject.h"
#include "ProtobufMesg/ProtoWrapper/Inventory/CSCraftUnlockRspObject.h"
#include "ProtobufMesg/ProtoWrapper/Inventory/CSCraftItemRspObject.h"
#include "ProtobufMesg/ProtoWrapper/Inventory/CSRecycleItemRspObject.h"
#include "ProtobufMesg/ProtoWrapper/Inventory/CSRepairItemRspObject.h"
#include "ProtobufMesg/ProtoWrapper/Login/S2CTestPbMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Login/S2CAccountLoginMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Login/S2CInternalAccountLoginMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Login/S2CCreateAccountRoleMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Login/S2CModifyPlayerNameMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Login/S2CHeartbeatMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Login/S2CFinishSyncRoleInitDataMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Login/S2CCharacterSelectMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Login/S2CServerCheatMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Login/S2CReconnectLoginMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Login/S2CNotifyLogoutMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Role/CSRoleSearchRspObject.h"
#include "ProtobufMesg/ProtoWrapper/Role/CSRoleSetNewbieMarkRspObject.h"
#include "ProtobufMesg/ProtoWrapper/Role/CSQueryCharacterListRspObject.h"
#include "ProtobufMesg/ProtoWrapper/Role/CSEquipCharacterSkillRspObject.h"
#include "ProtobufMesg/ProtoWrapper/Role/CSRoleBattleRecordListRspObject.h"
#include "ProtobufMesg/ProtoWrapper/Role/CSRoleBattleRecordNtfObject.h"
#include "ProtobufMesg/ProtoWrapper/Role/CSQueryTalentListRspObject.h"
#include "ProtobufMesg/ProtoWrapper/Role/CSUpgradeTalentRspObject.h"
#include "ProtobufMesg/ProtoWrapper/Room/S2CQueryRoomListMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Room/S2CCreateRoomMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Room/S2CJoinRoomMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Room/S2CModifueRoomMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Room/S2CNotifyModifueRoomMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Room/S2CNotifyRoomMemberMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Room/S2CLeaveRoomMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Room/S2CRoomReadyMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Room/S2CRoomStartMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Room/S2CNotifyRoomStartMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Room/S2COpenGameMidwayMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Room/S2CQueryRoomMemberMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Room/S2CCommandMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Room/S2CNotifyRoomDsAbnormalExitMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Room/S2CPreRoomSelectMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Room/S2CQueryPlayModeCfgMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Room/CSReportPcgStepRspObject.h"
#include "ProtobufMesg/ProtoWrapper/Shop/S2CShopPurchaseRecordListReadMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Shop/S2CShopItemPurchaseMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Shop/S2CShopBatchItemPurchaseMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Shop/S2CShopGoodsShelvesOffListReadMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Slotsystem/S2CSlotListReadMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Slotsystem/S2CSlotEquipMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Slotsystem/S2CSlotUnequipMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Slotsystem/S2CSlotListNotifyMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Slotsystem/S2CSlotBatchEquipMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Strategicskill/CSStrategicSkillListRspObject.h"
#include "ProtobufMesg/ProtoWrapper/Strategicskill/CSStrategicSkillUnlockRspObject.h"
#include "ProtobufMesg/ProtoWrapper/Strategicskill/CSStrategicSkillListNtfObject.h"
#include "ProtobufMesg/ProtoWrapper/Task/S2CTaskListReadMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Task/S2CTaskFinishMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Task/S2CTaskRewardMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Task/S2CTaskActivateNotifyObject.h"
#include "ProtobufMesg/ProtoWrapper/Task/S2CTaskProgressUpdateMsgObject.h"
#include "ProtobufMesg/ProtoWrapper/Task/CSTaskListReadRspObject.h"
#include "ProtobufMesg/ProtoWrapper/Task/CSTaskAcceptRspObject.h"
#include "ProtobufMesg/ProtoWrapper/Task/CSTaskRewardRspObject.h"
#include "ProtobufMesg/ProtoWrapper/Task/CSTaskUpdateNtfObject.h"
#include "ProtobufMesg/ProtoWrapper/Task/CSTaskUnitFinishRspObject.h"
#include "ProtobufMesg/ProtoWrapper/Trace/CSTraceSysRspObject.h"
#include "ProtobufMesg/ProtoWrapper/Trace/CSTraceSettingRspObject.h"
#include "ProtobufMesg/ProtoWrapper/Trace/CSTraceCancelRspObject.h"


using NeonProtobufWrapperFactoryFunction = std::function<UBaseProtobufMsgObject*()>;
inline TMap<PBMsg::MsgId, NeonProtobufWrapperFactoryFunction> NeonProtobufWrapperMap = {
    {PBMsg::MsgId::MSG_ID_CSChatChannelMsgRsp, []{ return NewObject<UCSChatChannelMsgRspObject>(); }},
    {PBMsg::MsgId::MSG_ID_CSChatSetWorldChannelRsp, []{ return NewObject<UCSChatSetWorldChannelRspObject>(); }},
    {PBMsg::MsgId::MSG_ID_CSChatFriendMsgListRsp, []{ return NewObject<UCSChatFriendMsgListRspObject>(); }},
    {PBMsg::MsgId::MSG_ID_CSChatFriendMsgReadRsp, []{ return NewObject<UCSChatFriendMsgReadRspObject>(); }},
    {PBMsg::MsgId::MSG_ID_CSChatNewFriendMsgRsp, []{ return NewObject<UCSChatNewFriendMsgRspObject>(); }},
    {PBMsg::MsgId::MSG_ID_CSChatChannelMsgNtf, []{ return NewObject<UCSChatChannelMsgNtfObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CReqStartDSMsg, []{ return NewObject<US2CReqStartDSMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CReqStopDSMsg, []{ return NewObject<US2CReqStopDSMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CReqDSListMsg, []{ return NewObject<US2CReqDSListMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CReqMatchMsg, []{ return NewObject<US2CReqMatchMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CNtyGameBeginMsg, []{ return NewObject<US2CNtyGameBeginMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CDSNtyPullUpMsg, []{ return NewObject<US2CDSNtyPullUpMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CNtyMemberInfoChangeMsg, []{ return NewObject<US2CNtyMemberInfoChangeMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CDSNtyJoinMsg, []{ return NewObject<US2CDSNtyJoinMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CDSNtyLeaveMsg, []{ return NewObject<US2CDSNtyLeaveMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CDSNtyExitMsg, []{ return NewObject<US2CDSNtyExitMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CDSNtyHeartBeatMsg, []{ return NewObject<US2CDSNtyHeartBeatMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CDSQueryEquipMsg, []{ return NewObject<US2CDSQueryEquipMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CDSNtyReadyMsg, []{ return NewObject<US2CDSNtyReadyMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CDSNtySettlementMsg, []{ return NewObject<US2CDSNtySettlementMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CGSNtyCommandMsg, []{ return NewObject<US2CGSNtyCommandMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CNtyKickOutMemberMsg, []{ return NewObject<US2CNtyKickOutMemberMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CDSLogBIReportMsg, []{ return NewObject<US2CDSLogBIReportMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_CSDSATaskUnitProgressUpdateRsp, []{ return NewObject<UCSDSATaskUnitProgressUpdateRspObject>(); }},
    {PBMsg::MsgId::MSG_ID_CSDSATaskUnitFinishRsp, []{ return NewObject<UCSDSATaskUnitFinishRspObject>(); }},
    {PBMsg::MsgId::MSG_ID_CSFriendQueryDataRsp, []{ return NewObject<UCSFriendQueryDataRspObject>(); }},
    {PBMsg::MsgId::MSG_ID_CSFriendQueryApplyInfoRsp, []{ return NewObject<UCSFriendQueryApplyInfoRspObject>(); }},
    {PBMsg::MsgId::MSG_ID_CSFriendApplyAddRsp, []{ return NewObject<UCSFriendApplyAddRspObject>(); }},
    {PBMsg::MsgId::MSG_ID_CSFriendApplyAddNtf, []{ return NewObject<UCSFriendApplyAddNtfObject>(); }},
    {PBMsg::MsgId::MSG_ID_CSFriendRemoveRsp, []{ return NewObject<UCSFriendRemoveRspObject>(); }},
    {PBMsg::MsgId::MSG_ID_CSFriendReplyRsp, []{ return NewObject<UCSFriendReplyRspObject>(); }},
    {PBMsg::MsgId::MSG_ID_CSFriendChangeNtf, []{ return NewObject<UCSFriendChangeNtfObject>(); }},
    {PBMsg::MsgId::MSG_ID_CSFriendInviteRoomRsp, []{ return NewObject<UCSFriendInviteRoomRspObject>(); }},
    {PBMsg::MsgId::MSG_ID_CSFriendInviteRoomNtf, []{ return NewObject<UCSFriendInviteRoomNtfObject>(); }},
    {PBMsg::MsgId::MSG_ID_CSFriendReplyRoomRsp, []{ return NewObject<UCSFriendReplyRoomRspObject>(); }},
    {PBMsg::MsgId::MSG_ID_CSFriendReplyRoomNtf, []{ return NewObject<UCSFriendReplyRoomNtfObject>(); }},
    {PBMsg::MsgId::MSG_ID_CSFriendQueryFriendRoomRsp, []{ return NewObject<UCSFriendQueryFriendRoomRspObject>(); }},
    {PBMsg::MsgId::MSG_ID_CSFriendStatusNtf, []{ return NewObject<UCSFriendStatusNtfObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CInventoryItemListReadMsg, []{ return NewObject<US2CInventoryItemListReadMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CInventoryItemListNotify, []{ return NewObject<US2CInventoryItemListNotifyObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CInventoryItemMoveMsg, []{ return NewObject<US2CInventoryItemMoveMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CInventorySortMsg, []{ return NewObject<US2CInventorySortMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CSellItemFromDepotByPosMsg, []{ return NewObject<US2CSellItemFromDepotByPosMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CInventoryBatchSellItemMsg, []{ return NewObject<US2CInventoryBatchSellItemMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_CSCraftItemListRsp, []{ return NewObject<UCSCraftItemListRspObject>(); }},
    {PBMsg::MsgId::MSG_ID_CSCraftUnlockRsp, []{ return NewObject<UCSCraftUnlockRspObject>(); }},
    {PBMsg::MsgId::MSG_ID_CSCraftItemRsp, []{ return NewObject<UCSCraftItemRspObject>(); }},
    {PBMsg::MsgId::MSG_ID_CSRecycleItemRsp, []{ return NewObject<UCSRecycleItemRspObject>(); }},
    {PBMsg::MsgId::MSG_ID_CSRepairItemRsp, []{ return NewObject<UCSRepairItemRspObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CTestPbMsg, []{ return NewObject<US2CTestPbMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CAccountLoginMsg, []{ return NewObject<US2CAccountLoginMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CInternalAccountLoginMsg, []{ return NewObject<US2CInternalAccountLoginMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CCreateAccountRoleMsg, []{ return NewObject<US2CCreateAccountRoleMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CModifyPlayerNameMsg, []{ return NewObject<US2CModifyPlayerNameMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CHeartbeatMsg, []{ return NewObject<US2CHeartbeatMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CFinishSyncRoleInitDataMsg, []{ return NewObject<US2CFinishSyncRoleInitDataMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CCharacterSelectMsg, []{ return NewObject<US2CCharacterSelectMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CServerCheatMsg, []{ return NewObject<US2CServerCheatMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CReconnectLoginMsg, []{ return NewObject<US2CReconnectLoginMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CNotifyLogoutMsg, []{ return NewObject<US2CNotifyLogoutMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_CSRoleSearchRsp, []{ return NewObject<UCSRoleSearchRspObject>(); }},
    {PBMsg::MsgId::MSG_ID_CSRoleSetNewbieMarkRsp, []{ return NewObject<UCSRoleSetNewbieMarkRspObject>(); }},
    {PBMsg::MsgId::MSG_ID_CSQueryCharacterListRsp, []{ return NewObject<UCSQueryCharacterListRspObject>(); }},
    {PBMsg::MsgId::MSG_ID_CSEquipCharacterSkillRsp, []{ return NewObject<UCSEquipCharacterSkillRspObject>(); }},
    {PBMsg::MsgId::MSG_ID_CSRoleBattleRecordListRsp, []{ return NewObject<UCSRoleBattleRecordListRspObject>(); }},
    {PBMsg::MsgId::MSG_ID_CSRoleBattleRecordNtf, []{ return NewObject<UCSRoleBattleRecordNtfObject>(); }},
    {PBMsg::MsgId::MSG_ID_CSQueryTalentListRsp, []{ return NewObject<UCSQueryTalentListRspObject>(); }},
    {PBMsg::MsgId::MSG_ID_CSUpgradeTalentRsp, []{ return NewObject<UCSUpgradeTalentRspObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CQueryRoomListMsg, []{ return NewObject<US2CQueryRoomListMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CCreateRoomMsg, []{ return NewObject<US2CCreateRoomMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CJoinRoomMsg, []{ return NewObject<US2CJoinRoomMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CModifueRoomMsg, []{ return NewObject<US2CModifueRoomMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CNotifyModifueRoomMsg, []{ return NewObject<US2CNotifyModifueRoomMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CNotifyRoomMemberMsg, []{ return NewObject<US2CNotifyRoomMemberMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CLeaveRoomMsg, []{ return NewObject<US2CLeaveRoomMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CRoomReadyMsg, []{ return NewObject<US2CRoomReadyMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CRoomStartMsg, []{ return NewObject<US2CRoomStartMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CNotifyRoomStartMsg, []{ return NewObject<US2CNotifyRoomStartMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2COpenGameMidwayMsg, []{ return NewObject<US2COpenGameMidwayMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CQueryRoomMemberMsg, []{ return NewObject<US2CQueryRoomMemberMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CCommandMsg, []{ return NewObject<US2CCommandMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CNotifyRoomDsAbnormalExitMsg, []{ return NewObject<US2CNotifyRoomDsAbnormalExitMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CPreRoomSelectMsg, []{ return NewObject<US2CPreRoomSelectMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CQueryPlayModeCfgMsg, []{ return NewObject<US2CQueryPlayModeCfgMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_CSReportPcgStepRsp, []{ return NewObject<UCSReportPcgStepRspObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CShopPurchaseRecordListReadMsg, []{ return NewObject<US2CShopPurchaseRecordListReadMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CShopItemPurchaseMsg, []{ return NewObject<US2CShopItemPurchaseMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CShopBatchItemPurchaseMsg, []{ return NewObject<US2CShopBatchItemPurchaseMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CShopGoodsShelvesOffListReadMsg, []{ return NewObject<US2CShopGoodsShelvesOffListReadMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CSlotListReadMsg, []{ return NewObject<US2CSlotListReadMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CSlotEquipMsg, []{ return NewObject<US2CSlotEquipMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CSlotUnequipMsg, []{ return NewObject<US2CSlotUnequipMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CSlotListNotifyMsg, []{ return NewObject<US2CSlotListNotifyMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CSlotBatchEquipMsg, []{ return NewObject<US2CSlotBatchEquipMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_CSStrategicSkillListRsp, []{ return NewObject<UCSStrategicSkillListRspObject>(); }},
    {PBMsg::MsgId::MSG_ID_CSStrategicSkillUnlockRsp, []{ return NewObject<UCSStrategicSkillUnlockRspObject>(); }},
    {PBMsg::MsgId::MSG_ID_CSStrategicSkillListNtf, []{ return NewObject<UCSStrategicSkillListNtfObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CTaskListReadMsg, []{ return NewObject<US2CTaskListReadMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CTaskFinishMsg, []{ return NewObject<US2CTaskFinishMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CTaskRewardMsg, []{ return NewObject<US2CTaskRewardMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CTaskActivateNotify, []{ return NewObject<US2CTaskActivateNotifyObject>(); }},
    {PBMsg::MsgId::MSG_ID_S2CTaskProgressUpdateMsg, []{ return NewObject<US2CTaskProgressUpdateMsgObject>(); }},
    {PBMsg::MsgId::MSG_ID_CSTaskListReadRsp, []{ return NewObject<UCSTaskListReadRspObject>(); }},
    {PBMsg::MsgId::MSG_ID_CSTaskAcceptRsp, []{ return NewObject<UCSTaskAcceptRspObject>(); }},
    {PBMsg::MsgId::MSG_ID_CSTaskRewardRsp, []{ return NewObject<UCSTaskRewardRspObject>(); }},
    {PBMsg::MsgId::MSG_ID_CSTaskUpdateNtf, []{ return NewObject<UCSTaskUpdateNtfObject>(); }},
    {PBMsg::MsgId::MSG_ID_CSTaskUnitFinishRsp, []{ return NewObject<UCSTaskUnitFinishRspObject>(); }},
    {PBMsg::MsgId::MSG_ID_CSTraceSysRsp, []{ return NewObject<UCSTraceSysRspObject>(); }},
    {PBMsg::MsgId::MSG_ID_CSTraceSettingRsp, []{ return NewObject<UCSTraceSettingRspObject>(); }},
    {PBMsg::MsgId::MSG_ID_CSTraceCancelRsp, []{ return NewObject<UCSTraceCancelRspObject>(); }},
};


inline UBaseProtobufMsgObject* GetNeonPacketMessage(PBMsg::MsgId MsgId)
{
    auto func = NeonProtobufWrapperMap.Find(MsgId);
    if (func == nullptr)
    {
        UE_LOG(LogTemp, Error, TEXT("Unhandled Message ID %d, Packet Not Found!"), static_cast<int>(MsgId));
        return nullptr;
    }
    return (*func)();
}
