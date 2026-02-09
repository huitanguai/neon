// 自动生成，请勿修改！
#include "C2SShopPurchaseRecordListReadMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UC2SShopPurchaseRecordListReadMsgObject::UC2SShopPurchaseRecordListReadMsgObject()
{
}

void UC2SShopPurchaseRecordListReadMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UC2SShopPurchaseRecordListReadMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UC2SShopPurchaseRecordListReadMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ShopID start

int32 UC2SShopPurchaseRecordListReadMsgObject::GetShopID() const
{
    return ProtobufMessage.shopid();
}

void UC2SShopPurchaseRecordListReadMsgObject::SetShopID(int32 Value)
{
    ProtobufMessage.set_shopid(Value);
}
// ShopID end

