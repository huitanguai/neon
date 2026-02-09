// 自动生成，请勿修改！
#include "CSFriendInviteRoomNtfObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSFriendInviteRoomNtfObject::UCSFriendInviteRoomNtfObject()
{
}

void UCSFriendInviteRoomNtfObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSFriendInviteRoomNtfObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSFriendInviteRoomNtfObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// InviterInfo start

UAccountRoleInfoObject* UCSFriendInviteRoomNtfObject::MutableInviterInfo()
{
    auto Msg = ProtobufMessage.mutable_inviterinfo();
    auto RawObj = ObjectCache->GetOrCreate(Msg, UAccountRoleInfoObject::StaticClass());
    auto Obj = Cast<UAccountRoleInfoObject>(RawObj);
    Obj->SetProtobufMessage(Msg);
    return Obj;
}
// InviterInfo end


// RoomInfo start

URoomInfoObject* UCSFriendInviteRoomNtfObject::MutableRoomInfo()
{
    auto Msg = ProtobufMessage.mutable_roominfo();
    auto RawObj = ObjectCache->GetOrCreate(Msg, URoomInfoObject::StaticClass());
    auto Obj = Cast<URoomInfoObject>(RawObj);
    Obj->SetProtobufMessage(Msg);
    return Obj;
}
// RoomInfo end


// DSVersionFlag start

FString UCSFriendInviteRoomNtfObject::GetDSVersionFlag() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.dsversionflag().c_str());
}

void UCSFriendInviteRoomNtfObject::SetDSVersionFlag(const FString& Value)
{
    ProtobufMessage.set_dsversionflag(std::string(TCHAR_TO_UTF8(*Value)));
}
// DSVersionFlag end


// BuildType start

FString UCSFriendInviteRoomNtfObject::GetBuildType() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.buildtype().c_str());
}

void UCSFriendInviteRoomNtfObject::SetBuildType(const FString& Value)
{
    ProtobufMessage.set_buildtype(std::string(TCHAR_TO_UTF8(*Value)));
}
// BuildType end


// Branch start

FString UCSFriendInviteRoomNtfObject::GetBranch() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.branch().c_str());
}

void UCSFriendInviteRoomNtfObject::SetBranch(const FString& Value)
{
    ProtobufMessage.set_branch(std::string(TCHAR_TO_UTF8(*Value)));
}
// Branch end

