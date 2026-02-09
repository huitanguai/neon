// 本文件由脚本自动生成
// 仅生成一次，如需重新生成请删除
// 源文件: inventory.proto

class US2CInventoryItemListReadMsgAngelScriptHandler : UNeonBasePacketHandler
{
    UFUNCTION(BlueprintOverride)
    void OnASHandle(UBaseProtobufMsgObject message)
    {
        auto MsgObj = GetPacket(message);

        int32 ErrorCode = MsgObj.GetErrorCode();
        if(ErrorCode != UProtoErrorCode::Success())
		{
            Warning("US2CInventoryItemListReadMsgAngelScriptHandler ErrorCode: " + ErrorCode);
			ClientGameUitls::ShowErrorCodeTip(ErrorCode);
            return;
		}

        auto ClientSysMgr = UNeonClientSysMgr::Get();
        if(ClientSysMgr == nullptr || ClientSysMgr.bIsDestroyed) return;

        auto ContainerType = MsgObj.GetType();
        if(ContainerType == UProtoInventoryType::MoneyHouse())
        {
            ClientSysMgr.NeonCharDataSys.OnReceiveInitPlayerMoneyDataMsgObj(MsgObj);
        }
        else if(ContainerType == UProtoInventoryType::WareHouse())
        {
            ClientSysMgr.NeonDepotSys.OnReceiveInventoryList(MsgObj);
        }
        else if(ContainerType == UProtoInventoryType::SDCBag())
        {
            ClientSysMgr.NeonCombatPrePackSys.OnReceiveAllCombatPreItemList(MsgObj);
        }
        else
        {
            Error(f"异常:US2CInventoryItemListReadMsgAngelScriptHandler, 未支持的容器类型:{ContainerType}");
        }


        
    }

    US2CInventoryItemListReadMsgObject GetPacket(UBaseProtobufMsgObject message)
    {
        return Cast<US2CInventoryItemListReadMsgObject>(message);
    }
}
