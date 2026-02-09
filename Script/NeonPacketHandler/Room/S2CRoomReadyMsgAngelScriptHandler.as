// 本文件由脚本自动生成
// 仅生成一次，如需重新生成请删除
// 源文件: room.proto

class US2CRoomReadyMsgAngelScriptHandler : UNeonBasePacketHandler
{
    UFUNCTION(BlueprintOverride)
    void OnASHandle(UBaseProtobufMsgObject message)
    {
        auto packet = GetPacket(message);
        // 在此处添加 AngelScript 处理逻辑
        UNeonClientSysMgr::Get().NeonRoomMgrSys.OnReceiveS2CRoomReadyMsgResponse(packet);

    }

    US2CRoomReadyMsgObject GetPacket(UBaseProtobufMsgObject message)
    {
        return Cast<US2CRoomReadyMsgObject>(message);
    }
}
