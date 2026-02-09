// 本文件由脚本自动生成
// 仅生成一次，如需重新生成请删除
// 源文件: StrategicSkill.proto

class UCSStrategicSkillUnlockRspAngelScriptHandler : UNeonBasePacketHandler
{
    UFUNCTION(BlueprintOverride)
    void OnASHandle(UBaseProtobufMsgObject message)
    {
        auto packet = GetPacket(message);
        UNeonClientSysMgr::Get().NeonUltimateSys.OnReceiveUnlockUltimateSkill(packet);
    }

    UCSStrategicSkillUnlockRspObject GetPacket(UBaseProtobufMsgObject message)
    {
        return Cast<UCSStrategicSkillUnlockRspObject>(message);
    }

}
