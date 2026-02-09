// 本文件由脚本自动生成
// 仅生成一次，如需重新生成请删除
// 源文件: inventory.proto

class US2CInventoryItemMoveMsgAngelScriptHandler : UNeonBasePacketHandler
{
    UFUNCTION(BlueprintOverride)
    void OnASHandle(UBaseProtobufMsgObject message)
    {
        auto MsgObj = GetPacket(message);

        int32 ErrorCode = MsgObj.GetErrorCode();
        if(ErrorCode != UProtoErrorCode::Success())
		{
			ClientGameUitls::ShowErrorCodeTip(ErrorCode);
            return;
		}

        // 移动的结果在其他的包中已经处理完。
    }

    US2CInventoryItemMoveMsgObject GetPacket(UBaseProtobufMsgObject message)
    {
        return Cast<US2CInventoryItemMoveMsgObject>(message);
    }
}
