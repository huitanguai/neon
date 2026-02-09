// 自动生成，请勿修改！
#include "CSChatSetWorldChannelReqObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSChatSetWorldChannelReqObject::UCSChatSetWorldChannelReqObject()
{
}

void UCSChatSetWorldChannelReqObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSChatSetWorldChannelReqObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSChatSetWorldChannelReqObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// open start

int32 UCSChatSetWorldChannelReqObject::Getopen() const
{
    return ProtobufMessage.open();
}

void UCSChatSetWorldChannelReqObject::Setopen(int32 Value)
{
    ProtobufMessage.set_open(Value);
}
// open end

