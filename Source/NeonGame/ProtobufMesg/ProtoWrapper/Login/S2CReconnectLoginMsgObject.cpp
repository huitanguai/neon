// 自动生成，请勿修改！
#include "S2CReconnectLoginMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CReconnectLoginMsgObject::US2CReconnectLoginMsgObject()
{
}

void US2CReconnectLoginMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CReconnectLoginMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CReconnectLoginMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 US2CReconnectLoginMsgObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void US2CReconnectLoginMsgObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// RoleInitInfo start

URoleInitInfoObject* US2CReconnectLoginMsgObject::MutableRoleInitInfo()
{
    auto Msg = ProtobufMessage.mutable_roleinitinfo();
    auto RawObj = ObjectCache->GetOrCreate(Msg, URoleInitInfoObject::StaticClass());
    auto Obj = Cast<URoleInitInfoObject>(RawObj);
    Obj->SetProtobufMessage(Msg);
    return Obj;
}
// RoleInitInfo end


// InnerToken start

FString US2CReconnectLoginMsgObject::GetInnerToken() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.innertoken().c_str());
}

void US2CReconnectLoginMsgObject::SetInnerToken(const FString& Value)
{
    ProtobufMessage.set_innertoken(std::string(TCHAR_TO_UTF8(*Value)));
}
// InnerToken end

