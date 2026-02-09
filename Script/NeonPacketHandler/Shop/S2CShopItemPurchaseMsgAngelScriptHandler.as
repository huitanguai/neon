// 本文件由脚本自动生成
// 仅生成一次，如需重新生成请删除
// 源文件: shop.proto

class US2CShopItemPurchaseMsgAngelScriptHandler : UNeonBasePacketHandler
{
    UFUNCTION(BlueprintOverride)
    void OnASHandle(UBaseProtobufMsgObject message)
    {
        auto packet = GetPacket(message);

        UNeonClientSysMgr::Get().ShopDataSys.OnReceiveBuyOneItemFromShopMesg(packet);
        // 在此处添加 AngelScript 处理逻辑
    }

    US2CShopItemPurchaseMsgObject GetPacket(UBaseProtobufMsgObject message)
    {
        return Cast<US2CShopItemPurchaseMsgObject>(message);
    }
}
