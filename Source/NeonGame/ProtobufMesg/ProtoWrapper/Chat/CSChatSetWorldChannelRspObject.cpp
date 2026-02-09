// 自动生成，请勿修改！
#include "CSChatSetWorldChannelRspObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSChatSetWorldChannelRspObject::UCSChatSetWorldChannelRspObject()
{
}

void UCSChatSetWorldChannelRspObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSChatSetWorldChannelRspObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSChatSetWorldChannelRspObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// error_code start

int32 UCSChatSetWorldChannelRspObject::Geterror_code() const
{
    return ProtobufMessage.error_code();
}

void UCSChatSetWorldChannelRspObject::Seterror_code(int32 Value)
{
    ProtobufMessage.set_error_code(Value);
}
// error_code end

