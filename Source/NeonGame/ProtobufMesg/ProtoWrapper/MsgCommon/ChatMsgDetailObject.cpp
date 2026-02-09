// 自动生成，请勿修改！
#include "ChatMsgDetailObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UChatMsgDetailObject::UChatMsgDetailObject()
    : Message(nullptr)
{
}

void UChatMsgDetailObject::SetProtobufMessage(PBMsg::ChatMsgDetail* Msg)
{
    Message = Msg;
}

// 获取id字段的值
int32 UChatMsgDetailObject::Getid() const
{
    return Message->id();
}

// 设置id字段的值
void UChatMsgDetailObject::Setid(int32 Value)
{
    Message->set_id(Value);
}

// 获取sender字段的可修改对象
UChatSenderObject* UChatMsgDetailObject::Mutablesender()
{
    // 获取底层protobuf消息的可修改指针
    auto Msg = Message->mutable_sender();

    // 创建UE包装对象
    auto Obj = NewObject<UChatSenderObject>(this);

    // 设置包装对象的底层protobuf消息
    Obj->SetProtobufMessage(Msg);

    return Obj;
}

// 获取chat_at字段的值
int32 UChatMsgDetailObject::Getchat_at() const
{
    return Message->chat_at();
}

// 设置chat_at字段的值
void UChatMsgDetailObject::Setchat_at(int32 Value)
{
    Message->set_chat_at(Value);
}

// 获取text字段的值
FString UChatMsgDetailObject::Gettext() const
{
    return UTF8_TO_TCHAR(Message->text().c_str());
}

// 设置text字段的值
void UChatMsgDetailObject::Settext(const FString& Value)
{
    Message->set_text(std::string(TCHAR_TO_UTF8(*Value)));
}


UChatMsgDetailObject* UChatMsgDetailObject::CreateFrom(UChatMsgDetailObject* Source, UObject* Outer)
{
    UChatMsgDetailObject* NewObj = NewObject<UChatMsgDetailObject>(Outer);
    NewObj->IsStandaloneObject = true;
    NewObj->Message = new PBMsg::ChatMsgDetail();
    NewObj->Message->CopyFrom(*Source->GetProtobufMessage());
    return NewObj;
}

bool UChatMsgDetailObject::ExportTo(UChatMsgDetailObject* Dest) const
{
    if (!Dest) return false;
    auto DestPBMsgPtr = Dest->GetProtobufMessage();
    if (!DestPBMsgPtr) return false;
    if (!Message) return false;
    DestPBMsgPtr->CopyFrom(*Message);
    return true;
}

void UChatMsgDetailObject::BeginDestroy()
{
    if (Message && IsStandaloneObject)
    {
        delete Message;
    }
    Super::BeginDestroy();
}
