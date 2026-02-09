// 自动生成，请勿修改！
#include "TaskGroupInfoObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UTaskGroupInfoObject::UTaskGroupInfoObject()
    : Message(nullptr)
{
}

void UTaskGroupInfoObject::SetProtobufMessage(PBMsg::TaskGroupInfo* Msg)
{
    Message = Msg;
}

// 获取config_id字段的值
int32 UTaskGroupInfoObject::Getconfig_id() const
{
    return Message->config_id();
}

// 设置config_id字段的值
void UTaskGroupInfoObject::Setconfig_id(int32 Value)
{
    Message->set_config_id(Value);
}

// 获取status字段的值
int32 UTaskGroupInfoObject::Getstatus()
{
    // 将底层整数值转换为枚举类型
    return static_cast<int32>(Message->status());
}

// 设置status字段的值
void UTaskGroupInfoObject::Setstatus(int32 Value)
{
    // 将枚举值转换为底层整数存储
    Message->set_status(static_cast<PBMsg::ETaskStatus>(Value));
}


int32 UTaskGroupInfoObject::Sizetask_list()
{
    return Message->task_list().size();
}

bool UTaskGroupInfoObject::Emptytask_list()
{
    return Message->task_list().empty();
}

UTaskUnitInfoObject* UTaskGroupInfoObject::Addtask_list()
{
    auto RawObj = Message->mutable_task_list()->Add();
    auto Obj = NewObject<UTaskUnitInfoObject>(this);
    Obj->SetProtobufMessage(RawObj);
    return Obj;
}

void UTaskGroupInfoObject::Cleartask_list()
{
    Message->mutable_task_list()->Clear();
}

UTaskUnitInfoObject* UTaskGroupInfoObject::Gettask_list(int32 Index)
{
    auto& Ref = Message->mutable_task_list()->at(Index);
    auto Obj = NewObject<UTaskUnitInfoObject>(this);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}
// 获取round_num字段的值
int32 UTaskGroupInfoObject::Getround_num() const
{
    return Message->round_num();
}

// 设置round_num字段的值
void UTaskGroupInfoObject::Setround_num(int32 Value)
{
    Message->set_round_num(Value);
}


UTaskGroupInfoObject* UTaskGroupInfoObject::CreateFrom(UTaskGroupInfoObject* Source, UObject* Outer)
{
    UTaskGroupInfoObject* NewObj = NewObject<UTaskGroupInfoObject>(Outer);
    NewObj->IsStandaloneObject = true;
    NewObj->Message = new PBMsg::TaskGroupInfo();
    NewObj->Message->CopyFrom(*Source->GetProtobufMessage());
    return NewObj;
}

bool UTaskGroupInfoObject::ExportTo(UTaskGroupInfoObject* Dest) const
{
    if (!Dest) return false;
    auto DestPBMsgPtr = Dest->GetProtobufMessage();
    if (!DestPBMsgPtr) return false;
    if (!Message) return false;
    DestPBMsgPtr->CopyFrom(*Message);
    return true;
}

void UTaskGroupInfoObject::BeginDestroy()
{
    if (Message && IsStandaloneObject)
    {
        delete Message;
    }
    Super::BeginDestroy();
}
