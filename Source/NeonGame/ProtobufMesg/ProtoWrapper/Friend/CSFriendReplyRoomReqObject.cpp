// 自动生成，请勿修改！
#include "CSFriendReplyRoomReqObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSFriendReplyRoomReqObject::UCSFriendReplyRoomReqObject()
{
}

void UCSFriendReplyRoomReqObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSFriendReplyRoomReqObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSFriendReplyRoomReqObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// PlayerUUID start

int64 UCSFriendReplyRoomReqObject::GetPlayerUUID() const
{
    return ProtobufMessage.playeruuid();
}

void UCSFriendReplyRoomReqObject::SetPlayerUUID(int64 Value)
{
    ProtobufMessage.set_playeruuid(Value);
}
// PlayerUUID end


// PlayerName start

FString UCSFriendReplyRoomReqObject::GetPlayerName() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.playername().c_str());
}

void UCSFriendReplyRoomReqObject::SetPlayerName(const FString& Value)
{
    ProtobufMessage.set_playername(std::string(TCHAR_TO_UTF8(*Value)));
}
// PlayerName end


// RoomId start

int64 UCSFriendReplyRoomReqObject::GetRoomId() const
{
    return ProtobufMessage.roomid();
}

void UCSFriendReplyRoomReqObject::SetRoomId(int64 Value)
{
    ProtobufMessage.set_roomid(Value);
}
// RoomId end


// ReplyResult start

int32 UCSFriendReplyRoomReqObject::GetReplyResult() const
{
    return ProtobufMessage.replyresult();
}

void UCSFriendReplyRoomReqObject::SetReplyResult(int32 Value)
{
    ProtobufMessage.set_replyresult(Value);
}
// ReplyResult end


// DSVersionFlag start

FString UCSFriendReplyRoomReqObject::GetDSVersionFlag() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.dsversionflag().c_str());
}

void UCSFriendReplyRoomReqObject::SetDSVersionFlag(const FString& Value)
{
    ProtobufMessage.set_dsversionflag(std::string(TCHAR_TO_UTF8(*Value)));
}
// DSVersionFlag end


// BuildType start

FString UCSFriendReplyRoomReqObject::GetBuildType() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.buildtype().c_str());
}

void UCSFriendReplyRoomReqObject::SetBuildType(const FString& Value)
{
    ProtobufMessage.set_buildtype(std::string(TCHAR_TO_UTF8(*Value)));
}
// BuildType end


// ClientLogFullPath start

FString UCSFriendReplyRoomReqObject::GetClientLogFullPath() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.clientlogfullpath().c_str());
}

void UCSFriendReplyRoomReqObject::SetClientLogFullPath(const FString& Value)
{
    ProtobufMessage.set_clientlogfullpath(std::string(TCHAR_TO_UTF8(*Value)));
}
// ClientLogFullPath end


// Branch start

FString UCSFriendReplyRoomReqObject::GetBranch() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.branch().c_str());
}

void UCSFriendReplyRoomReqObject::SetBranch(const FString& Value)
{
    ProtobufMessage.set_branch(std::string(TCHAR_TO_UTF8(*Value)));
}
// Branch end

