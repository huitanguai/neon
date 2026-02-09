// 自动生成，请勿修改！
#include "S2CShopBatchItemPurchaseMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CShopBatchItemPurchaseMsgObject::US2CShopBatchItemPurchaseMsgObject()
{
}

void US2CShopBatchItemPurchaseMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CShopBatchItemPurchaseMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CShopBatchItemPurchaseMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 US2CShopBatchItemPurchaseMsgObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void US2CShopBatchItemPurchaseMsgObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// SuccessList start

int32 US2CShopBatchItemPurchaseMsgObject::SizeSuccessList()
{
    return ProtobufMessage.successlist().size();
}

bool US2CShopBatchItemPurchaseMsgObject::EmptySuccessList()
{
    return ProtobufMessage.successlist().empty();
}

UShopItemPurchaseParamObject* US2CShopBatchItemPurchaseMsgObject::AddSuccessList()
{
    auto Message = ProtobufMessage.mutable_successlist()->Add();
    auto RawObj = ObjectCache->GetOrCreate(Message, UShopItemPurchaseParamObject::StaticClass());
    auto Obj = Cast<UShopItemPurchaseParamObject>(RawObj);
    Obj->SetProtobufMessage(Message);
    return Obj;
}

void US2CShopBatchItemPurchaseMsgObject::ClearSuccessList()
{
    for (auto& Iter : *ProtobufMessage.mutable_successlist())
    {
        ObjectCache->DeleteCache(&Iter);
    }
    ProtobufMessage.mutable_successlist()->Clear();
}

UShopItemPurchaseParamObject* US2CShopBatchItemPurchaseMsgObject::GetSuccessList(int32 Index)
{
    auto& Ref = ProtobufMessage.mutable_successlist()->at(Index);
    auto RawObj = ObjectCache->GetOrCreate(&Ref, UShopItemPurchaseParamObject::StaticClass());
    auto Obj = Cast<UShopItemPurchaseParamObject>(RawObj);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}
// SuccessList end


// FailureList start

int32 US2CShopBatchItemPurchaseMsgObject::SizeFailureList()
{
    return ProtobufMessage.failurelist().size();
}

bool US2CShopBatchItemPurchaseMsgObject::EmptyFailureList()
{
    return ProtobufMessage.failurelist().empty();
}

UShopItemPurchaseParamObject* US2CShopBatchItemPurchaseMsgObject::AddFailureList()
{
    auto Message = ProtobufMessage.mutable_failurelist()->Add();
    auto RawObj = ObjectCache->GetOrCreate(Message, UShopItemPurchaseParamObject::StaticClass());
    auto Obj = Cast<UShopItemPurchaseParamObject>(RawObj);
    Obj->SetProtobufMessage(Message);
    return Obj;
}

void US2CShopBatchItemPurchaseMsgObject::ClearFailureList()
{
    for (auto& Iter : *ProtobufMessage.mutable_failurelist())
    {
        ObjectCache->DeleteCache(&Iter);
    }
    ProtobufMessage.mutable_failurelist()->Clear();
}

UShopItemPurchaseParamObject* US2CShopBatchItemPurchaseMsgObject::GetFailureList(int32 Index)
{
    auto& Ref = ProtobufMessage.mutable_failurelist()->at(Index);
    auto RawObj = ObjectCache->GetOrCreate(&Ref, UShopItemPurchaseParamObject::StaticClass());
    auto Obj = Cast<UShopItemPurchaseParamObject>(RawObj);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}
// FailureList end


// PurchaseRecordList start

int32 US2CShopBatchItemPurchaseMsgObject::SizePurchaseRecordList()
{
    return ProtobufMessage.purchaserecordlist().size();
}

bool US2CShopBatchItemPurchaseMsgObject::EmptyPurchaseRecordList()
{
    return ProtobufMessage.purchaserecordlist().empty();
}

UShopItemPurchaseRecordObject* US2CShopBatchItemPurchaseMsgObject::AddPurchaseRecordList()
{
    auto Message = ProtobufMessage.mutable_purchaserecordlist()->Add();
    auto RawObj = ObjectCache->GetOrCreate(Message, UShopItemPurchaseRecordObject::StaticClass());
    auto Obj = Cast<UShopItemPurchaseRecordObject>(RawObj);
    Obj->SetProtobufMessage(Message);
    return Obj;
}

void US2CShopBatchItemPurchaseMsgObject::ClearPurchaseRecordList()
{
    for (auto& Iter : *ProtobufMessage.mutable_purchaserecordlist())
    {
        ObjectCache->DeleteCache(&Iter);
    }
    ProtobufMessage.mutable_purchaserecordlist()->Clear();
}

UShopItemPurchaseRecordObject* US2CShopBatchItemPurchaseMsgObject::GetPurchaseRecordList(int32 Index)
{
    auto& Ref = ProtobufMessage.mutable_purchaserecordlist()->at(Index);
    auto RawObj = ObjectCache->GetOrCreate(&Ref, UShopItemPurchaseRecordObject::StaticClass());
    auto Obj = Cast<UShopItemPurchaseRecordObject>(RawObj);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}
// PurchaseRecordList end

