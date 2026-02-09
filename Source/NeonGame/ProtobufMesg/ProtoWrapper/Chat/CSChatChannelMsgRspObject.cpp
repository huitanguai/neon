// 自动生成，请勿修改！
#include "CSChatChannelMsgRspObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSChatChannelMsgRspObject::UCSChatChannelMsgRspObject()
{
}

void UCSChatChannelMsgRspObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSChatChannelMsgRspObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSChatChannelMsgRspObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// error_code start

int32 UCSChatChannelMsgRspObject::Geterror_code() const
{
    return ProtobufMessage.error_code();
}

void UCSChatChannelMsgRspObject::Seterror_code(int32 Value)
{
    ProtobufMessage.set_error_code(Value);
}
// error_code end


// channel_type start

int32 UCSChatChannelMsgRspObject::Getchannel_type()
{
    return static_cast<int32>(ProtobufMessage.channel_type());
}

void UCSChatChannelMsgRspObject::Setchannel_type(int32 Value)
{
    ProtobufMessage.set_channel_type(static_cast<PBMsg::EChatChannelType>(Value));
}
// channel_type end


// cd start

int32 UCSChatChannelMsgRspObject::Getcd() const
{
    return ProtobufMessage.cd();
}

void UCSChatChannelMsgRspObject::Setcd(int32 Value)
{
    ProtobufMessage.set_cd(Value);
}
// cd end


// friend_uid start

int64 UCSChatChannelMsgRspObject::Getfriend_uid() const
{
    return ProtobufMessage.friend_uid();
}

void UCSChatChannelMsgRspObject::Setfriend_uid(int64 Value)
{
    ProtobufMessage.set_friend_uid(Value);
}
// friend_uid end

