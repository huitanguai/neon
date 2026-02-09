// 自动生成，请勿修改！
#include "S2CInternalAccountLoginMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CInternalAccountLoginMsgObject::US2CInternalAccountLoginMsgObject()
{
}

void US2CInternalAccountLoginMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CInternalAccountLoginMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CInternalAccountLoginMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 US2CInternalAccountLoginMsgObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void US2CInternalAccountLoginMsgObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// CreatedRoleInfo start

bool US2CInternalAccountLoginMsgObject::HasCreatedRoleInfo()
{
    return ProtobufMessage.has_createdroleinfo();
}

UAccountRoleInfoObject* US2CInternalAccountLoginMsgObject::MutableCreatedRoleInfo()
{
    auto Msg = ProtobufMessage.mutable_createdroleinfo();
    auto RawObj = ObjectCache->GetOrCreate(Msg, UAccountRoleInfoObject::StaticClass());
    auto Obj = Cast<UAccountRoleInfoObject>(RawObj);
    Obj->SetProtobufMessage(Msg);
    return Obj;
}
// CreatedRoleInfo end


// RoleInitInfo start

URoleInitInfoObject* US2CInternalAccountLoginMsgObject::MutableRoleInitInfo()
{
    auto Msg = ProtobufMessage.mutable_roleinitinfo();
    auto RawObj = ObjectCache->GetOrCreate(Msg, URoleInitInfoObject::StaticClass());
    auto Obj = Cast<URoleInitInfoObject>(RawObj);
    Obj->SetProtobufMessage(Msg);
    return Obj;
}
// RoleInitInfo end


// InnerToken start

FString US2CInternalAccountLoginMsgObject::GetInnerToken() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.innertoken().c_str());
}

void US2CInternalAccountLoginMsgObject::SetInnerToken(const FString& Value)
{
    ProtobufMessage.set_innertoken(std::string(TCHAR_TO_UTF8(*Value)));
}
// InnerToken end

