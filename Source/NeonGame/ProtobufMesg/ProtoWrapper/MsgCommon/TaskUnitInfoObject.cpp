// 自动生成，请勿修改！
#include "TaskUnitInfoObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UTaskUnitInfoObject::UTaskUnitInfoObject()
    : Message(nullptr)
{
}

void UTaskUnitInfoObject::SetProtobufMessage(PBMsg::TaskUnitInfo* Msg)
{
    Message = Msg;
}

// 获取config_id字段的值
int32 UTaskUnitInfoObject::Getconfig_id() const
{
    return Message->config_id();
}

// 设置config_id字段的值
void UTaskUnitInfoObject::Setconfig_id(int32 Value)
{
    Message->set_config_id(Value);
}

// 获取progress字段的值
int32 UTaskUnitInfoObject::Getprogress() const
{
    return Message->progress();
}

// 设置progress字段的值
void UTaskUnitInfoObject::Setprogress(int32 Value)
{
    Message->set_progress(Value);
}

// 获取status字段的值
int32 UTaskUnitInfoObject::Getstatus()
{
    // 将底层整数值转换为枚举类型
    return static_cast<int32>(Message->status());
}

// 设置status字段的值
void UTaskUnitInfoObject::Setstatus(int32 Value)
{
    // 将枚举值转换为底层整数存储
    Message->set_status(static_cast<PBMsg::ETaskStatus>(Value));
}

// 获取round_num字段的值
int32 UTaskUnitInfoObject::Getround_num() const
{
    return Message->round_num();
}

// 设置round_num字段的值
void UTaskUnitInfoObject::Setround_num(int32 Value)
{
    Message->set_round_num(Value);
}


UTaskUnitInfoObject* UTaskUnitInfoObject::CreateFrom(UTaskUnitInfoObject* Source, UObject* Outer)
{
    UTaskUnitInfoObject* NewObj = NewObject<UTaskUnitInfoObject>(Outer);
    NewObj->IsStandaloneObject = true;
    NewObj->Message = new PBMsg::TaskUnitInfo();
    NewObj->Message->CopyFrom(*Source->GetProtobufMessage());
    return NewObj;
}

bool UTaskUnitInfoObject::ExportTo(UTaskUnitInfoObject* Dest) const
{
    if (!Dest) return false;
    auto DestPBMsgPtr = Dest->GetProtobufMessage();
    if (!DestPBMsgPtr) return false;
    if (!Message) return false;
    DestPBMsgPtr->CopyFrom(*Message);
    return true;
}

void UTaskUnitInfoObject::BeginDestroy()
{
    if (Message && IsStandaloneObject)
    {
        delete Message;
    }
    Super::BeginDestroy();
}
