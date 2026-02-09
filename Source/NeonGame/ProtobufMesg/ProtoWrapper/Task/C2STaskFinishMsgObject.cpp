// 自动生成，请勿修改！
#include "C2STaskFinishMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UC2STaskFinishMsgObject::UC2STaskFinishMsgObject()
{
}

void UC2STaskFinishMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UC2STaskFinishMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UC2STaskFinishMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// CfgID start

int32 UC2STaskFinishMsgObject::GetCfgID() const
{
    return ProtobufMessage.cfgid();
}

void UC2STaskFinishMsgObject::SetCfgID(int32 Value)
{
    ProtobufMessage.set_cfgid(Value);
}
// CfgID end


// PlayerID start

int64 UC2STaskFinishMsgObject::GetPlayerID() const
{
    return ProtobufMessage.playerid();
}

void UC2STaskFinishMsgObject::SetPlayerID(int64 Value)
{
    ProtobufMessage.set_playerid(Value);
}
// PlayerID end


// DSID start

int32 UC2STaskFinishMsgObject::GetDSID() const
{
    return ProtobufMessage.dsid();
}

void UC2STaskFinishMsgObject::SetDSID(int32 Value)
{
    ProtobufMessage.set_dsid(Value);
}
// DSID end

