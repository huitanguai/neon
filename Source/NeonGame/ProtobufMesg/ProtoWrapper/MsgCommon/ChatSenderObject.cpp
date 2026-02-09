// 自动生成，请勿修改！
#include "ChatSenderObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UChatSenderObject::UChatSenderObject()
    : Message(nullptr)
{
}

void UChatSenderObject::SetProtobufMessage(PBMsg::ChatSender* Msg)
{
    Message = Msg;
}

// 获取uid字段的值
int64 UChatSenderObject::Getuid() const
{
    return Message->uid();
}

// 设置uid字段的值
void UChatSenderObject::Setuid(int64 Value)
{
    Message->set_uid(Value);
}

// 获取name字段的值
FString UChatSenderObject::Getname() const
{
    return UTF8_TO_TCHAR(Message->name().c_str());
}

// 设置name字段的值
void UChatSenderObject::Setname(const FString& Value)
{
    Message->set_name(std::string(TCHAR_TO_UTF8(*Value)));
}


UChatSenderObject* UChatSenderObject::CreateFrom(UChatSenderObject* Source, UObject* Outer)
{
    UChatSenderObject* NewObj = NewObject<UChatSenderObject>(Outer);
    NewObj->IsStandaloneObject = true;
    NewObj->Message = new PBMsg::ChatSender();
    NewObj->Message->CopyFrom(*Source->GetProtobufMessage());
    return NewObj;
}

bool UChatSenderObject::ExportTo(UChatSenderObject* Dest) const
{
    if (!Dest) return false;
    auto DestPBMsgPtr = Dest->GetProtobufMessage();
    if (!DestPBMsgPtr) return false;
    if (!Message) return false;
    DestPBMsgPtr->CopyFrom(*Message);
    return true;
}

void UChatSenderObject::BeginDestroy()
{
    if (Message && IsStandaloneObject)
    {
        delete Message;
    }
    Super::BeginDestroy();
}
