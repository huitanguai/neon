// 自动生成，请勿修改！
#include "C2SCommandMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UC2SCommandMsgObject::UC2SCommandMsgObject()
{
}

void UC2SCommandMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UC2SCommandMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UC2SCommandMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// CommandText start

FString UC2SCommandMsgObject::GetCommandText() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.commandtext().c_str());
}

void UC2SCommandMsgObject::SetCommandText(const FString& Value)
{
    ProtobufMessage.set_commandtext(std::string(TCHAR_TO_UTF8(*Value)));
}
// CommandText end


// DsIp start

FString UC2SCommandMsgObject::GetDsIp() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.dsip().c_str());
}

void UC2SCommandMsgObject::SetDsIp(const FString& Value)
{
    ProtobufMessage.set_dsip(std::string(TCHAR_TO_UTF8(*Value)));
}
// DsIp end


// DsPort start

int32 UC2SCommandMsgObject::GetDsPort() const
{
    return ProtobufMessage.dsport();
}

void UC2SCommandMsgObject::SetDsPort(int32 Value)
{
    ProtobufMessage.set_dsport(Value);
}
// DsPort end

