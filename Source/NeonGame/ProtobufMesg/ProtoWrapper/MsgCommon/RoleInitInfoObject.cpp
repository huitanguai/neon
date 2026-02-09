// 自动生成，请勿修改！
#include "RoleInitInfoObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

URoleInitInfoObject::URoleInitInfoObject()
    : Message(nullptr)
{
}

void URoleInitInfoObject::SetProtobufMessage(PBMsg::RoleInitInfo* Msg)
{
    Message = Msg;
}

// 获取CharacterConfigID字段的值
int32 URoleInitInfoObject::GetCharacterConfigID() const
{
    return Message->characterconfigid();
}

// 设置CharacterConfigID字段的值
void URoleInitInfoObject::SetCharacterConfigID(int32 Value)
{
    Message->set_characterconfigid(Value);
}

// 获取NewbieMark字段的值
int32 URoleInitInfoObject::GetNewbieMark() const
{
    return Message->newbiemark();
}

// 设置NewbieMark字段的值
void URoleInitInfoObject::SetNewbieMark(int32 Value)
{
    Message->set_newbiemark(Value);
}


URoleInitInfoObject* URoleInitInfoObject::CreateFrom(URoleInitInfoObject* Source, UObject* Outer)
{
    URoleInitInfoObject* NewObj = NewObject<URoleInitInfoObject>(Outer);
    NewObj->IsStandaloneObject = true;
    NewObj->Message = new PBMsg::RoleInitInfo();
    NewObj->Message->CopyFrom(*Source->GetProtobufMessage());
    return NewObj;
}

bool URoleInitInfoObject::ExportTo(URoleInitInfoObject* Dest) const
{
    if (!Dest) return false;
    auto DestPBMsgPtr = Dest->GetProtobufMessage();
    if (!DestPBMsgPtr) return false;
    if (!Message) return false;
    DestPBMsgPtr->CopyFrom(*Message);
    return true;
}

void URoleInitInfoObject::BeginDestroy()
{
    if (Message && IsStandaloneObject)
    {
        delete Message;
    }
    Super::BeginDestroy();
}
