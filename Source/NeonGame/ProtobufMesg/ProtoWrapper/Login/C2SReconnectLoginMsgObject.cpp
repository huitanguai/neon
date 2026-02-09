// 自动生成，请勿修改！
#include "C2SReconnectLoginMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UC2SReconnectLoginMsgObject::UC2SReconnectLoginMsgObject()
{
}

void UC2SReconnectLoginMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UC2SReconnectLoginMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UC2SReconnectLoginMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// PlayerUUID start

int64 UC2SReconnectLoginMsgObject::GetPlayerUUID() const
{
    return ProtobufMessage.playeruuid();
}

void UC2SReconnectLoginMsgObject::SetPlayerUUID(int64 Value)
{
    ProtobufMessage.set_playeruuid(Value);
}
// PlayerUUID end


// InnerToken start

FString UC2SReconnectLoginMsgObject::GetInnerToken() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.innertoken().c_str());
}

void UC2SReconnectLoginMsgObject::SetInnerToken(const FString& Value)
{
    ProtobufMessage.set_innertoken(std::string(TCHAR_TO_UTF8(*Value)));
}
// InnerToken end

