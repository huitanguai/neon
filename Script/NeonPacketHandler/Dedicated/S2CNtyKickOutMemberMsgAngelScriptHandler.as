// 本文件由脚本自动生成
// 仅生成一次，如需重新生成请删除
// 源文件: dedicated.proto

class US2CNtyKickOutMemberMsgAngelScriptHandler : UNeonBasePacketHandler
{
    UFUNCTION(BlueprintOverride)
    void OnASHandle(UBaseProtobufMsgObject message)
    {
        auto packet = GetPacket(message);
        // 在此处添加 AngelScript 处理逻辑
        UNeonDsSysMgr::Get().DsLogicSubSys.HandleMsgKickOutMember(packet);
    }

    US2CNtyKickOutMemberMsgObject GetPacket(UBaseProtobufMsgObject message)
    {
        return Cast<US2CNtyKickOutMemberMsgObject>(message);
    }
}
