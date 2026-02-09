// 自动生成，请勿修改！
#include "C2SDSNtyPullUpMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UC2SDSNtyPullUpMsgObject::UC2SDSNtyPullUpMsgObject()
{
}

void UC2SDSNtyPullUpMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UC2SDSNtyPullUpMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UC2SDSNtyPullUpMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// DSID start

int32 UC2SDSNtyPullUpMsgObject::GetDSID() const
{
    return ProtobufMessage.dsid();
}

void UC2SDSNtyPullUpMsgObject::SetDSID(int32 Value)
{
    ProtobufMessage.set_dsid(Value);
}
// DSID end


// IP start

FString UC2SDSNtyPullUpMsgObject::GetIP() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.ip().c_str());
}

void UC2SDSNtyPullUpMsgObject::SetIP(const FString& Value)
{
    ProtobufMessage.set_ip(std::string(TCHAR_TO_UTF8(*Value)));
}
// IP end


// Port start

int32 UC2SDSNtyPullUpMsgObject::GetPort() const
{
    return ProtobufMessage.port();
}

void UC2SDSNtyPullUpMsgObject::SetPort(int32 Value)
{
    ProtobufMessage.set_port(Value);
}
// Port end


// UniqueId start

FString UC2SDSNtyPullUpMsgObject::GetUniqueId() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.uniqueid().c_str());
}

void UC2SDSNtyPullUpMsgObject::SetUniqueId(const FString& Value)
{
    ProtobufMessage.set_uniqueid(std::string(TCHAR_TO_UTF8(*Value)));
}
// UniqueId end


// Pid start

FString UC2SDSNtyPullUpMsgObject::GetPid() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.pid().c_str());
}

void UC2SDSNtyPullUpMsgObject::SetPid(const FString& Value)
{
    ProtobufMessage.set_pid(std::string(TCHAR_TO_UTF8(*Value)));
}
// Pid end

