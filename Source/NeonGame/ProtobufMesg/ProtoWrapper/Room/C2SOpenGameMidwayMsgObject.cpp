// 自动生成，请勿修改！
#include "C2SOpenGameMidwayMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UC2SOpenGameMidwayMsgObject::UC2SOpenGameMidwayMsgObject()
{
}

void UC2SOpenGameMidwayMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UC2SOpenGameMidwayMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UC2SOpenGameMidwayMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}
