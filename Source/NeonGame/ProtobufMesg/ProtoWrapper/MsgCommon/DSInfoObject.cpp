// 自动生成，请勿修改！
#include "DSInfoObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UDSInfoObject::UDSInfoObject()
    : Message(nullptr)
{
}

void UDSInfoObject::SetProtobufMessage(PBMsg::DSInfo* Msg)
{
    Message = Msg;
}

// 获取DSID字段的值
int32 UDSInfoObject::GetDSID() const
{
    return Message->dsid();
}

// 设置DSID字段的值
void UDSInfoObject::SetDSID(int32 Value)
{
    Message->set_dsid(Value);
}

// 获取MaxPlayerCount字段的值
int32 UDSInfoObject::GetMaxPlayerCount() const
{
    return Message->maxplayercount();
}

// 设置MaxPlayerCount字段的值
void UDSInfoObject::SetMaxPlayerCount(int32 Value)
{
    Message->set_maxplayercount(Value);
}

// 获取MatchedPlayerCount字段的值
int32 UDSInfoObject::GetMatchedPlayerCount() const
{
    return Message->matchedplayercount();
}

// 设置MatchedPlayerCount字段的值
void UDSInfoObject::SetMatchedPlayerCount(int32 Value)
{
    Message->set_matchedplayercount(Value);
}

// 获取JoinedPlayerCount字段的值
int32 UDSInfoObject::GetJoinedPlayerCount() const
{
    return Message->joinedplayercount();
}

// 设置JoinedPlayerCount字段的值
void UDSInfoObject::SetJoinedPlayerCount(int32 Value)
{
    Message->set_joinedplayercount(Value);
}

// 获取IsValid字段的值
bool UDSInfoObject::GetIsValid() const
{
    return Message->isvalid();
}

// 设置IsValid字段的值
void UDSInfoObject::SetIsValid(bool Value)
{
    Message->set_isvalid(Value);
}

// 获取IsMatched字段的值
bool UDSInfoObject::GetIsMatched() const
{
    return Message->ismatched();
}

// 设置IsMatched字段的值
void UDSInfoObject::SetIsMatched(bool Value)
{
    Message->set_ismatched(Value);
}

// 获取IP字段的值
FString UDSInfoObject::GetIP() const
{
    return UTF8_TO_TCHAR(Message->ip().c_str());
}

// 设置IP字段的值
void UDSInfoObject::SetIP(const FString& Value)
{
    Message->set_ip(std::string(TCHAR_TO_UTF8(*Value)));
}

// 获取Port字段的值
int32 UDSInfoObject::GetPort() const
{
    return Message->port();
}

// 设置Port字段的值
void UDSInfoObject::SetPort(int32 Value)
{
    Message->set_port(Value);
}

// 获取UniqueId字段的值
FString UDSInfoObject::GetUniqueId() const
{
    return UTF8_TO_TCHAR(Message->uniqueid().c_str());
}

// 设置UniqueId字段的值
void UDSInfoObject::SetUniqueId(const FString& Value)
{
    Message->set_uniqueid(std::string(TCHAR_TO_UTF8(*Value)));
}

// 获取Pid字段的值
int32 UDSInfoObject::GetPid() const
{
    return Message->pid();
}

// 设置Pid字段的值
void UDSInfoObject::SetPid(int32 Value)
{
    Message->set_pid(Value);
}


UDSInfoObject* UDSInfoObject::CreateFrom(UDSInfoObject* Source, UObject* Outer)
{
    UDSInfoObject* NewObj = NewObject<UDSInfoObject>(Outer);
    NewObj->IsStandaloneObject = true;
    NewObj->Message = new PBMsg::DSInfo();
    NewObj->Message->CopyFrom(*Source->GetProtobufMessage());
    return NewObj;
}

bool UDSInfoObject::ExportTo(UDSInfoObject* Dest) const
{
    if (!Dest) return false;
    auto DestPBMsgPtr = Dest->GetProtobufMessage();
    if (!DestPBMsgPtr) return false;
    if (!Message) return false;
    DestPBMsgPtr->CopyFrom(*Message);
    return true;
}

void UDSInfoObject::BeginDestroy()
{
    if (Message && IsStandaloneObject)
    {
        delete Message;
    }
    Super::BeginDestroy();
}
