// 自动生成，请勿修改！
#include "CSDSATaskUnitFinishReqObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSDSATaskUnitFinishReqObject::UCSDSATaskUnitFinishReqObject()
{
}

void UCSDSATaskUnitFinishReqObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSDSATaskUnitFinishReqObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSDSATaskUnitFinishReqObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ds_id start

int32 UCSDSATaskUnitFinishReqObject::Getds_id() const
{
    return ProtobufMessage.ds_id();
}

void UCSDSATaskUnitFinishReqObject::Setds_id(int32 Value)
{
    ProtobufMessage.set_ds_id(Value);
}
// ds_id end


// config_id start

int32 UCSDSATaskUnitFinishReqObject::Getconfig_id() const
{
    return ProtobufMessage.config_id();
}

void UCSDSATaskUnitFinishReqObject::Setconfig_id(int32 Value)
{
    ProtobufMessage.set_config_id(Value);
}
// config_id end


// task_unit_id start

int32 UCSDSATaskUnitFinishReqObject::Gettask_unit_id() const
{
    return ProtobufMessage.task_unit_id();
}

void UCSDSATaskUnitFinishReqObject::Settask_unit_id(int32 Value)
{
    ProtobufMessage.set_task_unit_id(Value);
}
// task_unit_id end


// player_id start

int64 UCSDSATaskUnitFinishReqObject::Getplayer_id() const
{
    return ProtobufMessage.player_id();
}

void UCSDSATaskUnitFinishReqObject::Setplayer_id(int64 Value)
{
    ProtobufMessage.set_player_id(Value);
}
// player_id end

