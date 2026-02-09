// 自动生成，请勿修改！
#include "C2SSlotEquipMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UC2SSlotEquipMsgObject::UC2SSlotEquipMsgObject()
{
}

void UC2SSlotEquipMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UC2SSlotEquipMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UC2SSlotEquipMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// SlotType start

int32 UC2SSlotEquipMsgObject::GetSlotType() const
{
    return ProtobufMessage.slottype();
}

void UC2SSlotEquipMsgObject::SetSlotType(int32 Value)
{
    ProtobufMessage.set_slottype(Value);
}
// SlotType end


// Count start

int32 UC2SSlotEquipMsgObject::GetCount() const
{
    return ProtobufMessage.count();
}

void UC2SSlotEquipMsgObject::SetCount(int32 Value)
{
    ProtobufMessage.set_count(Value);
}
// Count end


// CfgID start

int32 UC2SSlotEquipMsgObject::GetCfgID() const
{
    return ProtobufMessage.cfgid();
}

void UC2SSlotEquipMsgObject::SetCfgID(int32 Value)
{
    ProtobufMessage.set_cfgid(Value);
}
// CfgID end


// InstanceID start

int64 UC2SSlotEquipMsgObject::GetInstanceID() const
{
    return ProtobufMessage.instanceid();
}

void UC2SSlotEquipMsgObject::SetInstanceID(int64 Value)
{
    ProtobufMessage.set_instanceid(Value);
}
// InstanceID end

