// 自动生成，请勿修改！
#include "S2CInventoryItemListReadMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CInventoryItemListReadMsgObject::US2CInventoryItemListReadMsgObject()
{
}

void US2CInventoryItemListReadMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CInventoryItemListReadMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CInventoryItemListReadMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 US2CInventoryItemListReadMsgObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void US2CInventoryItemListReadMsgObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// InventoryItemList start

int32 US2CInventoryItemListReadMsgObject::SizeInventoryItemList()
{
    return ProtobufMessage.inventoryitemlist().size();
}

bool US2CInventoryItemListReadMsgObject::EmptyInventoryItemList()
{
    return ProtobufMessage.inventoryitemlist().empty();
}

UInventoryItemInfoObject* US2CInventoryItemListReadMsgObject::AddInventoryItemList()
{
    auto Message = ProtobufMessage.mutable_inventoryitemlist()->Add();
    auto RawObj = ObjectCache->GetOrCreate(Message, UInventoryItemInfoObject::StaticClass());
    auto Obj = Cast<UInventoryItemInfoObject>(RawObj);
    Obj->SetProtobufMessage(Message);
    return Obj;
}

void US2CInventoryItemListReadMsgObject::ClearInventoryItemList()
{
    for (auto& Iter : *ProtobufMessage.mutable_inventoryitemlist())
    {
        ObjectCache->DeleteCache(&Iter);
    }
    ProtobufMessage.mutable_inventoryitemlist()->Clear();
}

UInventoryItemInfoObject* US2CInventoryItemListReadMsgObject::GetInventoryItemList(int32 Index)
{
    auto& Ref = ProtobufMessage.mutable_inventoryitemlist()->at(Index);
    auto RawObj = ObjectCache->GetOrCreate(&Ref, UInventoryItemInfoObject::StaticClass());
    auto Obj = Cast<UInventoryItemInfoObject>(RawObj);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}
// InventoryItemList end


// Type start

int32 US2CInventoryItemListReadMsgObject::GetType()
{
    return static_cast<int32>(ProtobufMessage.type());
}

void US2CInventoryItemListReadMsgObject::SetType(int32 Value)
{
    ProtobufMessage.set_type(static_cast<PBMsg::InventoryType>(Value));
}
// Type end

