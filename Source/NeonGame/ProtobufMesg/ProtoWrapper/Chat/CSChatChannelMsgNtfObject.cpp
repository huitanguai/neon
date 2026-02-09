// 自动生成，请勿修改！
#include "CSChatChannelMsgNtfObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSChatChannelMsgNtfObject::UCSChatChannelMsgNtfObject()
{
}

void UCSChatChannelMsgNtfObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSChatChannelMsgNtfObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSChatChannelMsgNtfObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// channel_type start

int32 UCSChatChannelMsgNtfObject::Getchannel_type()
{
    return static_cast<int32>(ProtobufMessage.channel_type());
}

void UCSChatChannelMsgNtfObject::Setchannel_type(int32 Value)
{
    ProtobufMessage.set_channel_type(static_cast<PBMsg::EChatChannelType>(Value));
}
// channel_type end


// msg_list start

int32 UCSChatChannelMsgNtfObject::Sizemsg_list()
{
    return ProtobufMessage.msg_list().size();
}

bool UCSChatChannelMsgNtfObject::Emptymsg_list()
{
    return ProtobufMessage.msg_list().empty();
}

UChatMsgDetailObject* UCSChatChannelMsgNtfObject::Addmsg_list()
{
    auto Message = ProtobufMessage.mutable_msg_list()->Add();
    auto RawObj = ObjectCache->GetOrCreate(Message, UChatMsgDetailObject::StaticClass());
    auto Obj = Cast<UChatMsgDetailObject>(RawObj);
    Obj->SetProtobufMessage(Message);
    return Obj;
}

void UCSChatChannelMsgNtfObject::Clearmsg_list()
{
    for (auto& Iter : *ProtobufMessage.mutable_msg_list())
    {
        ObjectCache->DeleteCache(&Iter);
    }
    ProtobufMessage.mutable_msg_list()->Clear();
}

UChatMsgDetailObject* UCSChatChannelMsgNtfObject::Getmsg_list(int32 Index)
{
    auto& Ref = ProtobufMessage.mutable_msg_list()->at(Index);
    auto RawObj = ObjectCache->GetOrCreate(&Ref, UChatMsgDetailObject::StaticClass());
    auto Obj = Cast<UChatMsgDetailObject>(RawObj);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}
// msg_list end


// friend_uid start

int64 UCSChatChannelMsgNtfObject::Getfriend_uid() const
{
    return ProtobufMessage.friend_uid();
}

void UCSChatChannelMsgNtfObject::Setfriend_uid(int64 Value)
{
    ProtobufMessage.set_friend_uid(Value);
}
// friend_uid end

