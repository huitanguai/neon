// 自动生成，请勿修改！
#include "CSFriendApplyAddReqObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSFriendApplyAddReqObject::UCSFriendApplyAddReqObject()
{
}

void UCSFriendApplyAddReqObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSFriendApplyAddReqObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSFriendApplyAddReqObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// PlayerUUID start

int64 UCSFriendApplyAddReqObject::GetPlayerUUID() const
{
    return ProtobufMessage.playeruuid();
}

void UCSFriendApplyAddReqObject::SetPlayerUUID(int64 Value)
{
    ProtobufMessage.set_playeruuid(Value);
}
// PlayerUUID end


// PlayerName start

FString UCSFriendApplyAddReqObject::GetPlayerName() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.playername().c_str());
}

void UCSFriendApplyAddReqObject::SetPlayerName(const FString& Value)
{
    ProtobufMessage.set_playername(std::string(TCHAR_TO_UTF8(*Value)));
}
// PlayerName end

