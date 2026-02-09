// 自动生成，请勿修改！
#include "CSFriendApplyAddRspObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSFriendApplyAddRspObject::UCSFriendApplyAddRspObject()
{
}

void UCSFriendApplyAddRspObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSFriendApplyAddRspObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSFriendApplyAddRspObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 UCSFriendApplyAddRspObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void UCSFriendApplyAddRspObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// PlayerUUID start

int64 UCSFriendApplyAddRspObject::GetPlayerUUID() const
{
    return ProtobufMessage.playeruuid();
}

void UCSFriendApplyAddRspObject::SetPlayerUUID(int64 Value)
{
    ProtobufMessage.set_playeruuid(Value);
}
// PlayerUUID end


// PlayerName start

FString UCSFriendApplyAddRspObject::GetPlayerName() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.playername().c_str());
}

void UCSFriendApplyAddRspObject::SetPlayerName(const FString& Value)
{
    ProtobufMessage.set_playername(std::string(TCHAR_TO_UTF8(*Value)));
}
// PlayerName end

