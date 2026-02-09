// 自动生成，请勿修改！
#include "ShopItemPurchaseParamObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UShopItemPurchaseParamObject::UShopItemPurchaseParamObject()
    : Message(nullptr)
{
}

void UShopItemPurchaseParamObject::SetProtobufMessage(PBMsg::ShopItemPurchaseParam* Msg)
{
    Message = Msg;
}

// 获取GoodsID字段的值
int32 UShopItemPurchaseParamObject::GetGoodsID() const
{
    return Message->goodsid();
}

// 设置GoodsID字段的值
void UShopItemPurchaseParamObject::SetGoodsID(int32 Value)
{
    Message->set_goodsid(Value);
}

// 获取Count字段的值
int32 UShopItemPurchaseParamObject::GetCount() const
{
    return Message->count();
}

// 设置Count字段的值
void UShopItemPurchaseParamObject::SetCount(int32 Value)
{
    Message->set_count(Value);
}

// 获取ShopID字段的值
int32 UShopItemPurchaseParamObject::GetShopID() const
{
    return Message->shopid();
}

// 设置ShopID字段的值
void UShopItemPurchaseParamObject::SetShopID(int32 Value)
{
    Message->set_shopid(Value);
}


UShopItemPurchaseParamObject* UShopItemPurchaseParamObject::CreateFrom(UShopItemPurchaseParamObject* Source, UObject* Outer)
{
    UShopItemPurchaseParamObject* NewObj = NewObject<UShopItemPurchaseParamObject>(Outer);
    NewObj->IsStandaloneObject = true;
    NewObj->Message = new PBMsg::ShopItemPurchaseParam();
    NewObj->Message->CopyFrom(*Source->GetProtobufMessage());
    return NewObj;
}

bool UShopItemPurchaseParamObject::ExportTo(UShopItemPurchaseParamObject* Dest) const
{
    if (!Dest) return false;
    auto DestPBMsgPtr = Dest->GetProtobufMessage();
    if (!DestPBMsgPtr) return false;
    if (!Message) return false;
    DestPBMsgPtr->CopyFrom(*Message);
    return true;
}

void UShopItemPurchaseParamObject::BeginDestroy()
{
    if (Message && IsStandaloneObject)
    {
        delete Message;
    }
    Super::BeginDestroy();
}
