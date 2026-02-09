// 自动生成，请勿修改！
#include "S2CSlotListNotifyMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CSlotListNotifyMsgObject::US2CSlotListNotifyMsgObject()
{
}

void US2CSlotListNotifyMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CSlotListNotifyMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CSlotListNotifyMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// SlotItemList start

int32 US2CSlotListNotifyMsgObject::SizeSlotItemList()
{
    return ProtobufMessage.slotitemlist().size();
}

bool US2CSlotListNotifyMsgObject::EmptySlotItemList()
{
    return ProtobufMessage.slotitemlist().empty();
}

USlotItemInfoObject* US2CSlotListNotifyMsgObject::AddSlotItemList()
{
    auto Message = ProtobufMessage.mutable_slotitemlist()->Add();
    auto RawObj = ObjectCache->GetOrCreate(Message, USlotItemInfoObject::StaticClass());
    auto Obj = Cast<USlotItemInfoObject>(RawObj);
    Obj->SetProtobufMessage(Message);
    return Obj;
}

void US2CSlotListNotifyMsgObject::ClearSlotItemList()
{
    for (auto& Iter : *ProtobufMessage.mutable_slotitemlist())
    {
        ObjectCache->DeleteCache(&Iter);
    }
    ProtobufMessage.mutable_slotitemlist()->Clear();
}

USlotItemInfoObject* US2CSlotListNotifyMsgObject::GetSlotItemList(int32 Index)
{
    auto& Ref = ProtobufMessage.mutable_slotitemlist()->at(Index);
    auto RawObj = ObjectCache->GetOrCreate(&Ref, USlotItemInfoObject::StaticClass());
    auto Obj = Cast<USlotItemInfoObject>(RawObj);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}
// SlotItemList end

