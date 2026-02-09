// 自动生成，请勿修改！
#include "CSUpgradeTalentReqObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSUpgradeTalentReqObject::UCSUpgradeTalentReqObject()
{
}

void UCSUpgradeTalentReqObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSUpgradeTalentReqObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSUpgradeTalentReqObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// TalentId start

int32 UCSUpgradeTalentReqObject::GetTalentId() const
{
    return ProtobufMessage.talentid();
}

void UCSUpgradeTalentReqObject::SetTalentId(int32 Value)
{
    ProtobufMessage.set_talentid(Value);
}
// TalentId end

