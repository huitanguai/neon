// 自动生成，请勿修改！
#include "FriendChatMsgCountObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UFriendChatMsgCountObject::UFriendChatMsgCountObject()
    : Message(nullptr)
{
}

void UFriendChatMsgCountObject::SetProtobufMessage(PBMsg::FriendChatMsgCount* Msg)
{
    Message = Msg;
}

// 获取friend_uid字段的值
int64 UFriendChatMsgCountObject::Getfriend_uid() const
{
    return Message->friend_uid();
}

// 设置friend_uid字段的值
void UFriendChatMsgCountObject::Setfriend_uid(int64 Value)
{
    Message->set_friend_uid(Value);
}

// 获取count字段的值
int32 UFriendChatMsgCountObject::Getcount() const
{
    return Message->count();
}

// 设置count字段的值
void UFriendChatMsgCountObject::Setcount(int32 Value)
{
    Message->set_count(Value);
}


UFriendChatMsgCountObject* UFriendChatMsgCountObject::CreateFrom(UFriendChatMsgCountObject* Source, UObject* Outer)
{
    UFriendChatMsgCountObject* NewObj = NewObject<UFriendChatMsgCountObject>(Outer);
    NewObj->IsStandaloneObject = true;
    NewObj->Message = new PBMsg::FriendChatMsgCount();
    NewObj->Message->CopyFrom(*Source->GetProtobufMessage());
    return NewObj;
}

bool UFriendChatMsgCountObject::ExportTo(UFriendChatMsgCountObject* Dest) const
{
    if (!Dest) return false;
    auto DestPBMsgPtr = Dest->GetProtobufMessage();
    if (!DestPBMsgPtr) return false;
    if (!Message) return false;
    DestPBMsgPtr->CopyFrom(*Message);
    return true;
}

void UFriendChatMsgCountObject::BeginDestroy()
{
    if (Message && IsStandaloneObject)
    {
        delete Message;
    }
    Super::BeginDestroy();
}
