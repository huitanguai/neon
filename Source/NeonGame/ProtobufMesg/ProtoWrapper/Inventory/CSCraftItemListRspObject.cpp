// 自动生成，请勿修改！
#include "CSCraftItemListRspObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSCraftItemListRspObject::UCSCraftItemListRspObject()
{
}

void UCSCraftItemListRspObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSCraftItemListRspObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSCraftItemListRspObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 UCSCraftItemListRspObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void UCSCraftItemListRspObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// ItemCfgIDList start

int32 UCSCraftItemListRspObject::SizeItemCfgIDList()
{
    return ProtobufMessage.itemcfgidlist().size();
}

bool UCSCraftItemListRspObject::EmptyItemCfgIDList()
{
    return ProtobufMessage.itemcfgidlist().empty();
}

void UCSCraftItemListRspObject::AddItemCfgIDList(int32 Value)
{
    ProtobufMessage.mutable_itemcfgidlist()->Add(Value);
}

void UCSCraftItemListRspObject::ClearItemCfgIDList()
{
    ProtobufMessage.mutable_itemcfgidlist()->Clear();
}

int32 UCSCraftItemListRspObject::GetItemCfgIDList(const int32 Index)
{
    return ProtobufMessage.itemcfgidlist().at(Index);
}
// ItemCfgIDList end

