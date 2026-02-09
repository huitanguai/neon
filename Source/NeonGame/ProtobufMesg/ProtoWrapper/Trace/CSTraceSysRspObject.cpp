// 自动生成，请勿修改！
#include "CSTraceSysRspObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSTraceSysRspObject::UCSTraceSysRspObject()
{
}

void UCSTraceSysRspObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSTraceSysRspObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSTraceSysRspObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// traces start

int32 UCSTraceSysRspObject::Sizetraces()
{
    return ProtobufMessage.traces().size();
}

bool UCSTraceSysRspObject::Emptytraces()
{
    return ProtobufMessage.traces().empty();
}

UTraceSettingInfoObject* UCSTraceSysRspObject::Addtraces()
{
    auto Message = ProtobufMessage.mutable_traces()->Add();
    auto RawObj = ObjectCache->GetOrCreate(Message, UTraceSettingInfoObject::StaticClass());
    auto Obj = Cast<UTraceSettingInfoObject>(RawObj);
    Obj->SetProtobufMessage(Message);
    return Obj;
}

void UCSTraceSysRspObject::Cleartraces()
{
    for (auto& Iter : *ProtobufMessage.mutable_traces())
    {
        ObjectCache->DeleteCache(&Iter);
    }
    ProtobufMessage.mutable_traces()->Clear();
}

UTraceSettingInfoObject* UCSTraceSysRspObject::Gettraces(int32 Index)
{
    auto& Ref = ProtobufMessage.mutable_traces()->at(Index);
    auto RawObj = ObjectCache->GetOrCreate(&Ref, UTraceSettingInfoObject::StaticClass());
    auto Obj = Cast<UTraceSettingInfoObject>(RawObj);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}
// traces end

