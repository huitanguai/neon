// 自动生成，请勿修改！
#include "S2CNotifyRoomStartMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CNotifyRoomStartMsgObject::US2CNotifyRoomStartMsgObject()
{
}

void US2CNotifyRoomStartMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CNotifyRoomStartMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CNotifyRoomStartMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// DSIP start

FString US2CNotifyRoomStartMsgObject::GetDSIP() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.dsip().c_str());
}

void US2CNotifyRoomStartMsgObject::SetDSIP(const FString& Value)
{
    ProtobufMessage.set_dsip(std::string(TCHAR_TO_UTF8(*Value)));
}
// DSIP end


// DSPort start

int32 US2CNotifyRoomStartMsgObject::GetDSPort() const
{
    return ProtobufMessage.dsport();
}

void US2CNotifyRoomStartMsgObject::SetDSPort(int32 Value)
{
    ProtobufMessage.set_dsport(Value);
}
// DSPort end


// DsLogFullPath start

FString US2CNotifyRoomStartMsgObject::GetDsLogFullPath() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.dslogfullpath().c_str());
}

void US2CNotifyRoomStartMsgObject::SetDsLogFullPath(const FString& Value)
{
    ProtobufMessage.set_dslogfullpath(std::string(TCHAR_TO_UTF8(*Value)));
}
// DsLogFullPath end


// DownloadLink start

FString US2CNotifyRoomStartMsgObject::GetDownloadLink() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.downloadlink().c_str());
}

void US2CNotifyRoomStartMsgObject::SetDownloadLink(const FString& Value)
{
    ProtobufMessage.set_downloadlink(std::string(TCHAR_TO_UTF8(*Value)));
}
// DownloadLink end


// MapName start

FString US2CNotifyRoomStartMsgObject::GetMapName() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.mapname().c_str());
}

void US2CNotifyRoomStartMsgObject::SetMapName(const FString& Value)
{
    ProtobufMessage.set_mapname(std::string(TCHAR_TO_UTF8(*Value)));
}
// MapName end


// CustomMap start

FString US2CNotifyRoomStartMsgObject::GetCustomMap() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.custommap().c_str());
}

void US2CNotifyRoomStartMsgObject::SetCustomMap(const FString& Value)
{
    ProtobufMessage.set_custommap(std::string(TCHAR_TO_UTF8(*Value)));
}
// CustomMap end

