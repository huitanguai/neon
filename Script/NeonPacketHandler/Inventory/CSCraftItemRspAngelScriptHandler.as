// 本文件由脚本自动生成
// 仅生成一次，如需重新生成请删除
// 源文件: inventory.proto

class UCSCraftItemRspAngelScriptHandler : UNeonBasePacketHandler
{
    UFUNCTION(BlueprintOverride)
    void OnASHandle(UBaseProtobufMsgObject message)
    {
        auto packet = GetPacket(message);
        UNeonProductionSubSystem ProductionSys = UNeonClientSysMgr::Get().NeonProductionSys;
        if(IsValid(ProductionSys))
        {
            ProductionSys.OnReceiveCraftItemRsp(packet);
        }
    }

    UCSCraftItemRspObject GetPacket(UBaseProtobufMsgObject message)
    {
        return Cast<UCSCraftItemRspObject>(message);
    }
}
