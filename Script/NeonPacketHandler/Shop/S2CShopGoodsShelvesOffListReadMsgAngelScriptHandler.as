// 本文件由脚本自动生成
// 仅生成一次，如需重新生成请删除
// 源文件: shop.proto

class US2CShopGoodsShelvesOffListReadMsgAngelScriptHandler : UNeonBasePacketHandler
{
    UFUNCTION(BlueprintOverride)
    void OnASHandle(UBaseProtobufMsgObject message)
    {
        auto packet = GetPacket(message);
        // 在此处添加 AngelScript 处理逻辑
        UNeonClientSysMgr::Get().ShopDataSys.OnReceiveS2CShopGoodsShelvesOffListReadMsg(packet);
    }

    US2CShopGoodsShelvesOffListReadMsgObject GetPacket(UBaseProtobufMsgObject message)
    {
        return Cast<US2CShopGoodsShelvesOffListReadMsgObject>(message);
    }
}
