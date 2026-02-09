// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "UProtoErrorCode.generated.h"

UCLASS(Blueprintable, BlueprintType)
class NEONGAME_API UProtoErrorCode : public UObject
{
    GENERATED_BODY()
public:
	// 成功
	static constexpr int32 _Success = 0;
	UFUNCTION(BlueprintCallable)
	static int32 Success() { return _Success; }

	// 逻辑错误
	static constexpr int32 _LogicError = 1;
	UFUNCTION(BlueprintCallable)
	static int32 LogicError() { return _LogicError; }

	// 未实现
	static constexpr int32 _NotImplementedError = 2;
	UFUNCTION(BlueprintCallable)
	static int32 NotImplementedError() { return _NotImplementedError; }

	// 参数错误
	static constexpr int32 _ParamsError = 3;
	UFUNCTION(BlueprintCallable)
	static int32 ParamsError() { return _ParamsError; }

	// 需登陆
	static constexpr int32 _LoginRequired = 4;
	UFUNCTION(BlueprintCallable)
	static int32 LoginRequired() { return _LoginRequired; }

	// 账号已登陆
	static constexpr int32 _AlreadyLogin = 5;
	UFUNCTION(BlueprintCallable)
	static int32 AlreadyLogin() { return _AlreadyLogin; }

	// Token验证失败
	static constexpr int32 _TokenVerifyFail = 6;
	UFUNCTION(BlueprintCallable)
	static int32 TokenVerifyFail() { return _TokenVerifyFail; }

	// Token不匹配
	static constexpr int32 _TokenNotMath = 7;
	UFUNCTION(BlueprintCallable)
	static int32 TokenNotMath() { return _TokenNotMath; }

	// Token已过期
	static constexpr int32 _TokenExpired = 8;
	UFUNCTION(BlueprintCallable)
	static int32 TokenExpired() { return _TokenExpired; }

	// 其他终端登录相同账号(顶号)
	static constexpr int32 _OtherDeviceLogin = 9;
	UFUNCTION(BlueprintCallable)
	static int32 OtherDeviceLogin() { return _OtherDeviceLogin; }

	// 被管理员踢下线
	static constexpr int32 _AdminKickOut = 10;
	UFUNCTION(BlueprintCallable)
	static int32 AdminKickOut() { return _AdminKickOut; }

	// 服务器维护
	static constexpr int32 _ServerMaintenance = 11;
	UFUNCTION(BlueprintCallable)
	static int32 ServerMaintenance() { return _ServerMaintenance; }

	// 配置表错误
	static constexpr int32 _ExcelConfigError = 12;
	UFUNCTION(BlueprintCallable)
	static int32 ExcelConfigError() { return _ExcelConfigError; }

	// 角色已存在
	static constexpr int32 _RoleAlreadyExists = 1000;
	UFUNCTION(BlueprintCallable)
	static int32 RoleAlreadyExists() { return _RoleAlreadyExists; }

	// 金币不足够
	static constexpr int32 _GoldNotEnough = 1001;
	UFUNCTION(BlueprintCallable)
	static int32 GoldNotEnough() { return _GoldNotEnough; }

	// 物品不足
	static constexpr int32 _ItemNotEnough = 1002;
	UFUNCTION(BlueprintCallable)
	static int32 ItemNotEnough() { return _ItemNotEnough; }

	// 昵称已经存在
	static constexpr int32 _NickNameExists = 1003;
	UFUNCTION(BlueprintCallable)
	static int32 NickNameExists() { return _NickNameExists; }

	// 该物品不可出售
	static constexpr int32 _ItemCannotSell = 1004;
	UFUNCTION(BlueprintCallable)
	static int32 ItemCannotSell() { return _ItemCannotSell; }

	// 该物品生产功能已解锁
	static constexpr int32 _ItemCraftUnlock = 1005;
	UFUNCTION(BlueprintCallable)
	static int32 ItemCraftUnlock() { return _ItemCraftUnlock; }

	// 该物品生产功能未解锁
	static constexpr int32 _ItemCraftNotUnlock = 1006;
	UFUNCTION(BlueprintCallable)
	static int32 ItemCraftNotUnlock() { return _ItemCraftNotUnlock; }

	// 角色不在线
	static constexpr int32 _RoleNotOnline = 1007;
	UFUNCTION(BlueprintCallable)
	static int32 RoleNotOnline() { return _RoleNotOnline; }

	// 该物品无需修复
	static constexpr int32 _ItemNotNeedRepair = 1008;
	UFUNCTION(BlueprintCallable)
	static int32 ItemNotNeedRepair() { return _ItemNotNeedRepair; }

	// 该物品耐久度低
	static constexpr int32 _ItemDurabilityLow = 1009;
	UFUNCTION(BlueprintCallable)
	static int32 ItemDurabilityLow() { return _ItemDurabilityLow; }

	// 该物品已达上限
	static constexpr int32 _ItemAddLimit = 10010;
	UFUNCTION(BlueprintCallable)
	static int32 ItemAddLimit() { return _ItemAddLimit; }

	// 任务不存在
	static constexpr int32 _TaskNotExists = 1100;
	UFUNCTION(BlueprintCallable)
	static int32 TaskNotExists() { return _TaskNotExists; }

	// 任务已完成
	static constexpr int32 _TaskAlreadyCompleted = 1101;
	UFUNCTION(BlueprintCallable)
	static int32 TaskAlreadyCompleted() { return _TaskAlreadyCompleted; }

	// 任务已领取
	static constexpr int32 _TaskAlreadyActivated = 1102;
	UFUNCTION(BlueprintCallable)
	static int32 TaskAlreadyActivated() { return _TaskAlreadyActivated; }

	// 前置任务未完成
	static constexpr int32 _TaskPreNotCompleted = 1103;
	UFUNCTION(BlueprintCallable)
	static int32 TaskPreNotCompleted() { return _TaskPreNotCompleted; }

	// 任务未激活
	static constexpr int32 _TaskNotActivated = 1104;
	UFUNCTION(BlueprintCallable)
	static int32 TaskNotActivated() { return _TaskNotActivated; }

	// 该任务不能在局外服中完成
	static constexpr int32 _TaskCannotFinishInLobby = 1105;
	UFUNCTION(BlueprintCallable)
	static int32 TaskCannotFinishInLobby() { return _TaskCannotFinishInLobby; }

	// 错误的任务状态
	static constexpr int32 _TaskInvalidState = 1106;
	UFUNCTION(BlueprintCallable)
	static int32 TaskInvalidState() { return _TaskInvalidState; }

	// 任务已领奖
	static constexpr int32 _TaskAlreadyRewarded = 1107;
	UFUNCTION(BlueprintCallable)
	static int32 TaskAlreadyRewarded() { return _TaskAlreadyRewarded; }

	// 商品已下架
	static constexpr int32 _GoodsShelvesOff = 1200;
	UFUNCTION(BlueprintCallable)
	static int32 GoodsShelvesOff() { return _GoodsShelvesOff; }

	// 指定的角色不存在
	static constexpr int32 _CharacterNotExist = 1251;
	UFUNCTION(BlueprintCallable)
	static int32 CharacterNotExist() { return _CharacterNotExist; }

	// 角色的技能未激活
	static constexpr int32 _CharSkillNotActive = 1252;
	UFUNCTION(BlueprintCallable)
	static int32 CharSkillNotActive() { return _CharSkillNotActive; }

	// 天赋处于锁定状态
	static constexpr int32 _TalentLock = 1261;
	UFUNCTION(BlueprintCallable)
	static int32 TalentLock() { return _TalentLock; }

	// 天赋已经满级
	static constexpr int32 _TalentLevelFull = 1262;
	UFUNCTION(BlueprintCallable)
	static int32 TalentLevelFull() { return _TalentLevelFull; }

	// 前置天赋未激活
	static constexpr int32 _TalentPrevNotActive = 1263;
	UFUNCTION(BlueprintCallable)
	static int32 TalentPrevNotActive() { return _TalentPrevNotActive; }

	// 背包已满
	static constexpr int32 _InventoryFull = 1300;
	UFUNCTION(BlueprintCallable)
	static int32 InventoryFull() { return _InventoryFull; }

	// 背包满，发邮件
	static constexpr int32 _InventoryFullSendMail = 1301;
	UFUNCTION(BlueprintCallable)
	static int32 InventoryFullSendMail() { return _InventoryFullSendMail; }

	// 大招未激活
	static constexpr int32 _StrategicSkillNotActive = 1271;
	UFUNCTION(BlueprintCallable)
	static int32 StrategicSkillNotActive() { return _StrategicSkillNotActive; }

	// 大招已激活
	static constexpr int32 _StrategicSkillActive = 1272;
	UFUNCTION(BlueprintCallable)
	static int32 StrategicSkillActive() { return _StrategicSkillActive; }

	//玩家已经在房间里了
	static constexpr int32 _PlayerAlreadyInRoom = 3001;
	UFUNCTION(BlueprintCallable)
	static int32 PlayerAlreadyInRoom() { return _PlayerAlreadyInRoom; }

	//玩家没在房间里
	static constexpr int32 _PlayerNotInRoom = 3002;
	UFUNCTION(BlueprintCallable)
	static int32 PlayerNotInRoom() { return _PlayerNotInRoom; }

	//指定的房间不存在
	static constexpr int32 _RoomNotExist = 3003;
	UFUNCTION(BlueprintCallable)
	static int32 RoomNotExist() { return _RoomNotExist; }

	//房间的状态为不可进入
	static constexpr int32 _RoomStatusNotJoin = 3004;
	UFUNCTION(BlueprintCallable)
	static int32 RoomStatusNotJoin() { return _RoomStatusNotJoin; }

	//房间还没获得DS分配
	static constexpr int32 _RoomDSNotReady = 3005;
	UFUNCTION(BlueprintCallable)
	static int32 RoomDSNotReady() { return _RoomDSNotReady; }

	//游戏还没开始
	static constexpr int32 _RoomGameNotStart = 3006;
	UFUNCTION(BlueprintCallable)
	static int32 RoomGameNotStart() { return _RoomGameNotStart; }

	//游戏已经开始
	static constexpr int32 _RoomGameAlreadyStart = 3007;
	UFUNCTION(BlueprintCallable)
	static int32 RoomGameAlreadyStart() { return _RoomGameAlreadyStart; }

	//进入游戏的密码不对
	static constexpr int32 _RoomPasswordWrong = 3008;
	UFUNCTION(BlueprintCallable)
	static int32 RoomPasswordWrong() { return _RoomPasswordWrong; }

	//还有成员未准备好，不能开启房间
	static constexpr int32 _RoomExistNotReady = 3009;
	UFUNCTION(BlueprintCallable)
	static int32 RoomExistNotReady() { return _RoomExistNotReady; }

	//该房间对应的DS版本号不匹配
	static constexpr int32 _RoomDSVersionNotMatch = 3010;
	UFUNCTION(BlueprintCallable)
	static int32 RoomDSVersionNotMatch() { return _RoomDSVersionNotMatch; }

	//该房间人数已满
	static constexpr int32 _RoomMemberFull = 3011;
	UFUNCTION(BlueprintCallable)
	static int32 RoomMemberFull() { return _RoomMemberFull; }

	//打开DS失败
	static constexpr int32 _DSOpenFail = 3101;
	UFUNCTION(BlueprintCallable)
	static int32 DSOpenFail() { return _DSOpenFail; }

	//重复打开相同的DS
	static constexpr int32 _DSOpenRepeated = 3102;
	UFUNCTION(BlueprintCallable)
	static int32 DSOpenRepeated() { return _DSOpenRepeated; }

	//可用的DS服务器不足
	static constexpr int32 _DSNotEnought = 3103;
	UFUNCTION(BlueprintCallable)
	static int32 DSNotEnought() { return _DSNotEnought; }

	//指定的DS服务器不存在
	static constexpr int32 _DSNotExist = 3104;
	UFUNCTION(BlueprintCallable)
	static int32 DSNotExist() { return _DSNotExist; }

	//玩家已经加入DS服务器了
	static constexpr int32 _DSPlayerAlreadyExist = 3105;
	UFUNCTION(BlueprintCallable)
	static int32 DSPlayerAlreadyExist() { return _DSPlayerAlreadyExist; }

	//玩家不在DS服务器里
	static constexpr int32 _DSPlayerNotExist = 3106;
	UFUNCTION(BlueprintCallable)
	static int32 DSPlayerNotExist() { return _DSPlayerNotExist; }

	//没有指定DS版本号或者DS版本号不存在
	static constexpr int32 _DSVersionNotExist = 3107;
	UFUNCTION(BlueprintCallable)
	static int32 DSVersionNotExist() { return _DSVersionNotExist; }

	//物资检查不通过
	static constexpr int32 _DSCheckSuppliesFail = 3108;
	UFUNCTION(BlueprintCallable)
	static int32 DSCheckSuppliesFail() { return _DSCheckSuppliesFail; }

	//聊天cd中
	static constexpr int32 _ChatCD = 3200;
	UFUNCTION(BlueprintCallable)
	static int32 ChatCD() { return _ChatCD; }

	//聊天内容太长
	static constexpr int32 _ChatTextTooLong = 3201;
	UFUNCTION(BlueprintCallable)
	static int32 ChatTextTooLong() { return _ChatTextTooLong; }

	//聊天内容为空
	static constexpr int32 _ChatTextEmpty = 3202;
	UFUNCTION(BlueprintCallable)
	static int32 ChatTextEmpty() { return _ChatTextEmpty; }

	//聊天服务繁忙
	static constexpr int32 _ChatChannelBusy = 3203;
	UFUNCTION(BlueprintCallable)
	static int32 ChatChannelBusy() { return _ChatChannelBusy; }

	//检测到敏感字
	static constexpr int32 _ChatTextInvalid = 3204;
	UFUNCTION(BlueprintCallable)
	static int32 ChatTextInvalid() { return _ChatTextInvalid; }

	// 禁言
	static constexpr int32 _ChatBanned = 3205;
	UFUNCTION(BlueprintCallable)
	static int32 ChatBanned() { return _ChatBanned; }

	// 敏感字检查失败
	static constexpr int32 _ChatTextReviceFailed = 3206;
	UFUNCTION(BlueprintCallable)
	static int32 ChatTextReviceFailed() { return _ChatTextReviceFailed; }

	//好友数据还未拉取完成
	static constexpr int32 _FriendDataNotReady = 3301;
	UFUNCTION(BlueprintCallable)
	static int32 FriendDataNotReady() { return _FriendDataNotReady; }

	//目标玩家不存在
	static constexpr int32 _FriendTargetPlayerNotExist = 3302;
	UFUNCTION(BlueprintCallable)
	static int32 FriendTargetPlayerNotExist() { return _FriendTargetPlayerNotExist; }

	//目标玩家已经是你的好友
	static constexpr int32 _FriendTargetAlreadyFriend = 3303;
	UFUNCTION(BlueprintCallable)
	static int32 FriendTargetAlreadyFriend() { return _FriendTargetAlreadyFriend; }

	//目标玩家好友数据未准备好
	static constexpr int32 _FriendTargetPlayerNoetReady = 3304;
	UFUNCTION(BlueprintCallable)
	static int32 FriendTargetPlayerNoetReady() { return _FriendTargetPlayerNoetReady; }

	//好友数目已达上限
	static constexpr int32 _FriendCountFull = 3305;
	UFUNCTION(BlueprintCallable)
	static int32 FriendCountFull() { return _FriendCountFull; }

	//邀请好友进房太频繁了
	static constexpr int32 _FriendInviteRoomTooQuick = 3306;
	UFUNCTION(BlueprintCallable)
	static int32 FriendInviteRoomTooQuick() { return _FriendInviteRoomTooQuick; }

	//对方的好友数目已达上限
	static constexpr int32 _FriendCountFullTarget = 3307;
	UFUNCTION(BlueprintCallable)
	static int32 FriendCountFullTarget() { return _FriendCountFullTarget; }

};
