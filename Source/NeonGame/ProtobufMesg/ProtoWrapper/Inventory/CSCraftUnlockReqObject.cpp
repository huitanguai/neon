// 自动生成，请勿修改！
#include "CSCraftUnlockReqObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSCraftUnlockReqObject::UCSCraftUnlockReqObject()
{
}

void UCSCraftUnlockReqObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSCraftUnlockReqObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSCraftUnlockReqObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ItemCfgID start

int32 UCSCraftUnlockReqObject::GetItemCfgID() const
{
    return ProtobufMessage.itemcfgid();
}

void UCSCraftUnlockReqObject::SetItemCfgID(int32 Value)
{
    ProtobufMessage.set_itemcfgid(Value);
}
// ItemCfgID end

