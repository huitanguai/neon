// 自动生成，请勿修改！
#include "S2CTaskProgressUpdateMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CTaskProgressUpdateMsgObject::US2CTaskProgressUpdateMsgObject()
{
}

void US2CTaskProgressUpdateMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CTaskProgressUpdateMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CTaskProgressUpdateMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 US2CTaskProgressUpdateMsgObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void US2CTaskProgressUpdateMsgObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// Task start

UTaskInfoObject* US2CTaskProgressUpdateMsgObject::MutableTask()
{
    auto Msg = ProtobufMessage.mutable_task();
    auto RawObj = ObjectCache->GetOrCreate(Msg, UTaskInfoObject::StaticClass());
    auto Obj = Cast<UTaskInfoObject>(RawObj);
    Obj->SetProtobufMessage(Msg);
    return Obj;
}
// Task end


// PlayerID start

int64 US2CTaskProgressUpdateMsgObject::GetPlayerID() const
{
    return ProtobufMessage.playerid();
}

void US2CTaskProgressUpdateMsgObject::SetPlayerID(int64 Value)
{
    ProtobufMessage.set_playerid(Value);
}
// PlayerID end

