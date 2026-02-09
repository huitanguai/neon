// 本文件由脚本自动生成
// 仅生成一次，如需重新生成请删除
// 源文件: room.proto

class US2CNotifyModifueRoomMsgAngelScriptHandler : UNeonBasePacketHandler
{
    UFUNCTION(BlueprintOverride)
    void OnASHandle(UBaseProtobufMsgObject message)
    {
        auto packet = GetPacket(message);
        // 在此处添加 AngelScript 处理逻辑
        UNeonClientSysMgr::Get().NeonRoomMgrSys.OnReceiveS2CNotifyModifueRoomMsgResponse(packet);
    }

    US2CNotifyModifueRoomMsgObject GetPacket(UBaseProtobufMsgObject message)
    {
        return Cast<US2CNotifyModifueRoomMsgObject>(message);
    }
}
