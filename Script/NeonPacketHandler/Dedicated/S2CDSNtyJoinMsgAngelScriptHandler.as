// 本文件由脚本自动生成
// 仅生成一次，如需重新生成请删除
// 源文件: dedicated.proto

class US2CDSNtyJoinMsgAngelScriptHandler : UNeonBasePacketHandler
{
    UFUNCTION(BlueprintOverride)
    void OnASHandle(UBaseProtobufMsgObject message)
    {
        auto packet = GetPacket(message);
        // 在此处添加 AngelScript 处理逻辑
    }

    US2CDSNtyJoinMsgObject GetPacket(UBaseProtobufMsgObject message)
    {
        return Cast<US2CDSNtyJoinMsgObject>(message);
    }
}
