// 自动生成，请勿修改！
#include "TaskInfoObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UTaskInfoObject::UTaskInfoObject()
    : Message(nullptr)
{
}

void UTaskInfoObject::SetProtobufMessage(PBMsg::TaskInfo* Msg)
{
    Message = Msg;
}

// 获取CfgID字段的值
int32 UTaskInfoObject::GetCfgID() const
{
    return Message->cfgid();
}

// 设置CfgID字段的值
void UTaskInfoObject::SetCfgID(int32 Value)
{
    Message->set_cfgid(Value);
}

// 获取Status字段的值
int32 UTaskInfoObject::GetStatus()
{
    // 将底层整数值转换为枚举类型
    return static_cast<int32>(Message->status());
}

// 设置Status字段的值
void UTaskInfoObject::SetStatus(int32 Value)
{
    // 将枚举值转换为底层整数存储
    Message->set_status(static_cast<PBMsg::ETaskStatus>(Value));
}

// 获取Progress字段的值
int32 UTaskInfoObject::GetProgress() const
{
    return Message->progress();
}

// 设置Progress字段的值
void UTaskInfoObject::SetProgress(int32 Value)
{
    Message->set_progress(Value);
}


UTaskInfoObject* UTaskInfoObject::CreateFrom(UTaskInfoObject* Source, UObject* Outer)
{
    UTaskInfoObject* NewObj = NewObject<UTaskInfoObject>(Outer);
    NewObj->IsStandaloneObject = true;
    NewObj->Message = new PBMsg::TaskInfo();
    NewObj->Message->CopyFrom(*Source->GetProtobufMessage());
    return NewObj;
}

bool UTaskInfoObject::ExportTo(UTaskInfoObject* Dest) const
{
    if (!Dest) return false;
    auto DestPBMsgPtr = Dest->GetProtobufMessage();
    if (!DestPBMsgPtr) return false;
    if (!Message) return false;
    DestPBMsgPtr->CopyFrom(*Message);
    return true;
}

void UTaskInfoObject::BeginDestroy()
{
    if (Message && IsStandaloneObject)
    {
        delete Message;
    }
    Super::BeginDestroy();
}
