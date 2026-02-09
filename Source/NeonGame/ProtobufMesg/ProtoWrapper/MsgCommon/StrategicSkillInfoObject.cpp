// 自动生成，请勿修改！
#include "StrategicSkillInfoObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UStrategicSkillInfoObject::UStrategicSkillInfoObject()
    : Message(nullptr)
{
}

void UStrategicSkillInfoObject::SetProtobufMessage(PBMsg::StrategicSkillInfo* Msg)
{
    Message = Msg;
}

// 获取skill_id字段的值
int32 UStrategicSkillInfoObject::Getskill_id() const
{
    return Message->skill_id();
}

// 设置skill_id字段的值
void UStrategicSkillInfoObject::Setskill_id(int32 Value)
{
    Message->set_skill_id(Value);
}

// 获取skill_status字段的值
int32 UStrategicSkillInfoObject::Getskill_status() const
{
    return Message->skill_status();
}

// 设置skill_status字段的值
void UStrategicSkillInfoObject::Setskill_status(int32 Value)
{
    Message->set_skill_status(Value);
}


UStrategicSkillInfoObject* UStrategicSkillInfoObject::CreateFrom(UStrategicSkillInfoObject* Source, UObject* Outer)
{
    UStrategicSkillInfoObject* NewObj = NewObject<UStrategicSkillInfoObject>(Outer);
    NewObj->IsStandaloneObject = true;
    NewObj->Message = new PBMsg::StrategicSkillInfo();
    NewObj->Message->CopyFrom(*Source->GetProtobufMessage());
    return NewObj;
}

bool UStrategicSkillInfoObject::ExportTo(UStrategicSkillInfoObject* Dest) const
{
    if (!Dest) return false;
    auto DestPBMsgPtr = Dest->GetProtobufMessage();
    if (!DestPBMsgPtr) return false;
    if (!Message) return false;
    DestPBMsgPtr->CopyFrom(*Message);
    return true;
}

void UStrategicSkillInfoObject::BeginDestroy()
{
    if (Message && IsStandaloneObject)
    {
        delete Message;
    }
    Super::BeginDestroy();
}
