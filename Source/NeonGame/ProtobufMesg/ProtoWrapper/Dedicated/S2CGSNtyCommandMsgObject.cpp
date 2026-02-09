// 自动生成，请勿修改！
#include "S2CGSNtyCommandMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CGSNtyCommandMsgObject::US2CGSNtyCommandMsgObject()
{
}

void US2CGSNtyCommandMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CGSNtyCommandMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CGSNtyCommandMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// CommandText start

FString US2CGSNtyCommandMsgObject::GetCommandText() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.commandtext().c_str());
}

void US2CGSNtyCommandMsgObject::SetCommandText(const FString& Value)
{
    ProtobufMessage.set_commandtext(std::string(TCHAR_TO_UTF8(*Value)));
}
// CommandText end

