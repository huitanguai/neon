// 自动生成，请勿修改！
#include "RoomInfoObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

URoomInfoObject::URoomInfoObject()
    : Message(nullptr)
{
}

void URoomInfoObject::SetProtobufMessage(PBMsg::RoomInfo* Msg)
{
    Message = Msg;
}

// 获取RoomId字段的值
int64 URoomInfoObject::GetRoomId() const
{
    return Message->roomid();
}

// 设置RoomId字段的值
void URoomInfoObject::SetRoomId(int64 Value)
{
    Message->set_roomid(Value);
}

// 获取RoomName字段的值
FString URoomInfoObject::GetRoomName() const
{
    return UTF8_TO_TCHAR(Message->roomname().c_str());
}

// 设置RoomName字段的值
void URoomInfoObject::SetRoomName(const FString& Value)
{
    Message->set_roomname(std::string(TCHAR_TO_UTF8(*Value)));
}

// 获取Difficulty字段的值
int32 URoomInfoObject::GetDifficulty() const
{
    return Message->difficulty();
}

// 设置Difficulty字段的值
void URoomInfoObject::SetDifficulty(int32 Value)
{
    Message->set_difficulty(Value);
}

// 获取Status字段的值
int32 URoomInfoObject::GetStatus() const
{
    return Message->status();
}

// 设置Status字段的值
void URoomInfoObject::SetStatus(int32 Value)
{
    Message->set_status(Value);
}

// 获取CurMembers字段的值
int32 URoomInfoObject::GetCurMembers() const
{
    return Message->curmembers();
}

// 设置CurMembers字段的值
void URoomInfoObject::SetCurMembers(int32 Value)
{
    Message->set_curmembers(Value);
}

// 获取MaxMembers字段的值
int32 URoomInfoObject::GetMaxMembers() const
{
    return Message->maxmembers();
}

// 设置MaxMembers字段的值
void URoomInfoObject::SetMaxMembers(int32 Value)
{
    Message->set_maxmembers(Value);
}

// 获取MapId字段的值
int32 URoomInfoObject::GetMapId() const
{
    return Message->mapid();
}

// 设置MapId字段的值
void URoomInfoObject::SetMapId(int32 Value)
{
    Message->set_mapid(Value);
}

// 获取Password字段的值
FString URoomInfoObject::GetPassword() const
{
    return UTF8_TO_TCHAR(Message->password().c_str());
}

// 设置Password字段的值
void URoomInfoObject::SetPassword(const FString& Value)
{
    Message->set_password(std::string(TCHAR_TO_UTF8(*Value)));
}

// 获取OwnerPlayerId字段的值
int64 URoomInfoObject::GetOwnerPlayerId() const
{
    return Message->ownerplayerid();
}

// 设置OwnerPlayerId字段的值
void URoomInfoObject::SetOwnerPlayerId(int64 Value)
{
    Message->set_ownerplayerid(Value);
}

// 获取DSIP字段的值
FString URoomInfoObject::GetDSIP() const
{
    return UTF8_TO_TCHAR(Message->dsip().c_str());
}

// 设置DSIP字段的值
void URoomInfoObject::SetDSIP(const FString& Value)
{
    Message->set_dsip(std::string(TCHAR_TO_UTF8(*Value)));
}

// 获取DSPort字段的值
int32 URoomInfoObject::GetDSPort() const
{
    return Message->dsport();
}

// 设置DSPort字段的值
void URoomInfoObject::SetDSPort(int32 Value)
{
    Message->set_dsport(Value);
}

// 获取DownloadLink字段的值
FString URoomInfoObject::GetDownloadLink() const
{
    return UTF8_TO_TCHAR(Message->downloadlink().c_str());
}

// 设置DownloadLink字段的值
void URoomInfoObject::SetDownloadLink(const FString& Value)
{
    Message->set_downloadlink(std::string(TCHAR_TO_UTF8(*Value)));
}

// 获取MapName字段的值
FString URoomInfoObject::GetMapName() const
{
    return UTF8_TO_TCHAR(Message->mapname().c_str());
}

// 设置MapName字段的值
void URoomInfoObject::SetMapName(const FString& Value)
{
    Message->set_mapname(std::string(TCHAR_TO_UTF8(*Value)));
}

// 获取CustomMap字段的值
FString URoomInfoObject::GetCustomMap() const
{
    return UTF8_TO_TCHAR(Message->custommap().c_str());
}

// 设置CustomMap字段的值
void URoomInfoObject::SetCustomMap(const FString& Value)
{
    Message->set_custommap(std::string(TCHAR_TO_UTF8(*Value)));
}


URoomInfoObject* URoomInfoObject::CreateFrom(URoomInfoObject* Source, UObject* Outer)
{
    URoomInfoObject* NewObj = NewObject<URoomInfoObject>(Outer);
    NewObj->IsStandaloneObject = true;
    NewObj->Message = new PBMsg::RoomInfo();
    NewObj->Message->CopyFrom(*Source->GetProtobufMessage());
    return NewObj;
}

bool URoomInfoObject::ExportTo(URoomInfoObject* Dest) const
{
    if (!Dest) return false;
    auto DestPBMsgPtr = Dest->GetProtobufMessage();
    if (!DestPBMsgPtr) return false;
    if (!Message) return false;
    DestPBMsgPtr->CopyFrom(*Message);
    return true;
}

void URoomInfoObject::BeginDestroy()
{
    if (Message && IsStandaloneObject)
    {
        delete Message;
    }
    Super::BeginDestroy();
}
