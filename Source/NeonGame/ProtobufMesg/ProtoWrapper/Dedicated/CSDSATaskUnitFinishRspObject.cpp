// 自动生成，请勿修改！
#include "CSDSATaskUnitFinishRspObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSDSATaskUnitFinishRspObject::UCSDSATaskUnitFinishRspObject()
{
}

void UCSDSATaskUnitFinishRspObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSDSATaskUnitFinishRspObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSDSATaskUnitFinishRspObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 UCSDSATaskUnitFinishRspObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void UCSDSATaskUnitFinishRspObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// task start

UTaskGroupInfoObject* UCSDSATaskUnitFinishRspObject::Mutabletask()
{
    auto Msg = ProtobufMessage.mutable_task();
    auto RawObj = ObjectCache->GetOrCreate(Msg, UTaskGroupInfoObject::StaticClass());
    auto Obj = Cast<UTaskGroupInfoObject>(RawObj);
    Obj->SetProtobufMessage(Msg);
    return Obj;
}
// task end


// player_id start

int64 UCSDSATaskUnitFinishRspObject::Getplayer_id() const
{
    return ProtobufMessage.player_id();
}

void UCSDSATaskUnitFinishRspObject::Setplayer_id(int64 Value)
{
    ProtobufMessage.set_player_id(Value);
}
// player_id end

