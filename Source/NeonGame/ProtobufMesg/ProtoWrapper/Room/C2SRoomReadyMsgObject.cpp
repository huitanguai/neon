// 自动生成，请勿修改！
#include "C2SRoomReadyMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UC2SRoomReadyMsgObject::UC2SRoomReadyMsgObject()
{
}

void UC2SRoomReadyMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UC2SRoomReadyMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UC2SRoomReadyMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ReadyStatus start

int32 UC2SRoomReadyMsgObject::GetReadyStatus() const
{
    return ProtobufMessage.readystatus();
}

void UC2SRoomReadyMsgObject::SetReadyStatus(int32 Value)
{
    ProtobufMessage.set_readystatus(Value);
}
// ReadyStatus end

