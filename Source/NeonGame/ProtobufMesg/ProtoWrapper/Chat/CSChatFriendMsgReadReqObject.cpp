// 自动生成，请勿修改！
#include "CSChatFriendMsgReadReqObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSChatFriendMsgReadReqObject::UCSChatFriendMsgReadReqObject()
{
}

void UCSChatFriendMsgReadReqObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSChatFriendMsgReadReqObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSChatFriendMsgReadReqObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// friend_uid start

int64 UCSChatFriendMsgReadReqObject::Getfriend_uid() const
{
    return ProtobufMessage.friend_uid();
}

void UCSChatFriendMsgReadReqObject::Setfriend_uid(int64 Value)
{
    ProtobufMessage.set_friend_uid(Value);
}
// friend_uid end


// max_id start

int32 UCSChatFriendMsgReadReqObject::Getmax_id() const
{
    return ProtobufMessage.max_id();
}

void UCSChatFriendMsgReadReqObject::Setmax_id(int32 Value)
{
    ProtobufMessage.set_max_id(Value);
}
// max_id end

