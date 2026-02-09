// 自动生成，请勿修改！
#include "S2CNotifyRoomDsAbnormalExitMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CNotifyRoomDsAbnormalExitMsgObject::US2CNotifyRoomDsAbnormalExitMsgObject()
{
}

void US2CNotifyRoomDsAbnormalExitMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CNotifyRoomDsAbnormalExitMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CNotifyRoomDsAbnormalExitMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// DSIP start

FString US2CNotifyRoomDsAbnormalExitMsgObject::GetDSIP() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.dsip().c_str());
}

void US2CNotifyRoomDsAbnormalExitMsgObject::SetDSIP(const FString& Value)
{
    ProtobufMessage.set_dsip(std::string(TCHAR_TO_UTF8(*Value)));
}
// DSIP end


// DSPort start

int32 US2CNotifyRoomDsAbnormalExitMsgObject::GetDSPort() const
{
    return ProtobufMessage.dsport();
}

void US2CNotifyRoomDsAbnormalExitMsgObject::SetDSPort(int32 Value)
{
    ProtobufMessage.set_dsport(Value);
}
// DSPort end


// AbnormalReason start

int32 US2CNotifyRoomDsAbnormalExitMsgObject::GetAbnormalReason() const
{
    return ProtobufMessage.abnormalreason();
}

void US2CNotifyRoomDsAbnormalExitMsgObject::SetAbnormalReason(int32 Value)
{
    ProtobufMessage.set_abnormalreason(Value);
}
// AbnormalReason end

