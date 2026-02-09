// 自动生成，请勿修改！
#include "CSChatFriendMsgListRspObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSChatFriendMsgListRspObject::UCSChatFriendMsgListRspObject()
{
}

void UCSChatFriendMsgListRspObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSChatFriendMsgListRspObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSChatFriendMsgListRspObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// error_code start

int32 UCSChatFriendMsgListRspObject::Geterror_code() const
{
    return ProtobufMessage.error_code();
}

void UCSChatFriendMsgListRspObject::Seterror_code(int32 Value)
{
    ProtobufMessage.set_error_code(Value);
}
// error_code end


// friend_uid start

int64 UCSChatFriendMsgListRspObject::Getfriend_uid() const
{
    return ProtobufMessage.friend_uid();
}

void UCSChatFriendMsgListRspObject::Setfriend_uid(int64 Value)
{
    ProtobufMessage.set_friend_uid(Value);
}
// friend_uid end


// msg_list start

int32 UCSChatFriendMsgListRspObject::Sizemsg_list()
{
    return ProtobufMessage.msg_list().size();
}

bool UCSChatFriendMsgListRspObject::Emptymsg_list()
{
    return ProtobufMessage.msg_list().empty();
}

UChatMsgDetailObject* UCSChatFriendMsgListRspObject::Addmsg_list()
{
    auto Message = ProtobufMessage.mutable_msg_list()->Add();
    auto RawObj = ObjectCache->GetOrCreate(Message, UChatMsgDetailObject::StaticClass());
    auto Obj = Cast<UChatMsgDetailObject>(RawObj);
    Obj->SetProtobufMessage(Message);
    return Obj;
}

void UCSChatFriendMsgListRspObject::Clearmsg_list()
{
    for (auto& Iter : *ProtobufMessage.mutable_msg_list())
    {
        ObjectCache->DeleteCache(&Iter);
    }
    ProtobufMessage.mutable_msg_list()->Clear();
}

UChatMsgDetailObject* UCSChatFriendMsgListRspObject::Getmsg_list(int32 Index)
{
    auto& Ref = ProtobufMessage.mutable_msg_list()->at(Index);
    auto RawObj = ObjectCache->GetOrCreate(&Ref, UChatMsgDetailObject::StaticClass());
    auto Obj = Cast<UChatMsgDetailObject>(RawObj);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}
// msg_list end


// page start

int32 UCSChatFriendMsgListRspObject::Getpage() const
{
    return ProtobufMessage.page();
}

void UCSChatFriendMsgListRspObject::Setpage(int32 Value)
{
    ProtobufMessage.set_page(Value);
}
// page end


// max_page start

int32 UCSChatFriendMsgListRspObject::Getmax_page() const
{
    return ProtobufMessage.max_page();
}

void UCSChatFriendMsgListRspObject::Setmax_page(int32 Value)
{
    ProtobufMessage.set_max_page(Value);
}
// max_page end

