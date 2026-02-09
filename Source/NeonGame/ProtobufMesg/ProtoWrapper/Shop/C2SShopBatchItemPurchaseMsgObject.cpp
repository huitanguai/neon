// 自动生成，请勿修改！
#include "C2SShopBatchItemPurchaseMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UC2SShopBatchItemPurchaseMsgObject::UC2SShopBatchItemPurchaseMsgObject()
{
}

void UC2SShopBatchItemPurchaseMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UC2SShopBatchItemPurchaseMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UC2SShopBatchItemPurchaseMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// Params start

int32 UC2SShopBatchItemPurchaseMsgObject::SizeParams()
{
    return ProtobufMessage.params().size();
}

bool UC2SShopBatchItemPurchaseMsgObject::EmptyParams()
{
    return ProtobufMessage.params().empty();
}

UShopItemPurchaseParamObject* UC2SShopBatchItemPurchaseMsgObject::AddParams()
{
    auto Message = ProtobufMessage.mutable_params()->Add();
    auto RawObj = ObjectCache->GetOrCreate(Message, UShopItemPurchaseParamObject::StaticClass());
    auto Obj = Cast<UShopItemPurchaseParamObject>(RawObj);
    Obj->SetProtobufMessage(Message);
    return Obj;
}

void UC2SShopBatchItemPurchaseMsgObject::ClearParams()
{
    for (auto& Iter : *ProtobufMessage.mutable_params())
    {
        ObjectCache->DeleteCache(&Iter);
    }
    ProtobufMessage.mutable_params()->Clear();
}

UShopItemPurchaseParamObject* UC2SShopBatchItemPurchaseMsgObject::GetParams(int32 Index)
{
    auto& Ref = ProtobufMessage.mutable_params()->at(Index);
    auto RawObj = ObjectCache->GetOrCreate(&Ref, UShopItemPurchaseParamObject::StaticClass());
    auto Obj = Cast<UShopItemPurchaseParamObject>(RawObj);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}
// Params end

