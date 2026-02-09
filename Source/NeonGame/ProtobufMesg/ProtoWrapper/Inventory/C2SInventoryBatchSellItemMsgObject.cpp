// 自动生成，请勿修改！
#include "C2SInventoryBatchSellItemMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UC2SInventoryBatchSellItemMsgObject::UC2SInventoryBatchSellItemMsgObject()
{
}

void UC2SInventoryBatchSellItemMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UC2SInventoryBatchSellItemMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UC2SInventoryBatchSellItemMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// GridPos start

int32 UC2SInventoryBatchSellItemMsgObject::SizeGridPos()
{
    return ProtobufMessage.gridpos().size();
}

bool UC2SInventoryBatchSellItemMsgObject::EmptyGridPos()
{
    return ProtobufMessage.gridpos().empty();
}

void UC2SInventoryBatchSellItemMsgObject::AddGridPos(int32 Value)
{
    ProtobufMessage.mutable_gridpos()->Add(Value);
}

void UC2SInventoryBatchSellItemMsgObject::ClearGridPos()
{
    ProtobufMessage.mutable_gridpos()->Clear();
}

int32 UC2SInventoryBatchSellItemMsgObject::GetGridPos(const int32 Index)
{
    return ProtobufMessage.gridpos().at(Index);
}
// GridPos end

