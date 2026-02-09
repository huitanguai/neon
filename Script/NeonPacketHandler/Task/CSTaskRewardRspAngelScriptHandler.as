// 本文件由脚本自动生成
// 仅生成一次，如需重新生成请删除
// 源文件: task.proto

class UCSTaskRewardRspAngelScriptHandler : UNeonBasePacketHandler
{
    UFUNCTION(BlueprintOverride)
    void OnASHandle(UBaseProtobufMsgObject message)
    {
       auto packet = GetPacket(message);
       //  在此处添加 AngelScript 处理逻辑
       UTaskSystemMgr::Get().ResponseTaskRewardMsg(packet);
    }

    UCSTaskRewardRspObject GetPacket(UBaseProtobufMsgObject message)
    {
        return Cast<UCSTaskRewardRspObject>(message);
    }
}
