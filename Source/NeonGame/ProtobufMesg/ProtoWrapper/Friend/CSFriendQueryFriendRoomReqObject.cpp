// 自动生成，请勿修改！
#include "CSFriendQueryFriendRoomReqObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSFriendQueryFriendRoomReqObject::UCSFriendQueryFriendRoomReqObject()
{
}

void UCSFriendQueryFriendRoomReqObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSFriendQueryFriendRoomReqObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSFriendQueryFriendRoomReqObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// PlayerUUID start

int64 UCSFriendQueryFriendRoomReqObject::GetPlayerUUID() const
{
    return ProtobufMessage.playeruuid();
}

void UCSFriendQueryFriendRoomReqObject::SetPlayerUUID(int64 Value)
{
    ProtobufMessage.set_playeruuid(Value);
}
// PlayerUUID end

