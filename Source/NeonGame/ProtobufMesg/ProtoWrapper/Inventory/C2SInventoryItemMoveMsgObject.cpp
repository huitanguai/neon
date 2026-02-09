// 自动生成，请勿修改！
#include "C2SInventoryItemMoveMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UC2SInventoryItemMoveMsgObject::UC2SInventoryItemMoveMsgObject()
{
}

void UC2SInventoryItemMoveMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UC2SInventoryItemMoveMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UC2SInventoryItemMoveMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// Type start

int32 UC2SInventoryItemMoveMsgObject::GetType()
{
    return static_cast<int32>(ProtobufMessage.type());
}

void UC2SInventoryItemMoveMsgObject::SetType(int32 Value)
{
    ProtobufMessage.set_type(static_cast<PBMsg::InventoryType>(Value));
}
// Type end


// ExchangeItemList start

int32 UC2SInventoryItemMoveMsgObject::SizeExchangeItemList()
{
    return ProtobufMessage.exchangeitemlist().size();
}

bool UC2SInventoryItemMoveMsgObject::EmptyExchangeItemList()
{
    return ProtobufMessage.exchangeitemlist().empty();
}

UInventoryItemInfoObject* UC2SInventoryItemMoveMsgObject::AddExchangeItemList()
{
    auto Message = ProtobufMessage.mutable_exchangeitemlist()->Add();
    auto RawObj = ObjectCache->GetOrCreate(Message, UInventoryItemInfoObject::StaticClass());
    auto Obj = Cast<UInventoryItemInfoObject>(RawObj);
    Obj->SetProtobufMessage(Message);
    return Obj;
}

void UC2SInventoryItemMoveMsgObject::ClearExchangeItemList()
{
    for (auto& Iter : *ProtobufMessage.mutable_exchangeitemlist())
    {
        ObjectCache->DeleteCache(&Iter);
    }
    ProtobufMessage.mutable_exchangeitemlist()->Clear();
}

UInventoryItemInfoObject* UC2SInventoryItemMoveMsgObject::GetExchangeItemList(int32 Index)
{
    auto& Ref = ProtobufMessage.mutable_exchangeitemlist()->at(Index);
    auto RawObj = ObjectCache->GetOrCreate(&Ref, UInventoryItemInfoObject::StaticClass());
    auto Obj = Cast<UInventoryItemInfoObject>(RawObj);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}
// ExchangeItemList end


// TargetType start

int32 UC2SInventoryItemMoveMsgObject::GetTargetType()
{
    return static_cast<int32>(ProtobufMessage.targettype());
}

void UC2SInventoryItemMoveMsgObject::SetTargetType(int32 Value)
{
    ProtobufMessage.set_targettype(static_cast<PBMsg::InventoryType>(Value));
}
// TargetType end

