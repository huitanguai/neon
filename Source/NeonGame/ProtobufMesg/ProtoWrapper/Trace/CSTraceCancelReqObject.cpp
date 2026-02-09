// 自动生成，请勿修改！
#include "CSTraceCancelReqObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSTraceCancelReqObject::UCSTraceCancelReqObject()
{
}

void UCSTraceCancelReqObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSTraceCancelReqObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSTraceCancelReqObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// key start

int64 UCSTraceCancelReqObject::Getkey() const
{
    return ProtobufMessage.key();
}

void UCSTraceCancelReqObject::Setkey(int64 Value)
{
    ProtobufMessage.set_key(Value);
}
// key end


// value start

int32 UCSTraceCancelReqObject::Getvalue() const
{
    return ProtobufMessage.value();
}

void UCSTraceCancelReqObject::Setvalue(int32 Value)
{
    ProtobufMessage.set_value(Value);
}
// value end

