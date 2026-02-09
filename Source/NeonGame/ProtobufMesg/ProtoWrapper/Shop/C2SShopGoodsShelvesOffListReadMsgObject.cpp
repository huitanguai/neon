// 自动生成，请勿修改！
#include "C2SShopGoodsShelvesOffListReadMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UC2SShopGoodsShelvesOffListReadMsgObject::UC2SShopGoodsShelvesOffListReadMsgObject()
{
}

void UC2SShopGoodsShelvesOffListReadMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UC2SShopGoodsShelvesOffListReadMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UC2SShopGoodsShelvesOffListReadMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ShopID start

int32 UC2SShopGoodsShelvesOffListReadMsgObject::GetShopID() const
{
    return ProtobufMessage.shopid();
}

void UC2SShopGoodsShelvesOffListReadMsgObject::SetShopID(int32 Value)
{
    ProtobufMessage.set_shopid(Value);
}
// ShopID end

