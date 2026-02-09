// 本文件由脚本自动生成
// 仅生成一次，如需重新生成请删除
// 源文件: inventory.proto

class US2CSellItemFromDepotByPosMsgAngelScriptHandler : UNeonBasePacketHandler
{
	UFUNCTION(BlueprintOverride)
	void OnASHandle(UBaseProtobufMsgObject message)
	{
		auto packet = GetPacket(message);

		auto ErrCode = packet.GetErrorCode();
		if (ErrCode != UProtoErrorCode::Success())
		{
			Error(f"物品出售失败, ErrCode:{ErrCode}");
			if(ErrCode == UProtoErrorCode::ItemCannotSell())
			{
				auto TipText = NeonL10N::GetCodeText("SellItem_FailCosItemCannotSell");
            	//auto ItemName = DTConfigUtil::GetItemCfgByID(packet.GetItemCfgID()).Name;
				ClientGameUitls::ShowCommonTips(TipText);
			}
			return;
		}
		else
		{
			//物品出售后，数据更新已经在别的协议中处理过，此处只负责显示tips。
			auto RawText = NeonL10N::GetCodeText("SellItem_SuccFinishSellItem");
            auto ItemName = DTConfigUtil::GetItemCfgByID(packet.GetItemCfgID()).Name;
			ClientGameUitls::ShowCommonTips(FText::Format(RawText, ItemName, packet.GetSellCount()));
		}
	}

	US2CSellItemFromDepotByPosMsgObject GetPacket(UBaseProtobufMsgObject message)
    {
        return Cast<US2CSellItemFromDepotByPosMsgObject>(message);
    }
}
