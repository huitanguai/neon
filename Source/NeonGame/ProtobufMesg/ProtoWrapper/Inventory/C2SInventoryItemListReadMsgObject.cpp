// 自动生成，请勿修改！
#include "C2SInventoryItemListReadMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UC2SInventoryItemListReadMsgObject::UC2SInventoryItemListReadMsgObject()
{
}

void UC2SInventoryItemListReadMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UC2SInventoryItemListReadMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UC2SInventoryItemListReadMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// Type start

int32 UC2SInventoryItemListReadMsgObject::GetType()
{
    return static_cast<int32>(ProtobufMessage.type());
}

void UC2SInventoryItemListReadMsgObject::SetType(int32 Value)
{
    ProtobufMessage.set_type(static_cast<PBMsg::InventoryType>(Value));
}
// Type end

