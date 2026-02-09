// 自动生成，请勿修改！
#include "C2SShopItemPurchaseMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UC2SShopItemPurchaseMsgObject::UC2SShopItemPurchaseMsgObject()
{
}

void UC2SShopItemPurchaseMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UC2SShopItemPurchaseMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UC2SShopItemPurchaseMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// GoodsID start

int32 UC2SShopItemPurchaseMsgObject::GetGoodsID() const
{
    return ProtobufMessage.goodsid();
}

void UC2SShopItemPurchaseMsgObject::SetGoodsID(int32 Value)
{
    ProtobufMessage.set_goodsid(Value);
}
// GoodsID end


// Count start

int32 UC2SShopItemPurchaseMsgObject::GetCount() const
{
    return ProtobufMessage.count();
}

void UC2SShopItemPurchaseMsgObject::SetCount(int32 Value)
{
    ProtobufMessage.set_count(Value);
}
// Count end

