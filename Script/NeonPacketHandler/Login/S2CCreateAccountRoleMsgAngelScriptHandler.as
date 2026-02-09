// 本文件由脚本自动生成
// 仅生成一次，如需重新生成请删除
// 源文件: login.proto

class US2CCreateAccountRoleMsgAngelScriptHandler : UNeonBasePacketHandler
{
    UFUNCTION(BlueprintOverride)
    void OnASHandle(UBaseProtobufMsgObject message)
    {
        auto MesgObj = GetPacket(message);

        UNeonClientSysMgr::Get().LoginSys.OnReceiveCreateRoleResponseMesg(MesgObj);
    }

    US2CCreateAccountRoleMsgObject GetPacket(UBaseProtobufMsgObject message)
    {
        return Cast<US2CCreateAccountRoleMsgObject>(message);
    }
}
