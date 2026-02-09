// 自动生成，请勿修改！
#include "CSRecycleItemReqObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSRecycleItemReqObject::UCSRecycleItemReqObject()
{
}

void UCSRecycleItemReqObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSRecycleItemReqObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSRecycleItemReqObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ItemList start

int32 UCSRecycleItemReqObject::SizeItemList()
{
    return ProtobufMessage.itemlist().size();
}

bool UCSRecycleItemReqObject::EmptyItemList()
{
    return ProtobufMessage.itemlist().empty();
}

UInventoryItemInfoObject* UCSRecycleItemReqObject::AddItemList()
{
    auto Message = ProtobufMessage.mutable_itemlist()->Add();
    auto RawObj = ObjectCache->GetOrCreate(Message, UInventoryItemInfoObject::StaticClass());
    auto Obj = Cast<UInventoryItemInfoObject>(RawObj);
    Obj->SetProtobufMessage(Message);
    return Obj;
}

void UCSRecycleItemReqObject::ClearItemList()
{
    for (auto& Iter : *ProtobufMessage.mutable_itemlist())
    {
        ObjectCache->DeleteCache(&Iter);
    }
    ProtobufMessage.mutable_itemlist()->Clear();
}

UInventoryItemInfoObject* UCSRecycleItemReqObject::GetItemList(int32 Index)
{
    auto& Ref = ProtobufMessage.mutable_itemlist()->at(Index);
    auto RawObj = ObjectCache->GetOrCreate(&Ref, UInventoryItemInfoObject::StaticClass());
    auto Obj = Cast<UInventoryItemInfoObject>(RawObj);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}
// ItemList end

