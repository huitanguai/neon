// 自动生成，请勿修改！
#include "C2SJoinRoomMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UC2SJoinRoomMsgObject::UC2SJoinRoomMsgObject()
{
}

void UC2SJoinRoomMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UC2SJoinRoomMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UC2SJoinRoomMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// RoomId start

int64 UC2SJoinRoomMsgObject::GetRoomId() const
{
    return ProtobufMessage.roomid();
}

void UC2SJoinRoomMsgObject::SetRoomId(int64 Value)
{
    ProtobufMessage.set_roomid(Value);
}
// RoomId end


// Password start

FString UC2SJoinRoomMsgObject::GetPassword() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.password().c_str());
}

void UC2SJoinRoomMsgObject::SetPassword(const FString& Value)
{
    ProtobufMessage.set_password(std::string(TCHAR_TO_UTF8(*Value)));
}
// Password end


// DSVersionFlag start

FString UC2SJoinRoomMsgObject::GetDSVersionFlag() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.dsversionflag().c_str());
}

void UC2SJoinRoomMsgObject::SetDSVersionFlag(const FString& Value)
{
    ProtobufMessage.set_dsversionflag(std::string(TCHAR_TO_UTF8(*Value)));
}
// DSVersionFlag end


// BuildType start

FString UC2SJoinRoomMsgObject::GetBuildType() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.buildtype().c_str());
}

void UC2SJoinRoomMsgObject::SetBuildType(const FString& Value)
{
    ProtobufMessage.set_buildtype(std::string(TCHAR_TO_UTF8(*Value)));
}
// BuildType end


// ClientLogFullPath start

FString UC2SJoinRoomMsgObject::GetClientLogFullPath() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.clientlogfullpath().c_str());
}

void UC2SJoinRoomMsgObject::SetClientLogFullPath(const FString& Value)
{
    ProtobufMessage.set_clientlogfullpath(std::string(TCHAR_TO_UTF8(*Value)));
}
// ClientLogFullPath end


// Branch start

FString UC2SJoinRoomMsgObject::GetBranch() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.branch().c_str());
}

void UC2SJoinRoomMsgObject::SetBranch(const FString& Value)
{
    ProtobufMessage.set_branch(std::string(TCHAR_TO_UTF8(*Value)));
}
// Branch end

