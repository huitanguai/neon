// 自动生成，请勿修改！
#include "CSChatFriendMsgListReqObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSChatFriendMsgListReqObject::UCSChatFriendMsgListReqObject()
{
}

void UCSChatFriendMsgListReqObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSChatFriendMsgListReqObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSChatFriendMsgListReqObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// friend_uid start

int64 UCSChatFriendMsgListReqObject::Getfriend_uid() const
{
    return ProtobufMessage.friend_uid();
}

void UCSChatFriendMsgListReqObject::Setfriend_uid(int64 Value)
{
    ProtobufMessage.set_friend_uid(Value);
}
// friend_uid end

