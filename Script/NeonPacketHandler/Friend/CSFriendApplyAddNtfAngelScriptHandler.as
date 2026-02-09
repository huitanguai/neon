// 本文件由脚本自动生成
// 仅生成一次，如需重新生成请删除
// 源文件: friend.proto

class UCSFriendApplyAddNtfAngelScriptHandler : UNeonBasePacketHandler
{
    UFUNCTION(BlueprintOverride)
    void OnASHandle(UBaseProtobufMsgObject message)
    {
        auto packet = GetPacket(message);
        UNeonClientSysMgr::Get().FriendMgrSys.OnNtyFriendApplyListChangeMsg(packet);
    }

    UCSFriendApplyAddNtfObject GetPacket(UBaseProtobufMsgObject message)
    {
        return Cast<UCSFriendApplyAddNtfObject>(message);
    }

}
