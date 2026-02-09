// 自动生成，请勿修改！
#include "TalentInfoObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UTalentInfoObject::UTalentInfoObject()
    : Message(nullptr)
{
}

void UTalentInfoObject::SetProtobufMessage(PBMsg::TalentInfo* Msg)
{
    Message = Msg;
}

// 获取TalentId字段的值
int32 UTalentInfoObject::GetTalentId() const
{
    return Message->talentid();
}

// 设置TalentId字段的值
void UTalentInfoObject::SetTalentId(int32 Value)
{
    Message->set_talentid(Value);
}

// 获取TalentLevel字段的值
int32 UTalentInfoObject::GetTalentLevel() const
{
    return Message->talentlevel();
}

// 设置TalentLevel字段的值
void UTalentInfoObject::SetTalentLevel(int32 Value)
{
    Message->set_talentlevel(Value);
}

// 获取TalentStatus字段的值
int32 UTalentInfoObject::GetTalentStatus() const
{
    return Message->talentstatus();
}

// 设置TalentStatus字段的值
void UTalentInfoObject::SetTalentStatus(int32 Value)
{
    Message->set_talentstatus(Value);
}

// 获取EnoughItemUpgrade字段的值
int32 UTalentInfoObject::GetEnoughItemUpgrade() const
{
    return Message->enoughitemupgrade();
}

// 设置EnoughItemUpgrade字段的值
void UTalentInfoObject::SetEnoughItemUpgrade(int32 Value)
{
    Message->set_enoughitemupgrade(Value);
}


UTalentInfoObject* UTalentInfoObject::CreateFrom(UTalentInfoObject* Source, UObject* Outer)
{
    UTalentInfoObject* NewObj = NewObject<UTalentInfoObject>(Outer);
    NewObj->IsStandaloneObject = true;
    NewObj->Message = new PBMsg::TalentInfo();
    NewObj->Message->CopyFrom(*Source->GetProtobufMessage());
    return NewObj;
}

bool UTalentInfoObject::ExportTo(UTalentInfoObject* Dest) const
{
    if (!Dest) return false;
    auto DestPBMsgPtr = Dest->GetProtobufMessage();
    if (!DestPBMsgPtr) return false;
    if (!Message) return false;
    DestPBMsgPtr->CopyFrom(*Message);
    return true;
}

void UTalentInfoObject::BeginDestroy()
{
    if (Message && IsStandaloneObject)
    {
        delete Message;
    }
    Super::BeginDestroy();
}
