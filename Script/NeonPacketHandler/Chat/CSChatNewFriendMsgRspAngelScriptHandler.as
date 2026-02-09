// 本文件由脚本自动生成
// 仅生成一次，如需重新生成请删除
// 源文件: chat.proto

class UCSChatNewFriendMsgRspAngelScriptHandler : UNeonBasePacketHandler
{
    UFUNCTION(BlueprintOverride)
    void OnASHandle(UBaseProtobufMsgObject message)
    {
		//  auto packet = GetPacket(message);
		//  在此处添加 AngelScript 处理逻辑
		auto packet = GetPacket(message);
        UNeonChatSystem NeonChatSys = UNeonClientSysMgr::Get().NeonChatSys;
        if(IsValid(NeonChatSys))
        {
            NeonChatSys.OnCSChatNewFriendMsgRsp(packet);
        }
	}

    UCSChatNewFriendMsgRspObject GetPacket(UBaseProtobufMsgObject message)
    {
        return Cast<UCSChatNewFriendMsgRspObject>(message);
    }
}
