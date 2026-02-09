// 自动生成，请勿修改！
#include "CSDSATaskUnitProgressUpdateReqObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSDSATaskUnitProgressUpdateReqObject::UCSDSATaskUnitProgressUpdateReqObject()
{
}

void UCSDSATaskUnitProgressUpdateReqObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSDSATaskUnitProgressUpdateReqObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSDSATaskUnitProgressUpdateReqObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ds_id start

int32 UCSDSATaskUnitProgressUpdateReqObject::Getds_id() const
{
    return ProtobufMessage.ds_id();
}

void UCSDSATaskUnitProgressUpdateReqObject::Setds_id(int32 Value)
{
    ProtobufMessage.set_ds_id(Value);
}
// ds_id end


// update_list start

int32 UCSDSATaskUnitProgressUpdateReqObject::Sizeupdate_list()
{
    return ProtobufMessage.update_list().size();
}

bool UCSDSATaskUnitProgressUpdateReqObject::Emptyupdate_list()
{
    return ProtobufMessage.update_list().empty();
}

UTaskUpdateProgressInfoObject* UCSDSATaskUnitProgressUpdateReqObject::Addupdate_list()
{
    auto Message = ProtobufMessage.mutable_update_list()->Add();
    auto RawObj = ObjectCache->GetOrCreate(Message, UTaskUpdateProgressInfoObject::StaticClass());
    auto Obj = Cast<UTaskUpdateProgressInfoObject>(RawObj);
    Obj->SetProtobufMessage(Message);
    return Obj;
}

void UCSDSATaskUnitProgressUpdateReqObject::Clearupdate_list()
{
    for (auto& Iter : *ProtobufMessage.mutable_update_list())
    {
        ObjectCache->DeleteCache(&Iter);
    }
    ProtobufMessage.mutable_update_list()->Clear();
}

UTaskUpdateProgressInfoObject* UCSDSATaskUnitProgressUpdateReqObject::Getupdate_list(int32 Index)
{
    auto& Ref = ProtobufMessage.mutable_update_list()->at(Index);
    auto RawObj = ObjectCache->GetOrCreate(&Ref, UTaskUpdateProgressInfoObject::StaticClass());
    auto Obj = Cast<UTaskUpdateProgressInfoObject>(RawObj);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}
// update_list end

