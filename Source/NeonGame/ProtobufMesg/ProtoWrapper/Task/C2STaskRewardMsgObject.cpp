// 自动生成，请勿修改！
#include "C2STaskRewardMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UC2STaskRewardMsgObject::UC2STaskRewardMsgObject()
{
}

void UC2STaskRewardMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UC2STaskRewardMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UC2STaskRewardMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// CfgID start

int32 UC2STaskRewardMsgObject::GetCfgID() const
{
    return ProtobufMessage.cfgid();
}

void UC2STaskRewardMsgObject::SetCfgID(int32 Value)
{
    ProtobufMessage.set_cfgid(Value);
}
// CfgID end

