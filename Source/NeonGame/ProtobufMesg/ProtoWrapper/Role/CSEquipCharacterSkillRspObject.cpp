// 自动生成，请勿修改！
#include "CSEquipCharacterSkillRspObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSEquipCharacterSkillRspObject::UCSEquipCharacterSkillRspObject()
{
}

void UCSEquipCharacterSkillRspObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSEquipCharacterSkillRspObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSEquipCharacterSkillRspObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 UCSEquipCharacterSkillRspObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void UCSEquipCharacterSkillRspObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// CharacterId start

int32 UCSEquipCharacterSkillRspObject::GetCharacterId() const
{
    return ProtobufMessage.characterid();
}

void UCSEquipCharacterSkillRspObject::SetCharacterId(int32 Value)
{
    ProtobufMessage.set_characterid(Value);
}
// CharacterId end


// SkillId start

int32 UCSEquipCharacterSkillRspObject::GetSkillId() const
{
    return ProtobufMessage.skillid();
}

void UCSEquipCharacterSkillRspObject::SetSkillId(int32 Value)
{
    ProtobufMessage.set_skillid(Value);
}
// SkillId end

