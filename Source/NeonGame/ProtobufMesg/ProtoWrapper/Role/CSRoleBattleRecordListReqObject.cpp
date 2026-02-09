// 自动生成，请勿修改！
#include "CSRoleBattleRecordListReqObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSRoleBattleRecordListReqObject::UCSRoleBattleRecordListReqObject()
{
}

void UCSRoleBattleRecordListReqObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSRoleBattleRecordListReqObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSRoleBattleRecordListReqObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}
