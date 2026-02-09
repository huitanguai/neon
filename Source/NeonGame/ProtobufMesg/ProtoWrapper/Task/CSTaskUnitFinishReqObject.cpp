// 自动生成，请勿修改！
#include "CSTaskUnitFinishReqObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSTaskUnitFinishReqObject::UCSTaskUnitFinishReqObject()
{
}

void UCSTaskUnitFinishReqObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSTaskUnitFinishReqObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSTaskUnitFinishReqObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// config_id start

int32 UCSTaskUnitFinishReqObject::Getconfig_id() const
{
    return ProtobufMessage.config_id();
}

void UCSTaskUnitFinishReqObject::Setconfig_id(int32 Value)
{
    ProtobufMessage.set_config_id(Value);
}
// config_id end


// task_unit_id start

int32 UCSTaskUnitFinishReqObject::Gettask_unit_id() const
{
    return ProtobufMessage.task_unit_id();
}

void UCSTaskUnitFinishReqObject::Settask_unit_id(int32 Value)
{
    ProtobufMessage.set_task_unit_id(Value);
}
// task_unit_id end

