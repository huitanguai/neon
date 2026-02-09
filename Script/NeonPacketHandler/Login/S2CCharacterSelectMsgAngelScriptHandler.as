// 本文件由脚本自动生成
// 仅生成一次，如需重新生成请删除
// 源文件: login.proto

class US2CCharacterSelectMsgAngelScriptHandler : UNeonBasePacketHandler
{
    UFUNCTION(BlueprintOverride)
    void OnASHandle(UBaseProtobufMsgObject message)
    {
        auto packet = GetPacket(message);
        // 在此处添加 AngelScript 处理逻辑
        UNeonCharDataSubSystem CharDataSubSystem = UNeonClientSysMgr::Get().NeonCharDataSys;
        if(IsValid(CharDataSubSystem))
        {
            CharDataSubSystem.OnReceiveS2CCharacterSelectMsg(packet);
        }

        UNeonRoleDataSubsystem RoleDataSubsystem = UNeonClientSysMgr::Get().NeonRoleSkillDataSys;
        if (IsValid(RoleDataSubsystem))
        {
            RoleDataSubsystem.OnReceiveS2CCharacterSelectMsg(packet);
        }
    }
    
    US2CCharacterSelectMsgObject GetPacket(UBaseProtobufMsgObject message)
    {
        return Cast<US2CCharacterSelectMsgObject>(message);
    }
    
}
