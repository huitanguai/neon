// 自动生成，请勿修改！
#include "S2CAccountLoginMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CAccountLoginMsgObject::US2CAccountLoginMsgObject()
{
}

void US2CAccountLoginMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CAccountLoginMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CAccountLoginMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 US2CAccountLoginMsgObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void US2CAccountLoginMsgObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// CreatedRoleInfo start

bool US2CAccountLoginMsgObject::HasCreatedRoleInfo()
{
    return ProtobufMessage.has_createdroleinfo();
}

UAccountRoleInfoObject* US2CAccountLoginMsgObject::MutableCreatedRoleInfo()
{
    auto Msg = ProtobufMessage.mutable_createdroleinfo();
    auto RawObj = ObjectCache->GetOrCreate(Msg, UAccountRoleInfoObject::StaticClass());
    auto Obj = Cast<UAccountRoleInfoObject>(RawObj);
    Obj->SetProtobufMessage(Msg);
    return Obj;
}
// CreatedRoleInfo end


// RoleInitInfo start

URoleInitInfoObject* US2CAccountLoginMsgObject::MutableRoleInitInfo()
{
    auto Msg = ProtobufMessage.mutable_roleinitinfo();
    auto RawObj = ObjectCache->GetOrCreate(Msg, URoleInitInfoObject::StaticClass());
    auto Obj = Cast<URoleInitInfoObject>(RawObj);
    Obj->SetProtobufMessage(Msg);
    return Obj;
}
// RoleInitInfo end


// InnerToken start

FString US2CAccountLoginMsgObject::GetInnerToken() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.innertoken().c_str());
}

void US2CAccountLoginMsgObject::SetInnerToken(const FString& Value)
{
    ProtobufMessage.set_innertoken(std::string(TCHAR_TO_UTF8(*Value)));
}
// InnerToken end

