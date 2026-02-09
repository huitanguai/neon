// 自动生成，请勿修改！
#include "CSFriendReplyReqObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSFriendReplyReqObject::UCSFriendReplyReqObject()
{
}

void UCSFriendReplyReqObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSFriendReplyReqObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSFriendReplyReqObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// PlayerUUID start

int64 UCSFriendReplyReqObject::GetPlayerUUID() const
{
    return ProtobufMessage.playeruuid();
}

void UCSFriendReplyReqObject::SetPlayerUUID(int64 Value)
{
    ProtobufMessage.set_playeruuid(Value);
}
// PlayerUUID end


// ReplyResult start

int32 UCSFriendReplyReqObject::GetReplyResult() const
{
    return ProtobufMessage.replyresult();
}

void UCSFriendReplyReqObject::SetReplyResult(int32 Value)
{
    ProtobufMessage.set_replyresult(Value);
}
// ReplyResult end

