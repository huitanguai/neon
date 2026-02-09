// 自动生成，请勿修改！
#include "CSFriendInviteRoomRspObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSFriendInviteRoomRspObject::UCSFriendInviteRoomRspObject()
{
}

void UCSFriendInviteRoomRspObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSFriendInviteRoomRspObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSFriendInviteRoomRspObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 UCSFriendInviteRoomRspObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void UCSFriendInviteRoomRspObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// PlayerUUID start

int64 UCSFriendInviteRoomRspObject::GetPlayerUUID() const
{
    return ProtobufMessage.playeruuid();
}

void UCSFriendInviteRoomRspObject::SetPlayerUUID(int64 Value)
{
    ProtobufMessage.set_playeruuid(Value);
}
// PlayerUUID end

