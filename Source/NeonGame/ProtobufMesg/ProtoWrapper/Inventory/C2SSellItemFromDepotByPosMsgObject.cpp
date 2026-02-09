// 自动生成，请勿修改！
#include "C2SSellItemFromDepotByPosMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UC2SSellItemFromDepotByPosMsgObject::UC2SSellItemFromDepotByPosMsgObject()
{
}

void UC2SSellItemFromDepotByPosMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UC2SSellItemFromDepotByPosMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UC2SSellItemFromDepotByPosMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// GridPos start

int32 UC2SSellItemFromDepotByPosMsgObject::GetGridPos() const
{
    return ProtobufMessage.gridpos();
}

void UC2SSellItemFromDepotByPosMsgObject::SetGridPos(int32 Value)
{
    ProtobufMessage.set_gridpos(Value);
}
// GridPos end


// Count start

int32 UC2SSellItemFromDepotByPosMsgObject::GetCount() const
{
    return ProtobufMessage.count();
}

void UC2SSellItemFromDepotByPosMsgObject::SetCount(int32 Value)
{
    ProtobufMessage.set_count(Value);
}
// Count end

