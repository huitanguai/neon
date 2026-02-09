// 自动生成，请勿修改！
#include "CSChatFriendMsgReadRspObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSChatFriendMsgReadRspObject::UCSChatFriendMsgReadRspObject()
{
}

void UCSChatFriendMsgReadRspObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSChatFriendMsgReadRspObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSChatFriendMsgReadRspObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// error_code start

int32 UCSChatFriendMsgReadRspObject::Geterror_code() const
{
    return ProtobufMessage.error_code();
}

void UCSChatFriendMsgReadRspObject::Seterror_code(int32 Value)
{
    ProtobufMessage.set_error_code(Value);
}
// error_code end


// friend_uid start

int64 UCSChatFriendMsgReadRspObject::Getfriend_uid() const
{
    return ProtobufMessage.friend_uid();
}

void UCSChatFriendMsgReadRspObject::Setfriend_uid(int64 Value)
{
    ProtobufMessage.set_friend_uid(Value);
}
// friend_uid end


// max_id start

int32 UCSChatFriendMsgReadRspObject::Getmax_id() const
{
    return ProtobufMessage.max_id();
}

void UCSChatFriendMsgReadRspObject::Setmax_id(int32 Value)
{
    ProtobufMessage.set_max_id(Value);
}
// max_id end

