// 自动生成，请勿修改！
#include "S2CCommandMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CCommandMsgObject::US2CCommandMsgObject()
{
}

void US2CCommandMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CCommandMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CCommandMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 US2CCommandMsgObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void US2CCommandMsgObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// CommandText start

FString US2CCommandMsgObject::GetCommandText() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.commandtext().c_str());
}

void US2CCommandMsgObject::SetCommandText(const FString& Value)
{
    ProtobufMessage.set_commandtext(std::string(TCHAR_TO_UTF8(*Value)));
}
// CommandText end


// DsIp start

FString US2CCommandMsgObject::GetDsIp() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.dsip().c_str());
}

void US2CCommandMsgObject::SetDsIp(const FString& Value)
{
    ProtobufMessage.set_dsip(std::string(TCHAR_TO_UTF8(*Value)));
}
// DsIp end


// DsPort start

int32 US2CCommandMsgObject::GetDsPort() const
{
    return ProtobufMessage.dsport();
}

void US2CCommandMsgObject::SetDsPort(int32 Value)
{
    ProtobufMessage.set_dsport(Value);
}
// DsPort end

