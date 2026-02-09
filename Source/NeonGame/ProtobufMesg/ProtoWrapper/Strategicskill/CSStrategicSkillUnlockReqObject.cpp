// 自动生成，请勿修改！
#include "CSStrategicSkillUnlockReqObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSStrategicSkillUnlockReqObject::UCSStrategicSkillUnlockReqObject()
{
}

void UCSStrategicSkillUnlockReqObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSStrategicSkillUnlockReqObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSStrategicSkillUnlockReqObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// skill_id start

int32 UCSStrategicSkillUnlockReqObject::Getskill_id() const
{
    return ProtobufMessage.skill_id();
}

void UCSStrategicSkillUnlockReqObject::Setskill_id(int32 Value)
{
    ProtobufMessage.set_skill_id(Value);
}
// skill_id end

