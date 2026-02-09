// 客户端和ds都要用的as层消息转发机制
class UNeonPbMesgHandleSubSystem : UPbHelperSubsystem
{
    
    private UNeonPacketHandlerDispatch NeonPacketHandlerDispatch;

    UFUNCTION(BlueprintOverride)
    private void OnPostInit()
    {
        NeonPacketHandlerDispatch = NewObject(this, UNeonPacketHandlerDispatch);
    }

    UFUNCTION(BlueprintOverride)
    private void OnPreDestroy()
    {
        NeonPacketHandlerDispatch = nullptr;
    }

    UFUNCTION(BlueprintOverride)
    private void OnReceiveProtobufMessage(UBaseProtobufMsgObject message, int32 PbMesgID)
    {
        auto handler = NeonPacketHandlerDispatch.Dispatch(PbMesgID, this);
        if (handler == nullptr)
        {
            Warning(f"找不到AsHandler的PbMesg: MesgID={PbMesgID}, mesg={message.SerializeToJsonString()}");
            return;
        }
        // Log(f"UNeonPbMesgHandleSubSystem::OnReceiveProtobufMessage Receive Message PbMesgID={PbMesgID}");
        handler.OnASHandle(message);
    }


}