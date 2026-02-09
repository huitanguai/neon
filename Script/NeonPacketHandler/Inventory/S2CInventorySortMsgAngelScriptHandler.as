// 本文件由脚本自动生成
// 仅生成一次，如需重新生成请删除
// 源文件: inventory.proto

class US2CInventorySortMsgAngelScriptHandler : UNeonBasePacketHandler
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

        auto ClientSysMgr = UNeonClientSysMgr::Get();
        if(ClientSysMgr == nullptr || ClientSysMgr.bIsDestroyed) return;
        
        auto ContainerType = MsgObj.GetType();
        if(ContainerType == UProtoInventoryType::WareHouse())
        {
            ClientSysMgr.NeonDepotSys.OnReceiveInventorySortMsg(MsgObj);
        }
        else
        {
            Error(f"异常:US2CInventorySortMsgAngelScriptHandler, 未支持的容器类型:{ContainerType}");
        }

    }


    US2CInventorySortMsgObject GetPacket(UBaseProtobufMsgObject message)
    {
        return Cast<US2CInventorySortMsgObject>(message);
    }


}
