// 自动生成，请勿修改！
#include "C2SSlotBatchEquipMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UC2SSlotBatchEquipMsgObject::UC2SSlotBatchEquipMsgObject()
{
}

void UC2SSlotBatchEquipMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UC2SSlotBatchEquipMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UC2SSlotBatchEquipMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// SlotItemList start

int32 UC2SSlotBatchEquipMsgObject::SizeSlotItemList()
{
    return ProtobufMessage.slotitemlist().size();
}

bool UC2SSlotBatchEquipMsgObject::EmptySlotItemList()
{
    return ProtobufMessage.slotitemlist().empty();
}

USlotItemInfoObject* UC2SSlotBatchEquipMsgObject::AddSlotItemList()
{
    auto Message = ProtobufMessage.mutable_slotitemlist()->Add();
    auto RawObj = ObjectCache->GetOrCreate(Message, USlotItemInfoObject::StaticClass());
    auto Obj = Cast<USlotItemInfoObject>(RawObj);
    Obj->SetProtobufMessage(Message);
    return Obj;
}

void UC2SSlotBatchEquipMsgObject::ClearSlotItemList()
{
    for (auto& Iter : *ProtobufMessage.mutable_slotitemlist())
    {
        ObjectCache->DeleteCache(&Iter);
    }
    ProtobufMessage.mutable_slotitemlist()->Clear();
}

USlotItemInfoObject* UC2SSlotBatchEquipMsgObject::GetSlotItemList(int32 Index)
{
    auto& Ref = ProtobufMessage.mutable_slotitemlist()->at(Index);
    auto RawObj = ObjectCache->GetOrCreate(&Ref, USlotItemInfoObject::StaticClass());
    auto Obj = Cast<USlotItemInfoObject>(RawObj);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}
// SlotItemList end

