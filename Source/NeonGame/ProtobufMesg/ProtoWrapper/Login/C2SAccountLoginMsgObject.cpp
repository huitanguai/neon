// 自动生成，请勿修改！
#include "C2SAccountLoginMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UC2SAccountLoginMsgObject::UC2SAccountLoginMsgObject()
{
}

void UC2SAccountLoginMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UC2SAccountLoginMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UC2SAccountLoginMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// IsGuest start

bool UC2SAccountLoginMsgObject::GetIsGuest() const
{
    return ProtobufMessage.isguest();
}

void UC2SAccountLoginMsgObject::SetIsGuest(bool Value)
{
    ProtobufMessage.set_isguest(Value);
}
// IsGuest end


// AccountUUID start

FString UC2SAccountLoginMsgObject::GetAccountUUID() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.accountuuid().c_str());
}

void UC2SAccountLoginMsgObject::SetAccountUUID(const FString& Value)
{
    ProtobufMessage.set_accountuuid(std::string(TCHAR_TO_UTF8(*Value)));
}
// AccountUUID end


// AccessToken start

FString UC2SAccountLoginMsgObject::GetAccessToken() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.accesstoken().c_str());
}

void UC2SAccountLoginMsgObject::SetAccessToken(const FString& Value)
{
    ProtobufMessage.set_accesstoken(std::string(TCHAR_TO_UTF8(*Value)));
}
// AccessToken end


// DeviceID start

FString UC2SAccountLoginMsgObject::GetDeviceID() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.deviceid().c_str());
}

void UC2SAccountLoginMsgObject::SetDeviceID(const FString& Value)
{
    ProtobufMessage.set_deviceid(std::string(TCHAR_TO_UTF8(*Value)));
}
// DeviceID end

