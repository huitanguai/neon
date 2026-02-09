// 自动生成，请勿修改！
#include "C2SQueryPlayModeCfgMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UC2SQueryPlayModeCfgMsgObject::UC2SQueryPlayModeCfgMsgObject()
{
}

void UC2SQueryPlayModeCfgMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UC2SQueryPlayModeCfgMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UC2SQueryPlayModeCfgMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}
