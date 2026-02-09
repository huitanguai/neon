// 自动生成，请勿修改！
#include "C2SReqStopDSMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UC2SReqStopDSMsgObject::UC2SReqStopDSMsgObject()
{
}

void UC2SReqStopDSMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UC2SReqStopDSMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UC2SReqStopDSMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// DSID start

int32 UC2SReqStopDSMsgObject::GetDSID() const
{
    return ProtobufMessage.dsid();
}

void UC2SReqStopDSMsgObject::SetDSID(int32 Value)
{
    ProtobufMessage.set_dsid(Value);
}
// DSID end

