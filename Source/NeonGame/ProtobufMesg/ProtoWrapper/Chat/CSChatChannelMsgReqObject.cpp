// 自动生成，请勿修改！
#include "CSChatChannelMsgReqObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSChatChannelMsgReqObject::UCSChatChannelMsgReqObject()
{
}

void UCSChatChannelMsgReqObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSChatChannelMsgReqObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSChatChannelMsgReqObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// channel_type start

int32 UCSChatChannelMsgReqObject::Getchannel_type()
{
    return static_cast<int32>(ProtobufMessage.channel_type());
}

void UCSChatChannelMsgReqObject::Setchannel_type(int32 Value)
{
    ProtobufMessage.set_channel_type(static_cast<PBMsg::EChatChannelType>(Value));
}
// channel_type end


// text start

FString UCSChatChannelMsgReqObject::Gettext() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.text().c_str());
}

void UCSChatChannelMsgReqObject::Settext(const FString& Value)
{
    ProtobufMessage.set_text(std::string(TCHAR_TO_UTF8(*Value)));
}
// text end


// friend_uid start

int64 UCSChatChannelMsgReqObject::Getfriend_uid() const
{
    return ProtobufMessage.friend_uid();
}

void UCSChatChannelMsgReqObject::Setfriend_uid(int64 Value)
{
    ProtobufMessage.set_friend_uid(Value);
}
// friend_uid end

