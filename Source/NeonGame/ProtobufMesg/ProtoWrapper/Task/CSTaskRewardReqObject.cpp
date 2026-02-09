// 自动生成，请勿修改！
#include "CSTaskRewardReqObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSTaskRewardReqObject::UCSTaskRewardReqObject()
{
}

void UCSTaskRewardReqObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSTaskRewardReqObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSTaskRewardReqObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// config_id start

int32 UCSTaskRewardReqObject::Getconfig_id() const
{
    return ProtobufMessage.config_id();
}

void UCSTaskRewardReqObject::Setconfig_id(int32 Value)
{
    ProtobufMessage.set_config_id(Value);
}
// config_id end

