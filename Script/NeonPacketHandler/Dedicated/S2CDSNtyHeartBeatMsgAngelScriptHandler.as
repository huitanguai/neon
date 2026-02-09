// 本文件由脚本自动生成
// 仅生成一次，如需重新生成请删除
// 源文件: dedicated.proto

class US2CDSNtyHeartBeatMsgAngelScriptHandler : UNeonBasePacketHandler
{
    UFUNCTION(BlueprintOverride)
    void OnASHandle(UBaseProtobufMsgObject message)
    {
        auto packet = GetPacket(message);
        // 在此处添加 AngelScript 处理逻辑
        UNeonDsSysMgr::Get().DsLogicSubSys.HandleMsgNtyHeartBeat(packet);
    }

    US2CDSNtyHeartBeatMsgObject GetPacket(UBaseProtobufMsgObject message)
    {
        return Cast<US2CDSNtyHeartBeatMsgObject>(message);
    }
}
