// 自动生成，请勿修改！
#include "C2SSlotUnequipMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UC2SSlotUnequipMsgObject::UC2SSlotUnequipMsgObject()
{
}

void UC2SSlotUnequipMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UC2SSlotUnequipMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UC2SSlotUnequipMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// SlotType start

int32 UC2SSlotUnequipMsgObject::GetSlotType() const
{
    return ProtobufMessage.slottype();
}

void UC2SSlotUnequipMsgObject::SetSlotType(int32 Value)
{
    ProtobufMessage.set_slottype(Value);
}
// SlotType end


// Count start

int32 UC2SSlotUnequipMsgObject::GetCount() const
{
    return ProtobufMessage.count();
}

void UC2SSlotUnequipMsgObject::SetCount(int32 Value)
{
    ProtobufMessage.set_count(Value);
}
// Count end

