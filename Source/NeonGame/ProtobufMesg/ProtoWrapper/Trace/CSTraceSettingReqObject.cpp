// 自动生成，请勿修改！
#include "CSTraceSettingReqObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSTraceSettingReqObject::UCSTraceSettingReqObject()
{
}

void UCSTraceSettingReqObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSTraceSettingReqObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSTraceSettingReqObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// key start

int64 UCSTraceSettingReqObject::Getkey() const
{
    return ProtobufMessage.key();
}

void UCSTraceSettingReqObject::Setkey(int64 Value)
{
    ProtobufMessage.set_key(Value);
}
// key end


// value start

int32 UCSTraceSettingReqObject::Getvalue() const
{
    return ProtobufMessage.value();
}

void UCSTraceSettingReqObject::Setvalue(int32 Value)
{
    ProtobufMessage.set_value(Value);
}
// value end

