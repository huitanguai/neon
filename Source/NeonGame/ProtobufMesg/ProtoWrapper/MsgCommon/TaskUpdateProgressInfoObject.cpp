// 自动生成，请勿修改！
#include "TaskUpdateProgressInfoObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UTaskUpdateProgressInfoObject::UTaskUpdateProgressInfoObject()
    : Message(nullptr)
{
}

void UTaskUpdateProgressInfoObject::SetProtobufMessage(PBMsg::TaskUpdateProgressInfo* Msg)
{
    Message = Msg;
}

// 获取config_id字段的值
int32 UTaskUpdateProgressInfoObject::Getconfig_id() const
{
    return Message->config_id();
}

// 设置config_id字段的值
void UTaskUpdateProgressInfoObject::Setconfig_id(int32 Value)
{
    Message->set_config_id(Value);
}

// 获取task_unit_id字段的值
int32 UTaskUpdateProgressInfoObject::Gettask_unit_id() const
{
    return Message->task_unit_id();
}

// 设置task_unit_id字段的值
void UTaskUpdateProgressInfoObject::Settask_unit_id(int32 Value)
{
    Message->set_task_unit_id(Value);
}

// 获取progress字段的值
int32 UTaskUpdateProgressInfoObject::Getprogress() const
{
    return Message->progress();
}

// 设置progress字段的值
void UTaskUpdateProgressInfoObject::Setprogress(int32 Value)
{
    Message->set_progress(Value);
}

// 获取player_id字段的值
int64 UTaskUpdateProgressInfoObject::Getplayer_id() const
{
    return Message->player_id();
}

// 设置player_id字段的值
void UTaskUpdateProgressInfoObject::Setplayer_id(int64 Value)
{
    Message->set_player_id(Value);
}


UTaskUpdateProgressInfoObject* UTaskUpdateProgressInfoObject::CreateFrom(UTaskUpdateProgressInfoObject* Source, UObject* Outer)
{
    UTaskUpdateProgressInfoObject* NewObj = NewObject<UTaskUpdateProgressInfoObject>(Outer);
    NewObj->IsStandaloneObject = true;
    NewObj->Message = new PBMsg::TaskUpdateProgressInfo();
    NewObj->Message->CopyFrom(*Source->GetProtobufMessage());
    return NewObj;
}

bool UTaskUpdateProgressInfoObject::ExportTo(UTaskUpdateProgressInfoObject* Dest) const
{
    if (!Dest) return false;
    auto DestPBMsgPtr = Dest->GetProtobufMessage();
    if (!DestPBMsgPtr) return false;
    if (!Message) return false;
    DestPBMsgPtr->CopyFrom(*Message);
    return true;
}

void UTaskUpdateProgressInfoObject::BeginDestroy()
{
    if (Message && IsStandaloneObject)
    {
        delete Message;
    }
    Super::BeginDestroy();
}
