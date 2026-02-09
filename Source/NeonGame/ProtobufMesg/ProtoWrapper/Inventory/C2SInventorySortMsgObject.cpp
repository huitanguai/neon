// 自动生成，请勿修改！
#include "C2SInventorySortMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UC2SInventorySortMsgObject::UC2SInventorySortMsgObject()
{
}

void UC2SInventorySortMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UC2SInventorySortMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UC2SInventorySortMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// Type start

int32 UC2SInventorySortMsgObject::GetType()
{
    return static_cast<int32>(ProtobufMessage.type());
}

void UC2SInventorySortMsgObject::SetType(int32 Value)
{
    ProtobufMessage.set_type(static_cast<PBMsg::InventoryType>(Value));
}
// Type end

