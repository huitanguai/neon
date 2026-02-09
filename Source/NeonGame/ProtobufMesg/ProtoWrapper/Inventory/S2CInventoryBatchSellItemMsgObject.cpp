// 自动生成，请勿修改！
#include "S2CInventoryBatchSellItemMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CInventoryBatchSellItemMsgObject::US2CInventoryBatchSellItemMsgObject()
{
}

void US2CInventoryBatchSellItemMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CInventoryBatchSellItemMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CInventoryBatchSellItemMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 US2CInventoryBatchSellItemMsgObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void US2CInventoryBatchSellItemMsgObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// Item start

UInventoryItemInfoObject* US2CInventoryBatchSellItemMsgObject::MutableItem()
{
    auto Msg = ProtobufMessage.mutable_item();
    auto RawObj = ObjectCache->GetOrCreate(Msg, UInventoryItemInfoObject::StaticClass());
    auto Obj = Cast<UInventoryItemInfoObject>(RawObj);
    Obj->SetProtobufMessage(Msg);
    return Obj;
}
// Item end

