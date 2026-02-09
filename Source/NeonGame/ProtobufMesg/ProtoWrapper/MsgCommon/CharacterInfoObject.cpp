// 自动生成，请勿修改！
#include "CharacterInfoObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCharacterInfoObject::UCharacterInfoObject()
    : Message(nullptr)
{
}

void UCharacterInfoObject::SetProtobufMessage(PBMsg::CharacterInfo* Msg)
{
    Message = Msg;
}

// 获取CharacterId字段的值
int32 UCharacterInfoObject::GetCharacterId() const
{
    return Message->characterid();
}

// 设置CharacterId字段的值
void UCharacterInfoObject::SetCharacterId(int32 Value)
{
    Message->set_characterid(Value);
}


int32 UCharacterInfoObject::SizeSkillIdList()
{
    return Message->skillidlist().size();
}

bool UCharacterInfoObject::EmptySkillIdList()
{
    return Message->skillidlist().empty();
}

void UCharacterInfoObject::AddSkillIdList(int32 Value)
{
    Message->mutable_skillidlist()->Add(Value);
}

void UCharacterInfoObject::ClearSkillIdList()
{
    Message->mutable_skillidlist()->Clear();
}

int32 UCharacterInfoObject::GetSkillIdList(const int32 Index)
{
    return Message->skillidlist().at(Index);
}
// 获取EquipedSkillId字段的值
int32 UCharacterInfoObject::GetEquipedSkillId() const
{
    return Message->equipedskillid();
}

// 设置EquipedSkillId字段的值
void UCharacterInfoObject::SetEquipedSkillId(int32 Value)
{
    Message->set_equipedskillid(Value);
}


UCharacterInfoObject* UCharacterInfoObject::CreateFrom(UCharacterInfoObject* Source, UObject* Outer)
{
    UCharacterInfoObject* NewObj = NewObject<UCharacterInfoObject>(Outer);
    NewObj->IsStandaloneObject = true;
    NewObj->Message = new PBMsg::CharacterInfo();
    NewObj->Message->CopyFrom(*Source->GetProtobufMessage());
    return NewObj;
}

bool UCharacterInfoObject::ExportTo(UCharacterInfoObject* Dest) const
{
    if (!Dest) return false;
    auto DestPBMsgPtr = Dest->GetProtobufMessage();
    if (!DestPBMsgPtr) return false;
    if (!Message) return false;
    DestPBMsgPtr->CopyFrom(*Message);
    return true;
}

void UCharacterInfoObject::BeginDestroy()
{
    if (Message && IsStandaloneObject)
    {
        delete Message;
    }
    Super::BeginDestroy();
}
