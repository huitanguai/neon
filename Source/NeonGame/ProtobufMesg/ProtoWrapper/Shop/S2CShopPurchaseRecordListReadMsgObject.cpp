// 自动生成，请勿修改！
#include "S2CShopPurchaseRecordListReadMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CShopPurchaseRecordListReadMsgObject::US2CShopPurchaseRecordListReadMsgObject()
{
}

void US2CShopPurchaseRecordListReadMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CShopPurchaseRecordListReadMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CShopPurchaseRecordListReadMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 US2CShopPurchaseRecordListReadMsgObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void US2CShopPurchaseRecordListReadMsgObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// ShopID start

int32 US2CShopPurchaseRecordListReadMsgObject::GetShopID() const
{
    return ProtobufMessage.shopid();
}

void US2CShopPurchaseRecordListReadMsgObject::SetShopID(int32 Value)
{
    ProtobufMessage.set_shopid(Value);
}
// ShopID end


// PurchaseRecordList start

int32 US2CShopPurchaseRecordListReadMsgObject::SizePurchaseRecordList()
{
    return ProtobufMessage.purchaserecordlist().size();
}

bool US2CShopPurchaseRecordListReadMsgObject::EmptyPurchaseRecordList()
{
    return ProtobufMessage.purchaserecordlist().empty();
}

UShopItemPurchaseRecordObject* US2CShopPurchaseRecordListReadMsgObject::AddPurchaseRecordList()
{
    auto Message = ProtobufMessage.mutable_purchaserecordlist()->Add();
    auto RawObj = ObjectCache->GetOrCreate(Message, UShopItemPurchaseRecordObject::StaticClass());
    auto Obj = Cast<UShopItemPurchaseRecordObject>(RawObj);
    Obj->SetProtobufMessage(Message);
    return Obj;
}

void US2CShopPurchaseRecordListReadMsgObject::ClearPurchaseRecordList()
{
    for (auto& Iter : *ProtobufMessage.mutable_purchaserecordlist())
    {
        ObjectCache->DeleteCache(&Iter);
    }
    ProtobufMessage.mutable_purchaserecordlist()->Clear();
}

UShopItemPurchaseRecordObject* US2CShopPurchaseRecordListReadMsgObject::GetPurchaseRecordList(int32 Index)
{
    auto& Ref = ProtobufMessage.mutable_purchaserecordlist()->at(Index);
    auto RawObj = ObjectCache->GetOrCreate(&Ref, UShopItemPurchaseRecordObject::StaticClass());
    auto Obj = Cast<UShopItemPurchaseRecordObject>(RawObj);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}
// PurchaseRecordList end

