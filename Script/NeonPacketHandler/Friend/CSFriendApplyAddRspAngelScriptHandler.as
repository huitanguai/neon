// 本文件由脚本自动生成
// 仅生成一次，如需重新生成请删除
// 源文件: friend.proto

class UCSFriendApplyAddRspAngelScriptHandler : UNeonBasePacketHandler
{
    UFUNCTION(BlueprintOverride)
    void OnASHandle(UBaseProtobufMsgObject message)
    {
       auto packet = GetPacket(message);
       UNeonClientSysMgr::Get().FriendMgrSys.OnReceiveAddFriendMsg(packet);
    }

    UCSFriendApplyAddRspObject GetPacket(UBaseProtobufMsgObject message)
    {
        return Cast<UCSFriendApplyAddRspObject>(message);
    }

}
