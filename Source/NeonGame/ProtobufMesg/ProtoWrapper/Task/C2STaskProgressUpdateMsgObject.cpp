// 自动生成，请勿修改！
#include "C2STaskProgressUpdateMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UC2STaskProgressUpdateMsgObject::UC2STaskProgressUpdateMsgObject()
{
}

void UC2STaskProgressUpdateMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UC2STaskProgressUpdateMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UC2STaskProgressUpdateMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// CfgID start

int32 UC2STaskProgressUpdateMsgObject::GetCfgID() const
{
    return ProtobufMessage.cfgid();
}

void UC2STaskProgressUpdateMsgObject::SetCfgID(int32 Value)
{
    ProtobufMessage.set_cfgid(Value);
}
// CfgID end


// Progress start

int32 UC2STaskProgressUpdateMsgObject::GetProgress() const
{
    return ProtobufMessage.progress();
}

void UC2STaskProgressUpdateMsgObject::SetProgress(int32 Value)
{
    ProtobufMessage.set_progress(Value);
}
// Progress end


// PlayerID start

int64 UC2STaskProgressUpdateMsgObject::GetPlayerID() const
{
    return ProtobufMessage.playerid();
}

void UC2STaskProgressUpdateMsgObject::SetPlayerID(int64 Value)
{
    ProtobufMessage.set_playerid(Value);
}
// PlayerID end


// DSID start

int32 UC2STaskProgressUpdateMsgObject::GetDSID() const
{
    return ProtobufMessage.dsid();
}

void UC2STaskProgressUpdateMsgObject::SetDSID(int32 Value)
{
    ProtobufMessage.set_dsid(Value);
}
// DSID end

