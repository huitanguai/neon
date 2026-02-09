// 自动生成，请勿修改！
#include "CSTaskAcceptRspObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSTaskAcceptRspObject::UCSTaskAcceptRspObject()
{
}

void UCSTaskAcceptRspObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSTaskAcceptRspObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSTaskAcceptRspObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 UCSTaskAcceptRspObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void UCSTaskAcceptRspObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// task start

UTaskGroupInfoObject* UCSTaskAcceptRspObject::Mutabletask()
{
    auto Msg = ProtobufMessage.mutable_task();
    auto RawObj = ObjectCache->GetOrCreate(Msg, UTaskGroupInfoObject::StaticClass());
    auto Obj = Cast<UTaskGroupInfoObject>(RawObj);
    Obj->SetProtobufMessage(Msg);
    return Obj;
}
// task end

