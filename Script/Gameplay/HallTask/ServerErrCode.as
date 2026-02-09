namespace ServerErrCode
{
    namespace System
    {
        const int32 ERR_START = 0; // <!--10000-10100为系统通用错误码 -->
		const int32 SERVER_OBJ_NULL = 10001; // 系统错误;服务器发现空指针
		const int32 MSGSENT_TOOFAST = 10002; // 系统错误;消息发送频率太快
		const int32 MSG_MODULE_VERSION_CHECK_FAILED = 10003; // 系统错误;客户端协议不能激活该模块
		const int32 INVALID_REQ_PARAM = 10004; // 通用;请求参数错误
    }
    namespace Task
    {
        const int32 TASKAWARD_TASKNOTDONDE = 10101; // 任务未完成
		const int32 TASKAWARD_HASGET = 10102; // 你已领取
		const int32 TASKAWARD_NUMNOTENOUGH = 10103; // 数量不足
		const int32 TASKAWARD_NOHELLPOD = 10104; // 没有道具桶
		const int32 TASKAWARD_NOITEM = 10105; // 没有道具
		const int32 COLLECTITEM_NOTASK = 10106; // 当前任务未接取
		const int32 COLLECTITEM_HASGET = 10107; // 已被拾取
		const int32 COLLECTITEM_OTHERPLAYERGET = 10108; // 其他玩家拾取 不能丢弃
    }
}