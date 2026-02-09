// 自动生成，请勿修改！
#include "S2COpenGameMidwayMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2COpenGameMidwayMsgObject::US2COpenGameMidwayMsgObject()
{
}

void US2COpenGameMidwayMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2COpenGameMidwayMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2COpenGameMidwayMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 US2COpenGameMidwayMsgObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void US2COpenGameMidwayMsgObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// DSIP start

FString US2COpenGameMidwayMsgObject::GetDSIP() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.dsip().c_str());
}

void US2COpenGameMidwayMsgObject::SetDSIP(const FString& Value)
{
    ProtobufMessage.set_dsip(std::string(TCHAR_TO_UTF8(*Value)));
}
// DSIP end


// DSPort start

int32 US2COpenGameMidwayMsgObject::GetDSPort() const
{
    return ProtobufMessage.dsport();
}

void US2COpenGameMidwayMsgObject::SetDSPort(int32 Value)
{
    ProtobufMessage.set_dsport(Value);
}
// DSPort end

