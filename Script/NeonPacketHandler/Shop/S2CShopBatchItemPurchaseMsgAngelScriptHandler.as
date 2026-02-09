// 本文件由脚本自动生成
// 仅生成一次，如需重新生成请删除
// 源文件: shop.proto

class US2CShopBatchItemPurchaseMsgAngelScriptHandler : UNeonBasePacketHandler
{
    UFUNCTION(BlueprintOverride)
    void OnASHandle(UBaseProtobufMsgObject message)
    {
        auto packet = GetPacket(message);
        // 在此处添加 AngelScript 处理逻辑
         UNeonClientSysMgr::Get().ShopDataSys.OnReceiveS2CShopBatchItemPurchaseMsg(packet);
    }

    US2CShopBatchItemPurchaseMsgObject GetPacket(UBaseProtobufMsgObject message)
    {
        return Cast<US2CShopBatchItemPurchaseMsgObject>(message);
    }
}
