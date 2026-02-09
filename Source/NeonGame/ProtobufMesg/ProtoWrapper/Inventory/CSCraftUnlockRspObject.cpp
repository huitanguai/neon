// 自动生成，请勿修改！
#include "CSCraftUnlockRspObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSCraftUnlockRspObject::UCSCraftUnlockRspObject()
{
}

void UCSCraftUnlockRspObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSCraftUnlockRspObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSCraftUnlockRspObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 UCSCraftUnlockRspObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void UCSCraftUnlockRspObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// ItemCfgID start

int32 UCSCraftUnlockRspObject::GetItemCfgID() const
{
    return ProtobufMessage.itemcfgid();
}

void UCSCraftUnlockRspObject::SetItemCfgID(int32 Value)
{
    ProtobufMessage.set_itemcfgid(Value);
}
// ItemCfgID end

