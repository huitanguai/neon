// 自动生成，请勿修改！
#include "CSFriendRemoveReqObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSFriendRemoveReqObject::UCSFriendRemoveReqObject()
{
}

void UCSFriendRemoveReqObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSFriendRemoveReqObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSFriendRemoveReqObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// PlayerUUID start

int64 UCSFriendRemoveReqObject::GetPlayerUUID() const
{
    return ProtobufMessage.playeruuid();
}

void UCSFriendRemoveReqObject::SetPlayerUUID(int64 Value)
{
    ProtobufMessage.set_playeruuid(Value);
}
// PlayerUUID end

