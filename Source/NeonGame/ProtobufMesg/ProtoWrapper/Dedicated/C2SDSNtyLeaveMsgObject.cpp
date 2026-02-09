// 自动生成，请勿修改！
#include "C2SDSNtyLeaveMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UC2SDSNtyLeaveMsgObject::UC2SDSNtyLeaveMsgObject()
{
}

void UC2SDSNtyLeaveMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UC2SDSNtyLeaveMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UC2SDSNtyLeaveMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// DSID start

int32 UC2SDSNtyLeaveMsgObject::GetDSID() const
{
    return ProtobufMessage.dsid();
}

void UC2SDSNtyLeaveMsgObject::SetDSID(int32 Value)
{
    ProtobufMessage.set_dsid(Value);
}
// DSID end


// PlayerUid start

int64 UC2SDSNtyLeaveMsgObject::GetPlayerUid() const
{
    return ProtobufMessage.playeruid();
}

void UC2SDSNtyLeaveMsgObject::SetPlayerUid(int64 Value)
{
    ProtobufMessage.set_playeruid(Value);
}
// PlayerUid end


// Reason start

int32 UC2SDSNtyLeaveMsgObject::GetReason() const
{
    return ProtobufMessage.reason();
}

void UC2SDSNtyLeaveMsgObject::SetReason(int32 Value)
{
    ProtobufMessage.set_reason(Value);
}
// Reason end

