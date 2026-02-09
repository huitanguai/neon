// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "UProtoMsgId.generated.h"

UCLASS(Blueprintable, BlueprintType)
class NEONGAME_API UProtoMsgId : public UObject
{
    GENERATED_BODY()
public:
	static constexpr int32 _MSG_ID_NONE = 0;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_NONE() { return _MSG_ID_NONE; }

	// pb test
	static constexpr int32 _MSG_ID_C2STestPbMsg = 10001;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2STestPbMsg() { return _MSG_ID_C2STestPbMsg; }

	// pb test
	static constexpr int32 _MSG_ID_S2CTestPbMsg = 10002;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CTestPbMsg() { return _MSG_ID_S2CTestPbMsg; }

	// 心跳
	static constexpr int32 _MSG_ID_C2SHeartbeatMsg = 10003;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2SHeartbeatMsg() { return _MSG_ID_C2SHeartbeatMsg; }

	// 心跳
	static constexpr int32 _MSG_ID_S2CHeartbeatMsg = 10004;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CHeartbeatMsg() { return _MSG_ID_S2CHeartbeatMsg; }

	static constexpr int32 _MSG_ID_C2SAccountLoginMsg = 10005;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2SAccountLoginMsg() { return _MSG_ID_C2SAccountLoginMsg; }

	static constexpr int32 _MSG_ID_S2CAccountLoginMsg = 10006;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CAccountLoginMsg() { return _MSG_ID_S2CAccountLoginMsg; }

	static constexpr int32 _MSG_ID_C2SInternalAccountLoginMsg = 10007;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2SInternalAccountLoginMsg() { return _MSG_ID_C2SInternalAccountLoginMsg; }

	// 内网登录
	static constexpr int32 _MSG_ID_S2CInternalAccountLoginMsg = 10008;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CInternalAccountLoginMsg() { return _MSG_ID_S2CInternalAccountLoginMsg; }

	static constexpr int32 _MSG_ID_C2SCreateAccountRoleMsg = 10009;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2SCreateAccountRoleMsg() { return _MSG_ID_C2SCreateAccountRoleMsg; }

	static constexpr int32 _MSG_ID_S2CCreateAccountRoleMsg = 10010;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CCreateAccountRoleMsg() { return _MSG_ID_S2CCreateAccountRoleMsg; }

	static constexpr int32 _MSG_ID_C2SModifyPlayerNameMsg = 10011;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2SModifyPlayerNameMsg() { return _MSG_ID_C2SModifyPlayerNameMsg; }

	static constexpr int32 _MSG_ID_S2CModifyPlayerNameMsg = 10012;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CModifyPlayerNameMsg() { return _MSG_ID_S2CModifyPlayerNameMsg; }

	// 切换角色
	static constexpr int32 _MSG_ID_C2SCharacterSelectMsg = 10013;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2SCharacterSelectMsg() { return _MSG_ID_C2SCharacterSelectMsg; }

	// 切换角色回包
	static constexpr int32 _MSG_ID_S2CCharacterSelectMsg = 10014;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CCharacterSelectMsg() { return _MSG_ID_S2CCharacterSelectMsg; }

	static constexpr int32 _MSG_ID_C2SFinishSyncRoleInitDataMsg = 10015;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2SFinishSyncRoleInitDataMsg() { return _MSG_ID_C2SFinishSyncRoleInitDataMsg; }

	static constexpr int32 _MSG_ID_S2CFinishSyncRoleInitDataMsg = 10016;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CFinishSyncRoleInitDataMsg() { return _MSG_ID_S2CFinishSyncRoleInitDataMsg; }

	static constexpr int32 _MSG_ID_C2SServerCheatMsg = 10017;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2SServerCheatMsg() { return _MSG_ID_C2SServerCheatMsg; }

	static constexpr int32 _MSG_ID_S2CServerCheatMsg = 10018;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CServerCheatMsg() { return _MSG_ID_S2CServerCheatMsg; }

	static constexpr int32 _MSG_ID_C2SReconnectLoginMsg = 10019;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2SReconnectLoginMsg() { return _MSG_ID_C2SReconnectLoginMsg; }

	static constexpr int32 _MSG_ID_S2CReconnectLoginMsg = 10020;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CReconnectLoginMsg() { return _MSG_ID_S2CReconnectLoginMsg; }

	static constexpr int32 _MSG_ID_S2CNotifyLogoutMsg = 10021;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CNotifyLogoutMsg() { return _MSG_ID_S2CNotifyLogoutMsg; }

	//请求追踪数据
	static constexpr int32 _MSG_ID_CSTraceSysReq = 10023;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSTraceSysReq() { return _MSG_ID_CSTraceSysReq; }

	static constexpr int32 _MSG_ID_CSTraceSysRsp = 10024;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSTraceSysRsp() { return _MSG_ID_CSTraceSysRsp; }

	//追踪
	static constexpr int32 _MSG_ID_CSTraceSettingReq = 10025;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSTraceSettingReq() { return _MSG_ID_CSTraceSettingReq; }

	static constexpr int32 _MSG_ID_CSTraceSettingRsp = 10026;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSTraceSettingRsp() { return _MSG_ID_CSTraceSettingRsp; }

	//取消追踪
	static constexpr int32 _MSG_ID_CSTraceCancelReq = 10027;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSTraceCancelReq() { return _MSG_ID_CSTraceCancelReq; }

	static constexpr int32 _MSG_ID_CSTraceCancelRsp = 10028;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSTraceCancelRsp() { return _MSG_ID_CSTraceCancelRsp; }

	static constexpr int32 _MSG_ID_C2SInventoryItemListReadMsg = 10100;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2SInventoryItemListReadMsg() { return _MSG_ID_C2SInventoryItemListReadMsg; }

	static constexpr int32 _MSG_ID_S2CInventoryItemListReadMsg = 10101;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CInventoryItemListReadMsg() { return _MSG_ID_S2CInventoryItemListReadMsg; }

	static constexpr int32 _MSG_ID_S2CInventoryItemListNotify = 10102;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CInventoryItemListNotify() { return _MSG_ID_S2CInventoryItemListNotify; }

	// 移动物品到其他背包
	static constexpr int32 _MSG_ID_C2SInventoryItemMoveMsg = 10103;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2SInventoryItemMoveMsg() { return _MSG_ID_C2SInventoryItemMoveMsg; }

	static constexpr int32 _MSG_ID_S2CInventoryItemMoveMsg = 10104;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CInventoryItemMoveMsg() { return _MSG_ID_S2CInventoryItemMoveMsg; }

	// 背包排序
	static constexpr int32 _MSG_ID_C2SInventorySortMsg = 10105;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2SInventorySortMsg() { return _MSG_ID_C2SInventorySortMsg; }

	// 背包排序
	static constexpr int32 _MSG_ID_S2CInventorySortMsg = 10106;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CInventorySortMsg() { return _MSG_ID_S2CInventorySortMsg; }

	// 请求出售仓库物品
	static constexpr int32 _MSG_ID_C2SSellItemFromDepotByPosMsg = 10107;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2SSellItemFromDepotByPosMsg() { return _MSG_ID_C2SSellItemFromDepotByPosMsg; }

	static constexpr int32 _MSG_ID_S2CSellItemFromDepotByPosMsg = 10108;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CSellItemFromDepotByPosMsg() { return _MSG_ID_S2CSellItemFromDepotByPosMsg; }

	// 请求已解锁生产功能的物品配置ID列表
	static constexpr int32 _MSG_ID_CSCraftItemListReq = 10109;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSCraftItemListReq() { return _MSG_ID_CSCraftItemListReq; }

	static constexpr int32 _MSG_ID_CSCraftItemListRsp = 10110;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSCraftItemListRsp() { return _MSG_ID_CSCraftItemListRsp; }

	//解锁生产道具功能
	static constexpr int32 _MSG_ID_CSCraftUnlockReq = 10111;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSCraftUnlockReq() { return _MSG_ID_CSCraftUnlockReq; }

	static constexpr int32 _MSG_ID_CSCraftUnlockRsp = 10112;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSCraftUnlockRsp() { return _MSG_ID_CSCraftUnlockRsp; }

	//生产道具
	static constexpr int32 _MSG_ID_CSCraftItemReq = 10113;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSCraftItemReq() { return _MSG_ID_CSCraftItemReq; }

	static constexpr int32 _MSG_ID_CSCraftItemRsp = 10114;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSCraftItemRsp() { return _MSG_ID_CSCraftItemRsp; }

	//回收道具
	static constexpr int32 _MSG_ID_CSRecycleItemReq = 10115;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSRecycleItemReq() { return _MSG_ID_CSRecycleItemReq; }

	static constexpr int32 _MSG_ID_CSRecycleItemRsp = 10116;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSRecycleItemRsp() { return _MSG_ID_CSRecycleItemRsp; }

	//枪械、武器维修
	static constexpr int32 _MSG_ID_CSRepairItemReq = 10117;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSRepairItemReq() { return _MSG_ID_CSRepairItemReq; }

	static constexpr int32 _MSG_ID_CSRepairItemRsp = 10118;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSRepairItemRsp() { return _MSG_ID_CSRepairItemRsp; }

	//拉取房间列表
	static constexpr int32 _MSG_ID_C2SQueryRoomListMsg = 10200;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2SQueryRoomListMsg() { return _MSG_ID_C2SQueryRoomListMsg; }

	//拉取房间列表，返回
	static constexpr int32 _MSG_ID_S2CQueryRoomListMsg = 10201;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CQueryRoomListMsg() { return _MSG_ID_S2CQueryRoomListMsg; }

	//创建房间
	static constexpr int32 _MSG_ID_C2SCreateRoomMsg = 10202;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2SCreateRoomMsg() { return _MSG_ID_C2SCreateRoomMsg; }

	//创建房间，返回
	static constexpr int32 _MSG_ID_S2CCreateRoomMsg = 10203;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CCreateRoomMsg() { return _MSG_ID_S2CCreateRoomMsg; }

	//加入房间
	static constexpr int32 _MSG_ID_C2SJoinRoomMsg = 10204;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2SJoinRoomMsg() { return _MSG_ID_C2SJoinRoomMsg; }

	//加入房间，返回
	static constexpr int32 _MSG_ID_S2CJoinRoomMsg = 10205;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CJoinRoomMsg() { return _MSG_ID_S2CJoinRoomMsg; }

	//房间成员信息通知
	static constexpr int32 _MSG_ID_S2CNotifyRoomMemberMsg = 10206;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CNotifyRoomMemberMsg() { return _MSG_ID_S2CNotifyRoomMemberMsg; }

	//离开房间
	static constexpr int32 _MSG_ID_C2SLeaveRoomMsg = 10207;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2SLeaveRoomMsg() { return _MSG_ID_C2SLeaveRoomMsg; }

	//离开房间，返回
	static constexpr int32 _MSG_ID_S2CLeaveRoomMsg = 10208;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CLeaveRoomMsg() { return _MSG_ID_S2CLeaveRoomMsg; }

	//进了房间的成员，修改准备状态
	static constexpr int32 _MSG_ID_C2SRoomReadyMsg = 10209;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2SRoomReadyMsg() { return _MSG_ID_C2SRoomReadyMsg; }

	//进了房间的成员，修改准备状态，返回
	static constexpr int32 _MSG_ID_S2CRoomReadyMsg = 10210;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CRoomReadyMsg() { return _MSG_ID_S2CRoomReadyMsg; }

	//房主请求开启房间
	static constexpr int32 _MSG_ID_C2SRoomStartMsg = 10211;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2SRoomStartMsg() { return _MSG_ID_C2SRoomStartMsg; }

	//房主请求开启房间，返回
	static constexpr int32 _MSG_ID_S2CRoomStartMsg = 10212;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CRoomStartMsg() { return _MSG_ID_S2CRoomStartMsg; }

	//开启房间通知
	static constexpr int32 _MSG_ID_S2CNotifyRoomStartMsg = 10213;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CNotifyRoomStartMsg() { return _MSG_ID_S2CNotifyRoomStartMsg; }

	//修改房间信息
	static constexpr int32 _MSG_ID_C2SModifueRoomMsg = 10214;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2SModifueRoomMsg() { return _MSG_ID_C2SModifueRoomMsg; }

	//修改房间信息，返回
	static constexpr int32 _MSG_ID_S2CModifueRoomMsg = 10215;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CModifueRoomMsg() { return _MSG_ID_S2CModifueRoomMsg; }

	//修改房间信息，通知
	static constexpr int32 _MSG_ID_S2CNotifyModifueRoomMsg = 10216;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CNotifyModifueRoomMsg() { return _MSG_ID_S2CNotifyModifueRoomMsg; }

	//开局后中途加入游戏
	static constexpr int32 _MSG_ID_C2SOpenGameMidwayMsg = 10217;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2SOpenGameMidwayMsg() { return _MSG_ID_C2SOpenGameMidwayMsg; }

	//开局后中途加入游戏，返回
	static constexpr int32 _MSG_ID_S2COpenGameMidwayMsg = 10218;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2COpenGameMidwayMsg() { return _MSG_ID_S2COpenGameMidwayMsg; }

	//拉取房间成员信息
	static constexpr int32 _MSG_ID_C2SQueryRoomMemberMsg = 10219;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2SQueryRoomMemberMsg() { return _MSG_ID_C2SQueryRoomMemberMsg; }

	//拉取房间成员信息，返回
	static constexpr int32 _MSG_ID_S2CQueryRoomMemberMsg = 10220;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CQueryRoomMemberMsg() { return _MSG_ID_S2CQueryRoomMemberMsg; }

	//通知客户端，DS程序启动失败或者已经崩溃退出
	static constexpr int32 _MSG_ID_S2CNotifyRoomDsAbnormalExitMsg = 10221;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CNotifyRoomDsAbnormalExitMsg() { return _MSG_ID_S2CNotifyRoomDsAbnormalExitMsg; }

	//有玩家因为各种原因被踢,gamesvr主动发通知给DS
	static constexpr int32 _MSG_ID_S2CNtyKickOutMemberMsg = 10222;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CNtyKickOutMemberMsg() { return _MSG_ID_S2CNtyKickOutMemberMsg; }

	//客户端掉线或退出，重进游戏，对原房间进行处理
	static constexpr int32 _MSG_ID_C2SPreRoomSelectMsg = 10223;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2SPreRoomSelectMsg() { return _MSG_ID_C2SPreRoomSelectMsg; }

	//客户端掉线或退出，重进游戏，对原房间进行处理，返回
	static constexpr int32 _MSG_ID_S2CPreRoomSelectMsg = 10224;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CPreRoomSelectMsg() { return _MSG_ID_S2CPreRoomSelectMsg; }

	//客户端拉取PlayMode表配置
	static constexpr int32 _MSG_ID_C2SQueryPlayModeCfgMsg = 10225;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2SQueryPlayModeCfgMsg() { return _MSG_ID_C2SQueryPlayModeCfgMsg; }

	//客户端拉取PlayMode表配置，返回
	static constexpr int32 _MSG_ID_S2CQueryPlayModeCfgMsg = 10226;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CQueryPlayModeCfgMsg() { return _MSG_ID_S2CQueryPlayModeCfgMsg; }

	//客户端报告获取PCG地图进度
	static constexpr int32 _MSG_ID_CSReportPcgStepReq = 10227;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSReportPcgStepReq() { return _MSG_ID_CSReportPcgStepReq; }

	//客户端报告获取PCG地图进度，返回
	static constexpr int32 _MSG_ID_CSReportPcgStepRsp = 10228;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSReportPcgStepRsp() { return _MSG_ID_CSReportPcgStepRsp; }

	static constexpr int32 _MSG_ID_C2SSlotListReadMsg = 10300;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2SSlotListReadMsg() { return _MSG_ID_C2SSlotListReadMsg; }

	static constexpr int32 _MSG_ID_S2CSlotListReadMsg = 10301;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CSlotListReadMsg() { return _MSG_ID_S2CSlotListReadMsg; }

	static constexpr int32 _MSG_ID_C2SSlotEquipMsg = 10302;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2SSlotEquipMsg() { return _MSG_ID_C2SSlotEquipMsg; }

	static constexpr int32 _MSG_ID_S2CSlotEquipMsg = 10303;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CSlotEquipMsg() { return _MSG_ID_S2CSlotEquipMsg; }

	static constexpr int32 _MSG_ID_C2SSlotUnequipMsg = 10304;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2SSlotUnequipMsg() { return _MSG_ID_C2SSlotUnequipMsg; }

	static constexpr int32 _MSG_ID_S2CSlotUnequipMsg = 10305;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CSlotUnequipMsg() { return _MSG_ID_S2CSlotUnequipMsg; }

	static constexpr int32 _MSG_ID_S2CSlotListNotifyMsg = 10306;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CSlotListNotifyMsg() { return _MSG_ID_S2CSlotListNotifyMsg; }

	static constexpr int32 _MSG_ID_C2SSlotBatchEquipMsg = 10307;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2SSlotBatchEquipMsg() { return _MSG_ID_C2SSlotBatchEquipMsg; }

	static constexpr int32 _MSG_ID_S2CSlotBatchEquipMsg = 10308;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CSlotBatchEquipMsg() { return _MSG_ID_S2CSlotBatchEquipMsg; }

	// 请求商店购买记录
	static constexpr int32 _MSG_ID_C2SShopPurchaseRecordListReadMsg = 10400;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2SShopPurchaseRecordListReadMsg() { return _MSG_ID_C2SShopPurchaseRecordListReadMsg; }

	static constexpr int32 _MSG_ID_S2CShopPurchaseRecordListReadMsg = 10401;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CShopPurchaseRecordListReadMsg() { return _MSG_ID_S2CShopPurchaseRecordListReadMsg; }

	// 请求购买商品
	static constexpr int32 _MSG_ID_C2SShopItemPurchaseMsg = 10402;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2SShopItemPurchaseMsg() { return _MSG_ID_C2SShopItemPurchaseMsg; }

	static constexpr int32 _MSG_ID_S2CShopItemPurchaseMsg = 10403;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CShopItemPurchaseMsg() { return _MSG_ID_S2CShopItemPurchaseMsg; }

	// 请求批量购买商品
	static constexpr int32 _MSG_ID_C2SShopBatchItemPurchaseMsg = 10406;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2SShopBatchItemPurchaseMsg() { return _MSG_ID_C2SShopBatchItemPurchaseMsg; }

	static constexpr int32 _MSG_ID_S2CShopBatchItemPurchaseMsg = 10407;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CShopBatchItemPurchaseMsg() { return _MSG_ID_S2CShopBatchItemPurchaseMsg; }

	// 请求批量出售商品
	static constexpr int32 _MSG_ID_C2SInventoryBatchSellItemMsg = 10408;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2SInventoryBatchSellItemMsg() { return _MSG_ID_C2SInventoryBatchSellItemMsg; }

	// 请求批量出售商品回包
	static constexpr int32 _MSG_ID_S2CInventoryBatchSellItemMsg = 10409;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CInventoryBatchSellItemMsg() { return _MSG_ID_S2CInventoryBatchSellItemMsg; }

	// 请求下架商品ID列表
	static constexpr int32 _MSG_ID_C2SShopGoodsShelvesOffListReadMsg = 10410;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2SShopGoodsShelvesOffListReadMsg() { return _MSG_ID_C2SShopGoodsShelvesOffListReadMsg; }

	// 请求下架商品ID列表回包
	static constexpr int32 _MSG_ID_S2CShopGoodsShelvesOffListReadMsg = 10411;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CShopGoodsShelvesOffListReadMsg() { return _MSG_ID_S2CShopGoodsShelvesOffListReadMsg; }

	static constexpr int32 _MSG_ID_C2STaskListReadMsg = 10500;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2STaskListReadMsg() { return _MSG_ID_C2STaskListReadMsg; }

	static constexpr int32 _MSG_ID_S2CTaskListReadMsg = 10501;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CTaskListReadMsg() { return _MSG_ID_S2CTaskListReadMsg; }

	static constexpr int32 _MSG_ID_C2STaskFinishMsg = 10502;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2STaskFinishMsg() { return _MSG_ID_C2STaskFinishMsg; }

	static constexpr int32 _MSG_ID_S2CTaskFinishMsg = 10503;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CTaskFinishMsg() { return _MSG_ID_S2CTaskFinishMsg; }

	static constexpr int32 _MSG_ID_C2STaskRewardMsg = 10504;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2STaskRewardMsg() { return _MSG_ID_C2STaskRewardMsg; }

	static constexpr int32 _MSG_ID_S2CTaskRewardMsg = 10505;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CTaskRewardMsg() { return _MSG_ID_S2CTaskRewardMsg; }

	static constexpr int32 _MSG_ID_S2CTaskActivateNotify = 10506;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CTaskActivateNotify() { return _MSG_ID_S2CTaskActivateNotify; }

	static constexpr int32 _MSG_ID_C2STaskProgressUpdateMsg = 10507;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2STaskProgressUpdateMsg() { return _MSG_ID_C2STaskProgressUpdateMsg; }

	static constexpr int32 _MSG_ID_S2CTaskProgressUpdateMsg = 10508;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CTaskProgressUpdateMsg() { return _MSG_ID_S2CTaskProgressUpdateMsg; }

	// 请求任务列表
	static constexpr int32 _MSG_ID_CSTaskListReadReq = 10509;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSTaskListReadReq() { return _MSG_ID_CSTaskListReadReq; }

	// 请求任务列表回包
	static constexpr int32 _MSG_ID_CSTaskListReadRsp = 10510;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSTaskListReadRsp() { return _MSG_ID_CSTaskListReadRsp; }

	// 接取任务
	static constexpr int32 _MSG_ID_CSTaskAcceptReq = 10511;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSTaskAcceptReq() { return _MSG_ID_CSTaskAcceptReq; }

	static constexpr int32 _MSG_ID_CSTaskAcceptRsp = 10512;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSTaskAcceptRsp() { return _MSG_ID_CSTaskAcceptRsp; }

	// 任务领奖
	static constexpr int32 _MSG_ID_CSTaskRewardReq = 10513;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSTaskRewardReq() { return _MSG_ID_CSTaskRewardReq; }

	static constexpr int32 _MSG_ID_CSTaskRewardRsp = 10514;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSTaskRewardRsp() { return _MSG_ID_CSTaskRewardRsp; }

	// 任务变更通知
	static constexpr int32 _MSG_ID_CSTaskUpdateNtf = 10515;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSTaskUpdateNtf() { return _MSG_ID_CSTaskUpdateNtf; }

	// 完成任务单元
	static constexpr int32 _MSG_ID_CSTaskUnitFinishReq = 10516;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSTaskUnitFinishReq() { return _MSG_ID_CSTaskUnitFinishReq; }

	// 完成任务单元
	static constexpr int32 _MSG_ID_CSTaskUnitFinishRsp = 10517;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSTaskUnitFinishRsp() { return _MSG_ID_CSTaskUnitFinishRsp; }

	//请求搜索玩家
	static constexpr int32 _MSG_ID_CSRoleSearchReq = 10601;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSRoleSearchReq() { return _MSG_ID_CSRoleSearchReq; }

	//请求搜索玩家,返回
	static constexpr int32 _MSG_ID_CSRoleSearchRsp = 10602;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSRoleSearchRsp() { return _MSG_ID_CSRoleSearchRsp; }

	//设置玩家完成新手
	static constexpr int32 _MSG_ID_CSRoleSetNewbieMarkReq = 10603;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSRoleSetNewbieMarkReq() { return _MSG_ID_CSRoleSetNewbieMarkReq; }

	//设置玩家完成新手 返回
	static constexpr int32 _MSG_ID_CSRoleSetNewbieMarkRsp = 10604;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSRoleSetNewbieMarkRsp() { return _MSG_ID_CSRoleSetNewbieMarkRsp; }

	//请求个人战绩记录
	static constexpr int32 _MSG_ID_CSRoleBattleRecordListReq = 10605;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSRoleBattleRecordListReq() { return _MSG_ID_CSRoleBattleRecordListReq; }

	//请求个人战绩记录 返回
	static constexpr int32 _MSG_ID_CSRoleBattleRecordListRsp = 10606;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSRoleBattleRecordListRsp() { return _MSG_ID_CSRoleBattleRecordListRsp; }

	//服务器推送个人战绩
	static constexpr int32 _MSG_ID_CSRoleBattleRecordNtf = 10608;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSRoleBattleRecordNtf() { return _MSG_ID_CSRoleBattleRecordNtf; }

	//请求已解锁的角色列表
	static constexpr int32 _MSG_ID_CSQueryCharacterListReq = 10611;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSQueryCharacterListReq() { return _MSG_ID_CSQueryCharacterListReq; }

	//请求已解锁的角色列表,返回
	static constexpr int32 _MSG_ID_CSQueryCharacterListRsp = 10612;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSQueryCharacterListRsp() { return _MSG_ID_CSQueryCharacterListRsp; }

	//请求装备角色技能
	static constexpr int32 _MSG_ID_CSEquipCharacterSkillReq = 10613;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSEquipCharacterSkillReq() { return _MSG_ID_CSEquipCharacterSkillReq; }

	//请求装备角色技能,返回
	static constexpr int32 _MSG_ID_CSEquipCharacterSkillRsp = 10614;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSEquipCharacterSkillRsp() { return _MSG_ID_CSEquipCharacterSkillRsp; }

	// 请求战略技能列表
	static constexpr int32 _MSG_ID_CSStrategicSkillListReq = 10701;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSStrategicSkillListReq() { return _MSG_ID_CSStrategicSkillListReq; }

	// 请求战略技能列表，返回
	static constexpr int32 _MSG_ID_CSStrategicSkillListRsp = 10702;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSStrategicSkillListRsp() { return _MSG_ID_CSStrategicSkillListRsp; }

	// 请求战略大招解锁
	static constexpr int32 _MSG_ID_CSStrategicSkillUnlockReq = 10703;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSStrategicSkillUnlockReq() { return _MSG_ID_CSStrategicSkillUnlockReq; }

	// 请求战略大招解锁 返回
	static constexpr int32 _MSG_ID_CSStrategicSkillUnlockRsp = 10704;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSStrategicSkillUnlockRsp() { return _MSG_ID_CSStrategicSkillUnlockRsp; }

	// 战略大招更新 推送
	static constexpr int32 _MSG_ID_CSStrategicSkillListNtf = 10705;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSStrategicSkillListNtf() { return _MSG_ID_CSStrategicSkillListNtf; }

	//请求已解锁的天赋列表
	static constexpr int32 _MSG_ID_CSQueryTalentListReq = 10621;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSQueryTalentListReq() { return _MSG_ID_CSQueryTalentListReq; }

	//请求已解锁的天赋列表,返回
	static constexpr int32 _MSG_ID_CSQueryTalentListRsp = 10622;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSQueryTalentListRsp() { return _MSG_ID_CSQueryTalentListRsp; }

	//请求升级(激活)天赋
	static constexpr int32 _MSG_ID_CSUpgradeTalentReq = 10623;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSUpgradeTalentReq() { return _MSG_ID_CSUpgradeTalentReq; }

	//请求升级(激活)天赋,返回
	static constexpr int32 _MSG_ID_CSUpgradeTalentRsp = 10624;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSUpgradeTalentRsp() { return _MSG_ID_CSUpgradeTalentRsp; }

	//拉起DS服务器
	static constexpr int32 _MSG_ID_C2SReqStartDSMsg = 20001;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2SReqStartDSMsg() { return _MSG_ID_C2SReqStartDSMsg; }

	//拉起DS服务器，回包
	static constexpr int32 _MSG_ID_S2CReqStartDSMsg = 20002;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CReqStartDSMsg() { return _MSG_ID_S2CReqStartDSMsg; }

	//关闭DS服务器
	static constexpr int32 _MSG_ID_C2SReqStopDSMsg = 20003;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2SReqStopDSMsg() { return _MSG_ID_C2SReqStopDSMsg; }

	//关闭DS服务器，回包
	static constexpr int32 _MSG_ID_S2CReqStopDSMsg = 20004;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CReqStopDSMsg() { return _MSG_ID_S2CReqStopDSMsg; }

	//拉取DS服务器信息列表
	static constexpr int32 _MSG_ID_C2SReqDSListMsg = 20005;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2SReqDSListMsg() { return _MSG_ID_C2SReqDSListMsg; }

	//拉取DS服务器信息列表，回包
	static constexpr int32 _MSG_ID_S2CReqDSListMsg = 20006;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CReqDSListMsg() { return _MSG_ID_S2CReqDSListMsg; }

	//申请匹配，获得DS地址
	static constexpr int32 _MSG_ID_C2SReqMatchMsg = 20010;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2SReqMatchMsg() { return _MSG_ID_C2SReqMatchMsg; }

	//申请匹配，获得DS地址,回包
	static constexpr int32 _MSG_ID_S2CReqMatchMsg = 20011;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CReqMatchMsg() { return _MSG_ID_S2CReqMatchMsg; }

	//匹配成功，gamesvr通知游戏开始
	static constexpr int32 _MSG_ID_S2CNtyGameBeginMsg = 20012;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CNtyGameBeginMsg() { return _MSG_ID_S2CNtyGameBeginMsg; }

	//Client发送DS命令字符串到GS进行转发
	static constexpr int32 _MSG_ID_C2SCommandMsg = 20013;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2SCommandMsg() { return _MSG_ID_C2SCommandMsg; }

	//Client发送DS命令字符串到GS进行转发,回包
	static constexpr int32 _MSG_ID_S2CCommandMsg = 20014;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CCommandMsg() { return _MSG_ID_S2CCommandMsg; }

	//DS服务器启动完成，通知gamesvr
	static constexpr int32 _MSG_ID_C2SDSNtyPullUpMsg = 20101;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2SDSNtyPullUpMsg() { return _MSG_ID_C2SDSNtyPullUpMsg; }

	//DS服务器启动完成，gamesvr回包
	static constexpr int32 _MSG_ID_S2CDSNtyPullUpMsg = 20102;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CDSNtyPullUpMsg() { return _MSG_ID_S2CDSNtyPullUpMsg; }

	//玩家进入DS服务器
	static constexpr int32 _MSG_ID_C2SDSNtyJoinMsg = 20103;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2SDSNtyJoinMsg() { return _MSG_ID_C2SDSNtyJoinMsg; }

	//玩家进入DS服务器，回包
	static constexpr int32 _MSG_ID_S2CDSNtyJoinMsg = 20104;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CDSNtyJoinMsg() { return _MSG_ID_S2CDSNtyJoinMsg; }

	//玩家离开DS服务器
	static constexpr int32 _MSG_ID_C2SDSNtyLeaveMsg = 20105;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2SDSNtyLeaveMsg() { return _MSG_ID_C2SDSNtyLeaveMsg; }

	//玩家离开DS服务器，回包
	static constexpr int32 _MSG_ID_S2CDSNtyLeaveMsg = 20106;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CDSNtyLeaveMsg() { return _MSG_ID_S2CDSNtyLeaveMsg; }

	//对局已经结束，通知gamesvr
	static constexpr int32 _MSG_ID_C2SDSNtyExitMsg = 20107;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2SDSNtyExitMsg() { return _MSG_ID_C2SDSNtyExitMsg; }

	//对局已经结束，gamesvr回包
	static constexpr int32 _MSG_ID_S2CDSNtyExitMsg = 20108;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CDSNtyExitMsg() { return _MSG_ID_S2CDSNtyExitMsg; }

	//DS向gamesvr发送心跳
	static constexpr int32 _MSG_ID_C2SDSNtyHeartBeatMsg = 20109;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2SDSNtyHeartBeatMsg() { return _MSG_ID_C2SDSNtyHeartBeatMsg; }

	//DS向gamesvr发送心跳，回包
	static constexpr int32 _MSG_ID_S2CDSNtyHeartBeatMsg = 20110;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CDSNtyHeartBeatMsg() { return _MSG_ID_S2CDSNtyHeartBeatMsg; }

	//DS向gamesvr拉取玩家装备信息
	static constexpr int32 _MSG_ID_C2SDSQueryEquipMsg = 20111;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2SDSQueryEquipMsg() { return _MSG_ID_C2SDSQueryEquipMsg; }

	//DS向gamesvr拉取玩家装备信息，回包
	static constexpr int32 _MSG_ID_S2CDSQueryEquipMsg = 20112;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CDSQueryEquipMsg() { return _MSG_ID_S2CDSQueryEquipMsg; }

	//DS通知gamesvr已经准备就绪
	static constexpr int32 _MSG_ID_C2SDSNtyReadyMsg = 20113;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2SDSNtyReadyMsg() { return _MSG_ID_C2SDSNtyReadyMsg; }

	//DS通知gamesvr已经准备就绪，回包
	static constexpr int32 _MSG_ID_S2CDSNtyReadyMsg = 20114;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CDSNtyReadyMsg() { return _MSG_ID_S2CDSNtyReadyMsg; }

	//DS对局结算
	static constexpr int32 _MSG_ID_C2SDSNtySettlementMsg = 20115;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2SDSNtySettlementMsg() { return _MSG_ID_C2SDSNtySettlementMsg; }

	//DS对局结算，返回
	static constexpr int32 _MSG_ID_S2CDSNtySettlementMsg = 20116;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CDSNtySettlementMsg() { return _MSG_ID_S2CDSNtySettlementMsg; }

	//GS对DS发送命令字符串，返回
	static constexpr int32 _MSG_ID_S2CGSNtyCommandMsg = 20117;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CGSNtyCommandMsg() { return _MSG_ID_S2CGSNtyCommandMsg; }

	//玩家的房间数据发生了改变,gamesvr主动发通知给DS
	static constexpr int32 _MSG_ID_S2CNtyMemberInfoChangeMsg = 20118;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CNtyMemberInfoChangeMsg() { return _MSG_ID_S2CNtyMemberInfoChangeMsg; }

	// DS发送BI Log 数据埋点日志
	static constexpr int32 _MSG_ID_C2SDSLogBIReportMsg = 20119;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_C2SDSLogBIReportMsg() { return _MSG_ID_C2SDSLogBIReportMsg; }

	// DS发送BI Log 数据埋点日志回包
	static constexpr int32 _MSG_ID_S2CDSLogBIReportMsg = 20120;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_S2CDSLogBIReportMsg() { return _MSG_ID_S2CDSLogBIReportMsg; }

	// DS 更新子任务进度
	static constexpr int32 _MSG_ID_CSDSATaskUnitProgressUpdateReq = 20201;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSDSATaskUnitProgressUpdateReq() { return _MSG_ID_CSDSATaskUnitProgressUpdateReq; }

	// DS 更新子任务进度回包
	static constexpr int32 _MSG_ID_CSDSATaskUnitProgressUpdateRsp = 20202;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSDSATaskUnitProgressUpdateRsp() { return _MSG_ID_CSDSATaskUnitProgressUpdateRsp; }

	// DS 完成子任务
	static constexpr int32 _MSG_ID_CSDSATaskUnitFinishReq = 20203;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSDSATaskUnitFinishReq() { return _MSG_ID_CSDSATaskUnitFinishReq; }

	// DS 完成子任务回包
	static constexpr int32 _MSG_ID_CSDSATaskUnitFinishRsp = 20204;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSDSATaskUnitFinishRsp() { return _MSG_ID_CSDSATaskUnitFinishRsp; }

	//拉取好友数据
	static constexpr int32 _MSG_ID_CSFriendQueryDataReq = 30001;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSFriendQueryDataReq() { return _MSG_ID_CSFriendQueryDataReq; }

	//拉取好友数据返回
	static constexpr int32 _MSG_ID_CSFriendQueryDataRsp = 30002;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSFriendQueryDataRsp() { return _MSG_ID_CSFriendQueryDataRsp; }

	//拉取申请加我好友的数据
	static constexpr int32 _MSG_ID_CSFriendQueryApplyInfoReq = 30003;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSFriendQueryApplyInfoReq() { return _MSG_ID_CSFriendQueryApplyInfoReq; }

	//拉取申请加我好友的数据返回
	static constexpr int32 _MSG_ID_CSFriendQueryApplyInfoRsp = 30004;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSFriendQueryApplyInfoRsp() { return _MSG_ID_CSFriendQueryApplyInfoRsp; }

	//请求添加对方为好友
	static constexpr int32 _MSG_ID_CSFriendApplyAddReq = 30005;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSFriendApplyAddReq() { return _MSG_ID_CSFriendApplyAddReq; }

	//请求添加对方为好友返回
	static constexpr int32 _MSG_ID_CSFriendApplyAddRsp = 30006;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSFriendApplyAddRsp() { return _MSG_ID_CSFriendApplyAddRsp; }

	//请求删除好友
	static constexpr int32 _MSG_ID_CSFriendRemoveReq = 30007;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSFriendRemoveReq() { return _MSG_ID_CSFriendRemoveReq; }

	//请求删除好友返回
	static constexpr int32 _MSG_ID_CSFriendRemoveRsp = 30008;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSFriendRemoveRsp() { return _MSG_ID_CSFriendRemoveRsp; }

	//处理加好友的请求
	static constexpr int32 _MSG_ID_CSFriendReplyReq = 30009;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSFriendReplyReq() { return _MSG_ID_CSFriendReplyReq; }

	//处理加好友的请求返回
	static constexpr int32 _MSG_ID_CSFriendReplyRsp = 30010;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSFriendReplyRsp() { return _MSG_ID_CSFriendReplyRsp; }

	//邀请好友加入房间
	static constexpr int32 _MSG_ID_CSFriendInviteRoomReq = 30011;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSFriendInviteRoomReq() { return _MSG_ID_CSFriendInviteRoomReq; }

	//邀请好友加入房间返回
	static constexpr int32 _MSG_ID_CSFriendInviteRoomRsp = 30012;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSFriendInviteRoomRsp() { return _MSG_ID_CSFriendInviteRoomRsp; }

	//被好友邀请加入房间的通知
	static constexpr int32 _MSG_ID_CSFriendInviteRoomNtf = 30014;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSFriendInviteRoomNtf() { return _MSG_ID_CSFriendInviteRoomNtf; }

	//答复好友是否加入房间
	static constexpr int32 _MSG_ID_CSFriendReplyRoomReq = 30015;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSFriendReplyRoomReq() { return _MSG_ID_CSFriendReplyRoomReq; }

	//答复好友是否加入房间返回
	static constexpr int32 _MSG_ID_CSFriendReplyRoomRsp = 30016;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSFriendReplyRoomRsp() { return _MSG_ID_CSFriendReplyRoomRsp; }

	//好友答复是否接受邀请的通知
	static constexpr int32 _MSG_ID_CSFriendReplyRoomNtf = 30018;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSFriendReplyRoomNtf() { return _MSG_ID_CSFriendReplyRoomNtf; }

	//请求好友的房间信息
	static constexpr int32 _MSG_ID_CSFriendQueryFriendRoomReq = 30019;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSFriendQueryFriendRoomReq() { return _MSG_ID_CSFriendQueryFriendRoomReq; }

	//请求好友的房间信息返回
	static constexpr int32 _MSG_ID_CSFriendQueryFriendRoomRsp = 30020;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSFriendQueryFriendRoomRsp() { return _MSG_ID_CSFriendQueryFriendRoomRsp; }

	//好友变化通知，增加或删除
	static constexpr int32 _MSG_ID_CSFriendChangeNtf = 30022;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSFriendChangeNtf() { return _MSG_ID_CSFriendChangeNtf; }

	//收到请求添加好友的通知
	static constexpr int32 _MSG_ID_CSFriendApplyAddNtf = 30024;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSFriendApplyAddNtf() { return _MSG_ID_CSFriendApplyAddNtf; }

	////好友状态发生变化的通知
	static constexpr int32 _MSG_ID_CSFriendStatusNtf = 30026;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSFriendStatusNtf() { return _MSG_ID_CSFriendStatusNtf; }

	//好友协议结束标志位
	static constexpr int32 _MSG_ID_CSFriendEnd = 30099;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSFriendEnd() { return _MSG_ID_CSFriendEnd; }

	// 频道聊天
	static constexpr int32 _MSG_ID_CSChatChannelMsgReq = 12001;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSChatChannelMsgReq() { return _MSG_ID_CSChatChannelMsgReq; }

	// 频道聊天返回
	static constexpr int32 _MSG_ID_CSChatChannelMsgRsp = 12002;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSChatChannelMsgRsp() { return _MSG_ID_CSChatChannelMsgRsp; }

	// 设置世界频道接受数据
	static constexpr int32 _MSG_ID_CSChatSetWorldChannelReq = 12003;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSChatSetWorldChannelReq() { return _MSG_ID_CSChatSetWorldChannelReq; }

	// 设置世界频道接受数据
	static constexpr int32 _MSG_ID_CSChatSetWorldChannelRsp = 12004;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSChatSetWorldChannelRsp() { return _MSG_ID_CSChatSetWorldChannelRsp; }

	// 请求好友聊天记录
	static constexpr int32 _MSG_ID_CSChatFriendMsgListReq = 12005;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSChatFriendMsgListReq() { return _MSG_ID_CSChatFriendMsgListReq; }

	// 请求好友聊天记录返回
	static constexpr int32 _MSG_ID_CSChatFriendMsgListRsp = 12006;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSChatFriendMsgListRsp() { return _MSG_ID_CSChatFriendMsgListRsp; }

	// 设置好友聊天已读
	static constexpr int32 _MSG_ID_CSChatFriendMsgReadReq = 12007;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSChatFriendMsgReadReq() { return _MSG_ID_CSChatFriendMsgReadReq; }

	// 设置好友聊天已读返回
	static constexpr int32 _MSG_ID_CSChatFriendMsgReadRsp = 12008;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSChatFriendMsgReadRsp() { return _MSG_ID_CSChatFriendMsgReadRsp; }

	// 请求好友未读信息
	static constexpr int32 _MSG_ID_CSChatNewFriendMsgReq = 12009;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSChatNewFriendMsgReq() { return _MSG_ID_CSChatNewFriendMsgReq; }

	// 请求好友未读信息返回
	static constexpr int32 _MSG_ID_CSChatNewFriendMsgRsp = 12010;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSChatNewFriendMsgRsp() { return _MSG_ID_CSChatNewFriendMsgRsp; }

	// 推送频道聊天信息
	static constexpr int32 _MSG_ID_CSChatChannelMsgNtf = 12100;
	UFUNCTION(BlueprintCallable)
	static int32 MSG_ID_CSChatChannelMsgNtf() { return _MSG_ID_CSChatChannelMsgNtf; }

};
