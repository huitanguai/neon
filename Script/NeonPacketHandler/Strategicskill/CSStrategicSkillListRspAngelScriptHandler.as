// 本文件由脚本自动生成
// 仅生成一次，如需重新生成请删除
// 源文件: StrategicSkill.proto

class UCSStrategicSkillListRspAngelScriptHandler : UNeonBasePacketHandler
{
    UFUNCTION(BlueprintOverride)
    void OnASHandle(UBaseProtobufMsgObject message)
    {
       auto packet = GetPacket(message);
       UNeonClientSysMgr::Get().NeonUltimateSys.OnReceiveUltimateList(packet);
       
    }

    UCSStrategicSkillListRspObject GetPacket(UBaseProtobufMsgObject message)
    {
        return Cast<UCSStrategicSkillListRspObject>(message);
    }

}
