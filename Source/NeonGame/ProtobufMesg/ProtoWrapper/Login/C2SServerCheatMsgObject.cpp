// 自动生成，请勿修改！
#include "C2SServerCheatMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UC2SServerCheatMsgObject::UC2SServerCheatMsgObject()
{
}

void UC2SServerCheatMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UC2SServerCheatMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UC2SServerCheatMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// Cmd start

FString UC2SServerCheatMsgObject::GetCmd() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.cmd().c_str());
}

void UC2SServerCheatMsgObject::SetCmd(const FString& Value)
{
    ProtobufMessage.set_cmd(std::string(TCHAR_TO_UTF8(*Value)));
}
// Cmd end


// Args start

FString UC2SServerCheatMsgObject::GetArgs() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.args().c_str());
}

void UC2SServerCheatMsgObject::SetArgs(const FString& Value)
{
    ProtobufMessage.set_args(std::string(TCHAR_TO_UTF8(*Value)));
}
// Args end

