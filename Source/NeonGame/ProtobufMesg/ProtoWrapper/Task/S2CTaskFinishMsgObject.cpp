// 自动生成，请勿修改！
#include "S2CTaskFinishMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CTaskFinishMsgObject::US2CTaskFinishMsgObject()
{
}

void US2CTaskFinishMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CTaskFinishMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CTaskFinishMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 US2CTaskFinishMsgObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void US2CTaskFinishMsgObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// Task start

UTaskInfoObject* US2CTaskFinishMsgObject::MutableTask()
{
    auto Msg = ProtobufMessage.mutable_task();
    auto RawObj = ObjectCache->GetOrCreate(Msg, UTaskInfoObject::StaticClass());
    auto Obj = Cast<UTaskInfoObject>(RawObj);
    Obj->SetProtobufMessage(Msg);
    return Obj;
}
// Task end


// PlayerID start

int64 US2CTaskFinishMsgObject::GetPlayerID() const
{
    return ProtobufMessage.playerid();
}

void US2CTaskFinishMsgObject::SetPlayerID(int64 Value)
{
    ProtobufMessage.set_playerid(Value);
}
// PlayerID end

