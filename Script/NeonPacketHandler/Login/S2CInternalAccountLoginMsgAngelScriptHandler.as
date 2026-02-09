// 本文件由脚本自动生成
// 仅生成一次，如需重新生成请删除
// 源文件: login.proto

class US2CInternalAccountLoginMsgAngelScriptHandler : UNeonBasePacketHandler
{
    UFUNCTION(BlueprintOverride)
    void OnASHandle(UBaseProtobufMsgObject message)
    {
        auto MesgObj = GetPacket(message);

        auto LoginSys = UNeonClientSysMgr::Get().LoginSys;
        LoginSys.OnReceiveInternalLoginMesgResponseMesg(MesgObj);
    }

    US2CInternalAccountLoginMsgObject GetPacket(UBaseProtobufMsgObject message)
    {
        return Cast<US2CInternalAccountLoginMsgObject>(message);
    }
}
