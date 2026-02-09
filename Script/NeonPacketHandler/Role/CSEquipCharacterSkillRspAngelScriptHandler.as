// 本文件由脚本自动生成
// 仅生成一次，如需重新生成请删除
// 源文件: role.proto

class UCSEquipCharacterSkillRspAngelScriptHandler : UNeonBasePacketHandler
{
    UFUNCTION(BlueprintOverride)
    void OnASHandle(UBaseProtobufMsgObject message)
    {
        auto packet = GetPacket(message);
        UNeonClientSysMgr::Get().NeonRoleSkillDataSys.OnReceiveRoleSkillMsg(packet);
    }

    UCSEquipCharacterSkillRspObject GetPacket(UBaseProtobufMsgObject message)
    {
        return Cast<UCSEquipCharacterSkillRspObject>(message);
    }
}
