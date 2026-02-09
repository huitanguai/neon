// 自动生成，请勿修改！
#include "C2SInternalAccountLoginMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UC2SInternalAccountLoginMsgObject::UC2SInternalAccountLoginMsgObject()
{
}

void UC2SInternalAccountLoginMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UC2SInternalAccountLoginMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UC2SInternalAccountLoginMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// UserName start

FString UC2SInternalAccountLoginMsgObject::GetUserName() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.username().c_str());
}

void UC2SInternalAccountLoginMsgObject::SetUserName(const FString& Value)
{
    ProtobufMessage.set_username(std::string(TCHAR_TO_UTF8(*Value)));
}
// UserName end

