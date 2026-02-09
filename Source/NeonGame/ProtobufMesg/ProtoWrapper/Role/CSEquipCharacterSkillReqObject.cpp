// 自动生成，请勿修改！
#include "CSEquipCharacterSkillReqObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSEquipCharacterSkillReqObject::UCSEquipCharacterSkillReqObject()
{
}

void UCSEquipCharacterSkillReqObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSEquipCharacterSkillReqObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSEquipCharacterSkillReqObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// CharacterId start

int32 UCSEquipCharacterSkillReqObject::GetCharacterId() const
{
    return ProtobufMessage.characterid();
}

void UCSEquipCharacterSkillReqObject::SetCharacterId(int32 Value)
{
    ProtobufMessage.set_characterid(Value);
}
// CharacterId end


// SkillId start

int32 UCSEquipCharacterSkillReqObject::GetSkillId() const
{
    return ProtobufMessage.skillid();
}

void UCSEquipCharacterSkillReqObject::SetSkillId(int32 Value)
{
    ProtobufMessage.set_skillid(Value);
}
// SkillId end

