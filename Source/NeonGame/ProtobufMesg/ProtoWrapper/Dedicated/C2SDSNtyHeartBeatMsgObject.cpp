// 自动生成，请勿修改！
#include "C2SDSNtyHeartBeatMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UC2SDSNtyHeartBeatMsgObject::UC2SDSNtyHeartBeatMsgObject()
{
}

void UC2SDSNtyHeartBeatMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UC2SDSNtyHeartBeatMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UC2SDSNtyHeartBeatMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// DSID start

int32 UC2SDSNtyHeartBeatMsgObject::GetDSID() const
{
    return ProtobufMessage.dsid();
}

void UC2SDSNtyHeartBeatMsgObject::SetDSID(int32 Value)
{
    ProtobufMessage.set_dsid(Value);
}
// DSID end

