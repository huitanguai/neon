// 自动生成，请勿修改！
#include "CSCraftItemRspObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSCraftItemRspObject::UCSCraftItemRspObject()
{
}

void UCSCraftItemRspObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSCraftItemRspObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSCraftItemRspObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 UCSCraftItemRspObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void UCSCraftItemRspObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// ItemList start

int32 UCSCraftItemRspObject::SizeItemList()
{
    return ProtobufMessage.itemlist().size();
}

bool UCSCraftItemRspObject::EmptyItemList()
{
    return ProtobufMessage.itemlist().empty();
}

UInventoryItemInfoObject* UCSCraftItemRspObject::AddItemList()
{
    auto Message = ProtobufMessage.mutable_itemlist()->Add();
    auto RawObj = ObjectCache->GetOrCreate(Message, UInventoryItemInfoObject::StaticClass());
    auto Obj = Cast<UInventoryItemInfoObject>(RawObj);
    Obj->SetProtobufMessage(Message);
    return Obj;
}

void UCSCraftItemRspObject::ClearItemList()
{
    for (auto& Iter : *ProtobufMessage.mutable_itemlist())
    {
        ObjectCache->DeleteCache(&Iter);
    }
    ProtobufMessage.mutable_itemlist()->Clear();
}

UInventoryItemInfoObject* UCSCraftItemRspObject::GetItemList(int32 Index)
{
    auto& Ref = ProtobufMessage.mutable_itemlist()->at(Index);
    auto RawObj = ObjectCache->GetOrCreate(&Ref, UInventoryItemInfoObject::StaticClass());
    auto Obj = Cast<UInventoryItemInfoObject>(RawObj);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}
// ItemList end

