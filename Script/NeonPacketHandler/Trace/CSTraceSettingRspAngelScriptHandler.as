// 本文件由脚本自动生成
// 仅生成一次，如需重新生成请删除
// 源文件: trace.proto

class UCSTraceSettingRspAngelScriptHandler : UNeonBasePacketHandler
{
    UFUNCTION(BlueprintOverride)
    void OnASHandle(UBaseProtobufMsgObject message)
    {
       //  auto packet = GetPacket(message);
       //  在此处添加 AngelScript 处理逻辑
        UNeonItemTrackingSystem NeonItemTrackSys = UNeonClientSysMgr::Get().NeonItemTrackSys;
        if(IsValid(NeonItemTrackSys))
        {
            NeonItemTrackSys.OnReceiveCSTraceSettingRsp();
        }
    }
}
