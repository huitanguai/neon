// 本文件由脚本自动生成
// 仅生成一次，如需重新生成请删除
// 源文件: login.proto

class US2CNotifyLogoutMsgAngelScriptHandler : UNeonBasePacketHandler
{
    UFUNCTION(BlueprintOverride)
    void OnASHandle(UBaseProtobufMsgObject message)
    {
        auto packet = GetPacket(message);
		auto ErrorCode = packet.GetErrorCode();

		UNeonClientSysMgr::Get().LoginSys.ForceExitGameWithReasonCode(ErrorCode);
    }

    US2CNotifyLogoutMsgObject GetPacket(UBaseProtobufMsgObject message)
    {
        return Cast<US2CNotifyLogoutMsgObject>(message);
    }
}
