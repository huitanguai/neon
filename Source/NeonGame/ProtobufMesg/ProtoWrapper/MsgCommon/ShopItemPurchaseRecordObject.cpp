// 自动生成，请勿修改！
#include "ShopItemPurchaseRecordObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UShopItemPurchaseRecordObject::UShopItemPurchaseRecordObject()
    : Message(nullptr)
{
}

void UShopItemPurchaseRecordObject::SetProtobufMessage(PBMsg::ShopItemPurchaseRecord* Msg)
{
    Message = Msg;
}

// 获取GoodsID字段的值
int32 UShopItemPurchaseRecordObject::GetGoodsID() const
{
    return Message->goodsid();
}

// 设置GoodsID字段的值
void UShopItemPurchaseRecordObject::SetGoodsID(int32 Value)
{
    Message->set_goodsid(Value);
}

// 获取PurchaseCount字段的值
int32 UShopItemPurchaseRecordObject::GetPurchaseCount() const
{
    return Message->purchasecount();
}

// 设置PurchaseCount字段的值
void UShopItemPurchaseRecordObject::SetPurchaseCount(int32 Value)
{
    Message->set_purchasecount(Value);
}


UShopItemPurchaseRecordObject* UShopItemPurchaseRecordObject::CreateFrom(UShopItemPurchaseRecordObject* Source, UObject* Outer)
{
    UShopItemPurchaseRecordObject* NewObj = NewObject<UShopItemPurchaseRecordObject>(Outer);
    NewObj->IsStandaloneObject = true;
    NewObj->Message = new PBMsg::ShopItemPurchaseRecord();
    NewObj->Message->CopyFrom(*Source->GetProtobufMessage());
    return NewObj;
}

bool UShopItemPurchaseRecordObject::ExportTo(UShopItemPurchaseRecordObject* Dest) const
{
    if (!Dest) return false;
    auto DestPBMsgPtr = Dest->GetProtobufMessage();
    if (!DestPBMsgPtr) return false;
    if (!Message) return false;
    DestPBMsgPtr->CopyFrom(*Message);
    return true;
}

void UShopItemPurchaseRecordObject::BeginDestroy()
{
    if (Message && IsStandaloneObject)
    {
        delete Message;
    }
    Super::BeginDestroy();
}
