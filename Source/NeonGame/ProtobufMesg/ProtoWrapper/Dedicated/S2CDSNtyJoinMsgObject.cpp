// 自动生成，请勿修改！
#include "S2CDSNtyJoinMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CDSNtyJoinMsgObject::US2CDSNtyJoinMsgObject()
{
}

void US2CDSNtyJoinMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CDSNtyJoinMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CDSNtyJoinMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 US2CDSNtyJoinMsgObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void US2CDSNtyJoinMsgObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// DSID start

int32 US2CDSNtyJoinMsgObject::GetDSID() const
{
    return ProtobufMessage.dsid();
}

void US2CDSNtyJoinMsgObject::SetDSID(int32 Value)
{
    ProtobufMessage.set_dsid(Value);
}
// DSID end


// PlayerUid start

int64 US2CDSNtyJoinMsgObject::GetPlayerUid() const
{
    return ProtobufMessage.playeruid();
}

void US2CDSNtyJoinMsgObject::SetPlayerUid(int64 Value)
{
    ProtobufMessage.set_playeruid(Value);
}
// PlayerUid end

