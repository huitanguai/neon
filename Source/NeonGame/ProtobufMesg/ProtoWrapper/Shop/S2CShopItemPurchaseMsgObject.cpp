// 自动生成，请勿修改！
#include "S2CShopItemPurchaseMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CShopItemPurchaseMsgObject::US2CShopItemPurchaseMsgObject()
{
}

void US2CShopItemPurchaseMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CShopItemPurchaseMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CShopItemPurchaseMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 US2CShopItemPurchaseMsgObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void US2CShopItemPurchaseMsgObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// ItemPurchaseRecord start

UShopItemPurchaseRecordObject* US2CShopItemPurchaseMsgObject::MutableItemPurchaseRecord()
{
    auto Msg = ProtobufMessage.mutable_itempurchaserecord();
    auto RawObj = ObjectCache->GetOrCreate(Msg, UShopItemPurchaseRecordObject::StaticClass());
    auto Obj = Cast<UShopItemPurchaseRecordObject>(RawObj);
    Obj->SetProtobufMessage(Msg);
    return Obj;
}
// ItemPurchaseRecord end


// GoodsID start

int32 US2CShopItemPurchaseMsgObject::GetGoodsID() const
{
    return ProtobufMessage.goodsid();
}

void US2CShopItemPurchaseMsgObject::SetGoodsID(int32 Value)
{
    ProtobufMessage.set_goodsid(Value);
}
// GoodsID end


// Count start

int32 US2CShopItemPurchaseMsgObject::GetCount() const
{
    return ProtobufMessage.count();
}

void US2CShopItemPurchaseMsgObject::SetCount(int32 Value)
{
    ProtobufMessage.set_count(Value);
}
// Count end

