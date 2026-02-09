// 自动生成，请勿修改！
#include "CSRepairItemReqObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSRepairItemReqObject::UCSRepairItemReqObject()
{
}

void UCSRepairItemReqObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSRepairItemReqObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSRepairItemReqObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// GridPos start

int32 UCSRepairItemReqObject::SizeGridPos()
{
    return ProtobufMessage.gridpos().size();
}

bool UCSRepairItemReqObject::EmptyGridPos()
{
    return ProtobufMessage.gridpos().empty();
}

void UCSRepairItemReqObject::AddGridPos(int32 Value)
{
    ProtobufMessage.mutable_gridpos()->Add(Value);
}

void UCSRepairItemReqObject::ClearGridPos()
{
    ProtobufMessage.mutable_gridpos()->Clear();
}

int32 UCSRepairItemReqObject::GetGridPos(const int32 Index)
{
    return ProtobufMessage.gridpos().at(Index);
}
// GridPos end

