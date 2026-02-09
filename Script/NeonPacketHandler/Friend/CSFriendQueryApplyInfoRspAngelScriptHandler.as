// 本文件由脚本自动生成
// 仅生成一次，如需重新生成请删除
// 源文件: friend.proto

class UCSFriendQueryApplyInfoRspAngelScriptHandler : UNeonBasePacketHandler
{
    UFUNCTION(BlueprintOverride)
    void OnASHandle(UBaseProtobufMsgObject message)
    {
        auto packet = GetPacket(message);
        UNeonClientSysMgr::Get().FriendMgrSys.OnReceiveApplyFriendListMsg(packet);
    }

    UCSFriendQueryApplyInfoRspObject GetPacket(UBaseProtobufMsgObject message)
    {
        return Cast<UCSFriendQueryApplyInfoRspObject>(message);
    }
}
