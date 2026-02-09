// 自动生成，请勿修改！
#include "S2CSlotListReadMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CSlotListReadMsgObject::US2CSlotListReadMsgObject()
{
}

void US2CSlotListReadMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CSlotListReadMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CSlotListReadMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 US2CSlotListReadMsgObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void US2CSlotListReadMsgObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// SlotItemList start

int32 US2CSlotListReadMsgObject::SizeSlotItemList()
{
    return ProtobufMessage.slotitemlist().size();
}

bool US2CSlotListReadMsgObject::EmptySlotItemList()
{
    return ProtobufMessage.slotitemlist().empty();
}

USlotItemInfoObject* US2CSlotListReadMsgObject::AddSlotItemList()
{
    auto Message = ProtobufMessage.mutable_slotitemlist()->Add();
    auto RawObj = ObjectCache->GetOrCreate(Message, USlotItemInfoObject::StaticClass());
    auto Obj = Cast<USlotItemInfoObject>(RawObj);
    Obj->SetProtobufMessage(Message);
    return Obj;
}

void US2CSlotListReadMsgObject::ClearSlotItemList()
{
    for (auto& Iter : *ProtobufMessage.mutable_slotitemlist())
    {
        ObjectCache->DeleteCache(&Iter);
    }
    ProtobufMessage.mutable_slotitemlist()->Clear();
}

USlotItemInfoObject* US2CSlotListReadMsgObject::GetSlotItemList(int32 Index)
{
    auto& Ref = ProtobufMessage.mutable_slotitemlist()->at(Index);
    auto RawObj = ObjectCache->GetOrCreate(&Ref, USlotItemInfoObject::StaticClass());
    auto Obj = Cast<USlotItemInfoObject>(RawObj);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}
// SlotItemList end

