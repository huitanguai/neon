// 自动生成，请勿修改！
#include "CSFriendReplyRoomRspObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSFriendReplyRoomRspObject::UCSFriendReplyRoomRspObject()
{
}

void UCSFriendReplyRoomRspObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSFriendReplyRoomRspObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSFriendReplyRoomRspObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 UCSFriendReplyRoomRspObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void UCSFriendReplyRoomRspObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// PlayerUUID start

int64 UCSFriendReplyRoomRspObject::GetPlayerUUID() const
{
    return ProtobufMessage.playeruuid();
}

void UCSFriendReplyRoomRspObject::SetPlayerUUID(int64 Value)
{
    ProtobufMessage.set_playeruuid(Value);
}
// PlayerUUID end


// RoomInfo start

URoomInfoObject* UCSFriendReplyRoomRspObject::MutableRoomInfo()
{
    auto Msg = ProtobufMessage.mutable_roominfo();
    auto RawObj = ObjectCache->GetOrCreate(Msg, URoomInfoObject::StaticClass());
    auto Obj = Cast<URoomInfoObject>(RawObj);
    Obj->SetProtobufMessage(Msg);
    return Obj;
}
// RoomInfo end


// ReplyResult start

int32 UCSFriendReplyRoomRspObject::GetReplyResult() const
{
    return ProtobufMessage.replyresult();
}

void UCSFriendReplyRoomRspObject::SetReplyResult(int32 Value)
{
    ProtobufMessage.set_replyresult(Value);
}
// ReplyResult end

