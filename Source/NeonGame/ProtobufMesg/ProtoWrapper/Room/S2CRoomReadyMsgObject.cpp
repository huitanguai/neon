// 自动生成，请勿修改！
#include "S2CRoomReadyMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CRoomReadyMsgObject::US2CRoomReadyMsgObject()
{
}

void US2CRoomReadyMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CRoomReadyMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CRoomReadyMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 US2CRoomReadyMsgObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void US2CRoomReadyMsgObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// ReadyStatus start

int32 US2CRoomReadyMsgObject::GetReadyStatus() const
{
    return ProtobufMessage.readystatus();
}

void US2CRoomReadyMsgObject::SetReadyStatus(int32 Value)
{
    ProtobufMessage.set_readystatus(Value);
}
// ReadyStatus end

