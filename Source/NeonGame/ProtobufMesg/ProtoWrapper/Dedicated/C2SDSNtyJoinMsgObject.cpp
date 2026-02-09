// 自动生成，请勿修改！
#include "C2SDSNtyJoinMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UC2SDSNtyJoinMsgObject::UC2SDSNtyJoinMsgObject()
{
}

void UC2SDSNtyJoinMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UC2SDSNtyJoinMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UC2SDSNtyJoinMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// DSID start

int32 UC2SDSNtyJoinMsgObject::GetDSID() const
{
    return ProtobufMessage.dsid();
}

void UC2SDSNtyJoinMsgObject::SetDSID(int32 Value)
{
    ProtobufMessage.set_dsid(Value);
}
// DSID end


// PlayerUid start

int64 UC2SDSNtyJoinMsgObject::GetPlayerUid() const
{
    return ProtobufMessage.playeruid();
}

void UC2SDSNtyJoinMsgObject::SetPlayerUid(int64 Value)
{
    ProtobufMessage.set_playeruid(Value);
}
// PlayerUid end

