// 自动生成，请勿修改！
#include "S2CDSNtyLeaveMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CDSNtyLeaveMsgObject::US2CDSNtyLeaveMsgObject()
{
}

void US2CDSNtyLeaveMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CDSNtyLeaveMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CDSNtyLeaveMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 US2CDSNtyLeaveMsgObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void US2CDSNtyLeaveMsgObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// DSID start

int32 US2CDSNtyLeaveMsgObject::GetDSID() const
{
    return ProtobufMessage.dsid();
}

void US2CDSNtyLeaveMsgObject::SetDSID(int32 Value)
{
    ProtobufMessage.set_dsid(Value);
}
// DSID end


// PlayerUid start

int64 US2CDSNtyLeaveMsgObject::GetPlayerUid() const
{
    return ProtobufMessage.playeruid();
}

void US2CDSNtyLeaveMsgObject::SetPlayerUid(int64 Value)
{
    ProtobufMessage.set_playeruid(Value);
}
// PlayerUid end


// Reason start

int32 US2CDSNtyLeaveMsgObject::GetReason() const
{
    return ProtobufMessage.reason();
}

void US2CDSNtyLeaveMsgObject::SetReason(int32 Value)
{
    ProtobufMessage.set_reason(Value);
}
// Reason end

