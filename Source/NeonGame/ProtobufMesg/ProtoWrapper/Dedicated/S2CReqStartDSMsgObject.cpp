// 自动生成，请勿修改！
#include "S2CReqStartDSMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CReqStartDSMsgObject::US2CReqStartDSMsgObject()
{
}

void US2CReqStartDSMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CReqStartDSMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CReqStartDSMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 US2CReqStartDSMsgObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void US2CReqStartDSMsgObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// DsCount start

int32 US2CReqStartDSMsgObject::GetDsCount() const
{
    return ProtobufMessage.dscount();
}

void US2CReqStartDSMsgObject::SetDsCount(int32 Value)
{
    ProtobufMessage.set_dscount(Value);
}
// DsCount end

