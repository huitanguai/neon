// 自动生成，请勿修改！
#include "CSTaskUpdateNtfObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSTaskUpdateNtfObject::UCSTaskUpdateNtfObject()
{
}

void UCSTaskUpdateNtfObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSTaskUpdateNtfObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSTaskUpdateNtfObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// task start

UTaskGroupInfoObject* UCSTaskUpdateNtfObject::Mutabletask()
{
    auto Msg = ProtobufMessage.mutable_task();
    auto RawObj = ObjectCache->GetOrCreate(Msg, UTaskGroupInfoObject::StaticClass());
    auto Obj = Cast<UTaskGroupInfoObject>(RawObj);
    Obj->SetProtobufMessage(Msg);
    return Obj;
}
// task end

