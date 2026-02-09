// 自动生成，请勿修改！
#include "S2CRoomStartMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CRoomStartMsgObject::US2CRoomStartMsgObject()
{
}

void US2CRoomStartMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CRoomStartMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CRoomStartMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 US2CRoomStartMsgObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void US2CRoomStartMsgObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// MapName start

FString US2CRoomStartMsgObject::GetMapName() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.mapname().c_str());
}

void US2CRoomStartMsgObject::SetMapName(const FString& Value)
{
    ProtobufMessage.set_mapname(std::string(TCHAR_TO_UTF8(*Value)));
}
// MapName end


// DownloadLink start

FString US2CRoomStartMsgObject::GetDownloadLink() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.downloadlink().c_str());
}

void US2CRoomStartMsgObject::SetDownloadLink(const FString& Value)
{
    ProtobufMessage.set_downloadlink(std::string(TCHAR_TO_UTF8(*Value)));
}
// DownloadLink end


// LocatedRoomInfo start

URoomInfoObject* US2CRoomStartMsgObject::MutableLocatedRoomInfo()
{
    auto Msg = ProtobufMessage.mutable_locatedroominfo();
    auto RawObj = ObjectCache->GetOrCreate(Msg, URoomInfoObject::StaticClass());
    auto Obj = Cast<URoomInfoObject>(RawObj);
    Obj->SetProtobufMessage(Msg);
    return Obj;
}
// LocatedRoomInfo end


// CustomMap start

FString US2CRoomStartMsgObject::GetCustomMap() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.custommap().c_str());
}

void US2CRoomStartMsgObject::SetCustomMap(const FString& Value)
{
    ProtobufMessage.set_custommap(std::string(TCHAR_TO_UTF8(*Value)));
}
// CustomMap end

