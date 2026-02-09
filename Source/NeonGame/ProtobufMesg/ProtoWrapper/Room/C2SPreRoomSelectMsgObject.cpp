// 自动生成，请勿修改！
#include "C2SPreRoomSelectMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UC2SPreRoomSelectMsgObject::UC2SPreRoomSelectMsgObject()
{
}

void UC2SPreRoomSelectMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UC2SPreRoomSelectMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UC2SPreRoomSelectMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// Select start

int32 UC2SPreRoomSelectMsgObject::GetSelect() const
{
    return ProtobufMessage.select();
}

void UC2SPreRoomSelectMsgObject::SetSelect(int32 Value)
{
    ProtobufMessage.set_select(Value);
}
// Select end

