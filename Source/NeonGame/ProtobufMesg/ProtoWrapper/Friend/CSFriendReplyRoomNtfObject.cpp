// 自动生成，请勿修改！
#include "CSFriendReplyRoomNtfObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSFriendReplyRoomNtfObject::UCSFriendReplyRoomNtfObject()
{
}

void UCSFriendReplyRoomNtfObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSFriendReplyRoomNtfObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSFriendReplyRoomNtfObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ReplierInfo start

UAccountRoleInfoObject* UCSFriendReplyRoomNtfObject::MutableReplierInfo()
{
    auto Msg = ProtobufMessage.mutable_replierinfo();
    auto RawObj = ObjectCache->GetOrCreate(Msg, UAccountRoleInfoObject::StaticClass());
    auto Obj = Cast<UAccountRoleInfoObject>(RawObj);
    Obj->SetProtobufMessage(Msg);
    return Obj;
}
// ReplierInfo end


// ReplyResult start

int32 UCSFriendReplyRoomNtfObject::GetReplyResult() const
{
    return ProtobufMessage.replyresult();
}

void UCSFriendReplyRoomNtfObject::SetReplyResult(int32 Value)
{
    ProtobufMessage.set_replyresult(Value);
}
// ReplyResult end


// RoomInfo start

URoomInfoObject* UCSFriendReplyRoomNtfObject::MutableRoomInfo()
{
    auto Msg = ProtobufMessage.mutable_roominfo();
    auto RawObj = ObjectCache->GetOrCreate(Msg, URoomInfoObject::StaticClass());
    auto Obj = Cast<URoomInfoObject>(RawObj);
    Obj->SetProtobufMessage(Msg);
    return Obj;
}
// RoomInfo end

