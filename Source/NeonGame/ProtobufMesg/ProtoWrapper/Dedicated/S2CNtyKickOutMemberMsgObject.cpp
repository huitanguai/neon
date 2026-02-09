// 自动生成，请勿修改！
#include "S2CNtyKickOutMemberMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CNtyKickOutMemberMsgObject::US2CNtyKickOutMemberMsgObject()
{
}

void US2CNtyKickOutMemberMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CNtyKickOutMemberMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CNtyKickOutMemberMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// PlayerUUID start

int64 US2CNtyKickOutMemberMsgObject::GetPlayerUUID() const
{
    return ProtobufMessage.playeruuid();
}

void US2CNtyKickOutMemberMsgObject::SetPlayerUUID(int64 Value)
{
    ProtobufMessage.set_playeruuid(Value);
}
// PlayerUUID end


// KickOutReason start

int32 US2CNtyKickOutMemberMsgObject::GetKickOutReason() const
{
    return ProtobufMessage.kickoutreason();
}

void US2CNtyKickOutMemberMsgObject::SetKickOutReason(int32 Value)
{
    ProtobufMessage.set_kickoutreason(Value);
}
// KickOutReason end

