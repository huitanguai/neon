// 自动生成，请勿修改！
#include "S2CDSNtyReadyMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CDSNtyReadyMsgObject::US2CDSNtyReadyMsgObject()
{
}

void US2CDSNtyReadyMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CDSNtyReadyMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CDSNtyReadyMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 US2CDSNtyReadyMsgObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void US2CDSNtyReadyMsgObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// DSID start

int32 US2CDSNtyReadyMsgObject::GetDSID() const
{
    return ProtobufMessage.dsid();
}

void US2CDSNtyReadyMsgObject::SetDSID(int32 Value)
{
    ProtobufMessage.set_dsid(Value);
}
// DSID end

