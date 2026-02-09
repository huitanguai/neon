// 本文件由脚本自动生成
// 仅生成一次，如需重新生成请删除
// 源文件: shop.proto

class US2CShopPurchaseRecordListReadMsgAngelScriptHandler : UNeonBasePacketHandler
{
    UFUNCTION(BlueprintOverride)
    void OnASHandle(UBaseProtobufMsgObject message)
    {
        auto packet = GetPacket(message);

        UNeonClientSysMgr::Get().ShopDataSys.OnReceiveInitPurchaseRecordListData(packet);
    }

    US2CShopPurchaseRecordListReadMsgObject GetPacket(UBaseProtobufMsgObject message)
    {
        return Cast<US2CShopPurchaseRecordListReadMsgObject>(message);
    }
}
