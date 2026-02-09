// 自动生成，请勿修改！
#include "CSCraftItemReqObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSCraftItemReqObject::UCSCraftItemReqObject()
{
}

void UCSCraftItemReqObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSCraftItemReqObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSCraftItemReqObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ItemCfgID start

int32 UCSCraftItemReqObject::GetItemCfgID() const
{
    return ProtobufMessage.itemcfgid();
}

void UCSCraftItemReqObject::SetItemCfgID(int32 Value)
{
    ProtobufMessage.set_itemcfgid(Value);
}
// ItemCfgID end


// ItemNum start

int32 UCSCraftItemReqObject::GetItemNum() const
{
    return ProtobufMessage.itemnum();
}

void UCSCraftItemReqObject::SetItemNum(int32 Value)
{
    ProtobufMessage.set_itemnum(Value);
}
// ItemNum end

