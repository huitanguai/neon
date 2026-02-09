// 本文件由脚本自动生成
// 仅生成一次，如需重新生成请删除
// 源文件: login.proto

class US2CServerCheatMsgAngelScriptHandler : UNeonBasePacketHandler
{
    UFUNCTION(BlueprintOverride)
    void OnASHandle(UBaseProtobufMsgObject message)
    {
        auto packet = GetPacket(message);
        // 在此处添加 AngelScript 处理逻辑
    }

    US2CServerCheatMsgObject GetPacket(UBaseProtobufMsgObject message)
    {
        return Cast<US2CServerCheatMsgObject>(message);
    }
}
