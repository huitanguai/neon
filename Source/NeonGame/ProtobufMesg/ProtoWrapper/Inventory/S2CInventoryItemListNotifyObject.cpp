// 自动生成，请勿修改！
#include "S2CInventoryItemListNotifyObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CInventoryItemListNotifyObject::US2CInventoryItemListNotifyObject()
{
}

void US2CInventoryItemListNotifyObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CInventoryItemListNotifyObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CInventoryItemListNotifyObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// Type start

int32 US2CInventoryItemListNotifyObject::GetType()
{
    return static_cast<int32>(ProtobufMessage.type());
}

void US2CInventoryItemListNotifyObject::SetType(int32 Value)
{
    ProtobufMessage.set_type(static_cast<PBMsg::InventoryType>(Value));
}
// Type end


// InventoryItemList start

int32 US2CInventoryItemListNotifyObject::SizeInventoryItemList()
{
    return ProtobufMessage.inventoryitemlist().size();
}

bool US2CInventoryItemListNotifyObject::EmptyInventoryItemList()
{
    return ProtobufMessage.inventoryitemlist().empty();
}

UInventoryItemInfoObject* US2CInventoryItemListNotifyObject::AddInventoryItemList()
{
    auto Message = ProtobufMessage.mutable_inventoryitemlist()->Add();
    auto RawObj = ObjectCache->GetOrCreate(Message, UInventoryItemInfoObject::StaticClass());
    auto Obj = Cast<UInventoryItemInfoObject>(RawObj);
    Obj->SetProtobufMessage(Message);
    return Obj;
}

void US2CInventoryItemListNotifyObject::ClearInventoryItemList()
{
    for (auto& Iter : *ProtobufMessage.mutable_inventoryitemlist())
    {
        ObjectCache->DeleteCache(&Iter);
    }
    ProtobufMessage.mutable_inventoryitemlist()->Clear();
}

UInventoryItemInfoObject* US2CInventoryItemListNotifyObject::GetInventoryItemList(int32 Index)
{
    auto& Ref = ProtobufMessage.mutable_inventoryitemlist()->at(Index);
    auto RawObj = ObjectCache->GetOrCreate(&Ref, UInventoryItemInfoObject::StaticClass());
    auto Obj = Cast<UInventoryItemInfoObject>(RawObj);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}
// InventoryItemList end

