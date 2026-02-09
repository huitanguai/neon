// 自动生成，请勿修改！
#include "CSFriendInviteRoomReqObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSFriendInviteRoomReqObject::UCSFriendInviteRoomReqObject()
{
}

void UCSFriendInviteRoomReqObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSFriendInviteRoomReqObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSFriendInviteRoomReqObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// PlayerUUID start

int64 UCSFriendInviteRoomReqObject::GetPlayerUUID() const
{
    return ProtobufMessage.playeruuid();
}

void UCSFriendInviteRoomReqObject::SetPlayerUUID(int64 Value)
{
    ProtobufMessage.set_playeruuid(Value);
}
// PlayerUUID end


// DSVersionFlag start

FString UCSFriendInviteRoomReqObject::GetDSVersionFlag() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.dsversionflag().c_str());
}

void UCSFriendInviteRoomReqObject::SetDSVersionFlag(const FString& Value)
{
    ProtobufMessage.set_dsversionflag(std::string(TCHAR_TO_UTF8(*Value)));
}
// DSVersionFlag end


// BuildType start

FString UCSFriendInviteRoomReqObject::GetBuildType() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.buildtype().c_str());
}

void UCSFriendInviteRoomReqObject::SetBuildType(const FString& Value)
{
    ProtobufMessage.set_buildtype(std::string(TCHAR_TO_UTF8(*Value)));
}
// BuildType end


// ClientLogFullPath start

FString UCSFriendInviteRoomReqObject::GetClientLogFullPath() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.clientlogfullpath().c_str());
}

void UCSFriendInviteRoomReqObject::SetClientLogFullPath(const FString& Value)
{
    ProtobufMessage.set_clientlogfullpath(std::string(TCHAR_TO_UTF8(*Value)));
}
// ClientLogFullPath end


// Branch start

FString UCSFriendInviteRoomReqObject::GetBranch() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.branch().c_str());
}

void UCSFriendInviteRoomReqObject::SetBranch(const FString& Value)
{
    ProtobufMessage.set_branch(std::string(TCHAR_TO_UTF8(*Value)));
}
// Branch end

