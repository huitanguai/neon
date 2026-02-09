// 自动生成，请勿修改！
#include "C2SCreateRoomMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UC2SCreateRoomMsgObject::UC2SCreateRoomMsgObject()
{
}

void UC2SCreateRoomMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UC2SCreateRoomMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UC2SCreateRoomMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// RoomName start

FString UC2SCreateRoomMsgObject::GetRoomName() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.roomname().c_str());
}

void UC2SCreateRoomMsgObject::SetRoomName(const FString& Value)
{
    ProtobufMessage.set_roomname(std::string(TCHAR_TO_UTF8(*Value)));
}
// RoomName end


// Difficulty start

int32 UC2SCreateRoomMsgObject::GetDifficulty() const
{
    return ProtobufMessage.difficulty();
}

void UC2SCreateRoomMsgObject::SetDifficulty(int32 Value)
{
    ProtobufMessage.set_difficulty(Value);
}
// Difficulty end


// Password start

FString UC2SCreateRoomMsgObject::GetPassword() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.password().c_str());
}

void UC2SCreateRoomMsgObject::SetPassword(const FString& Value)
{
    ProtobufMessage.set_password(std::string(TCHAR_TO_UTF8(*Value)));
}
// Password end


// MapId start

int32 UC2SCreateRoomMsgObject::GetMapId() const
{
    return ProtobufMessage.mapid();
}

void UC2SCreateRoomMsgObject::SetMapId(int32 Value)
{
    ProtobufMessage.set_mapid(Value);
}
// MapId end


// SpecifyDSIP start

FString UC2SCreateRoomMsgObject::GetSpecifyDSIP() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.specifydsip().c_str());
}

void UC2SCreateRoomMsgObject::SetSpecifyDSIP(const FString& Value)
{
    ProtobufMessage.set_specifydsip(std::string(TCHAR_TO_UTF8(*Value)));
}
// SpecifyDSIP end


// SpecifyDSPort start

int32 UC2SCreateRoomMsgObject::GetSpecifyDSPort() const
{
    return ProtobufMessage.specifydsport();
}

void UC2SCreateRoomMsgObject::SetSpecifyDSPort(int32 Value)
{
    ProtobufMessage.set_specifydsport(Value);
}
// SpecifyDSPort end


// DSVersionFlag start

FString UC2SCreateRoomMsgObject::GetDSVersionFlag() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.dsversionflag().c_str());
}

void UC2SCreateRoomMsgObject::SetDSVersionFlag(const FString& Value)
{
    ProtobufMessage.set_dsversionflag(std::string(TCHAR_TO_UTF8(*Value)));
}
// DSVersionFlag end


// BuildType start

FString UC2SCreateRoomMsgObject::GetBuildType() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.buildtype().c_str());
}

void UC2SCreateRoomMsgObject::SetBuildType(const FString& Value)
{
    ProtobufMessage.set_buildtype(std::string(TCHAR_TO_UTF8(*Value)));
}
// BuildType end


// ClientLogFullPath start

FString UC2SCreateRoomMsgObject::GetClientLogFullPath() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.clientlogfullpath().c_str());
}

void UC2SCreateRoomMsgObject::SetClientLogFullPath(const FString& Value)
{
    ProtobufMessage.set_clientlogfullpath(std::string(TCHAR_TO_UTF8(*Value)));
}
// ClientLogFullPath end


// Branch start

FString UC2SCreateRoomMsgObject::GetBranch() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.branch().c_str());
}

void UC2SCreateRoomMsgObject::SetBranch(const FString& Value)
{
    ProtobufMessage.set_branch(std::string(TCHAR_TO_UTF8(*Value)));
}
// Branch end

