// 本文件由脚本自动生成
// 仅生成一次，如需重新生成请删除
// 源文件: inventory.proto

class US2CInventoryBatchSellItemMsgAngelScriptHandler : UNeonBasePacketHandler
{
    UFUNCTION(BlueprintOverride)
    void OnASHandle(UBaseProtobufMsgObject message)
    {
        auto packet = GetPacket(message);
        // 在此处添加 AngelScript 处理逻辑
        
        auto ClientSysMgr = UNeonClientSysMgr::Get();
        if(ClientSysMgr == nullptr || ClientSysMgr.bIsDestroyed) return;
        ClientSysMgr.NeonDepotSys.OnReceiveBatchSellItem(packet);
    }

    US2CInventoryBatchSellItemMsgObject GetPacket(UBaseProtobufMsgObject message)
    {
        return Cast<US2CInventoryBatchSellItemMsgObject>(message);
    }
}
