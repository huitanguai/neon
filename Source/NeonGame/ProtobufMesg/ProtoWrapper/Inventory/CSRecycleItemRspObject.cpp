// 自动生成，请勿修改！
#include "CSRecycleItemRspObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSRecycleItemRspObject::UCSRecycleItemRspObject()
{
}

void UCSRecycleItemRspObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSRecycleItemRspObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSRecycleItemRspObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 UCSRecycleItemRspObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void UCSRecycleItemRspObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// ItemList start

int32 UCSRecycleItemRspObject::SizeItemList()
{
    return ProtobufMessage.itemlist().size();
}

bool UCSRecycleItemRspObject::EmptyItemList()
{
    return ProtobufMessage.itemlist().empty();
}

UInventoryItemInfoObject* UCSRecycleItemRspObject::AddItemList()
{
    auto Message = ProtobufMessage.mutable_itemlist()->Add();
    auto RawObj = ObjectCache->GetOrCreate(Message, UInventoryItemInfoObject::StaticClass());
    auto Obj = Cast<UInventoryItemInfoObject>(RawObj);
    Obj->SetProtobufMessage(Message);
    return Obj;
}

void UCSRecycleItemRspObject::ClearItemList()
{
    for (auto& Iter : *ProtobufMessage.mutable_itemlist())
    {
        ObjectCache->DeleteCache(&Iter);
    }
    ProtobufMessage.mutable_itemlist()->Clear();
}

UInventoryItemInfoObject* UCSRecycleItemRspObject::GetItemList(int32 Index)
{
    auto& Ref = ProtobufMessage.mutable_itemlist()->at(Index);
    auto RawObj = ObjectCache->GetOrCreate(&Ref, UInventoryItemInfoObject::StaticClass());
    auto Obj = Cast<UInventoryItemInfoObject>(RawObj);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}
// ItemList end

