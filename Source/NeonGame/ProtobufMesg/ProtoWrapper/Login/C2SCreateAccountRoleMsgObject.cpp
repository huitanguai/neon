// 自动生成，请勿修改！
#include "C2SCreateAccountRoleMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UC2SCreateAccountRoleMsgObject::UC2SCreateAccountRoleMsgObject()
{
}

void UC2SCreateAccountRoleMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UC2SCreateAccountRoleMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UC2SCreateAccountRoleMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// NickName start

FString UC2SCreateAccountRoleMsgObject::GetNickName() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.nickname().c_str());
}

void UC2SCreateAccountRoleMsgObject::SetNickName(const FString& Value)
{
    ProtobufMessage.set_nickname(std::string(TCHAR_TO_UTF8(*Value)));
}
// NickName end

