// 自动生成，请勿修改！
#include "C2SFinishSyncRoleInitDataMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UC2SFinishSyncRoleInitDataMsgObject::UC2SFinishSyncRoleInitDataMsgObject()
{
}

void UC2SFinishSyncRoleInitDataMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UC2SFinishSyncRoleInitDataMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UC2SFinishSyncRoleInitDataMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}
