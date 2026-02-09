// 自动生成，请勿修改！
#include "CSFriendReplyRspObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSFriendReplyRspObject::UCSFriendReplyRspObject()
{
}

void UCSFriendReplyRspObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSFriendReplyRspObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSFriendReplyRspObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 UCSFriendReplyRspObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void UCSFriendReplyRspObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// PlayerUUID start

int64 UCSFriendReplyRspObject::GetPlayerUUID() const
{
    return ProtobufMessage.playeruuid();
}

void UCSFriendReplyRspObject::SetPlayerUUID(int64 Value)
{
    ProtobufMessage.set_playeruuid(Value);
}
// PlayerUUID end


// ReplyResult start

int32 UCSFriendReplyRspObject::GetReplyResult() const
{
    return ProtobufMessage.replyresult();
}

void UCSFriendReplyRspObject::SetReplyResult(int32 Value)
{
    ProtobufMessage.set_replyresult(Value);
}
// ReplyResult end

