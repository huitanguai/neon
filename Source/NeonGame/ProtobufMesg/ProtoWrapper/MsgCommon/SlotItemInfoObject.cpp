// 自动生成，请勿修改！
#include "SlotItemInfoObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

USlotItemInfoObject::USlotItemInfoObject()
    : Message(nullptr)
{
}

void USlotItemInfoObject::SetProtobufMessage(PBMsg::SlotItemInfo* Msg)
{
    Message = Msg;
}

// 获取SlotType字段的值
int32 USlotItemInfoObject::GetSlotType() const
{
    return Message->slottype();
}

// 设置SlotType字段的值
void USlotItemInfoObject::SetSlotType(int32 Value)
{
    Message->set_slottype(Value);
}

// 获取Count字段的值
int32 USlotItemInfoObject::GetCount() const
{
    return Message->count();
}

// 设置Count字段的值
void USlotItemInfoObject::SetCount(int32 Value)
{
    Message->set_count(Value);
}

// 获取CfgID字段的值
int32 USlotItemInfoObject::GetCfgID() const
{
    return Message->cfgid();
}

// 设置CfgID字段的值
void USlotItemInfoObject::SetCfgID(int32 Value)
{
    Message->set_cfgid(Value);
}

// 获取InstanceID字段的值
int64 USlotItemInfoObject::GetInstanceID() const
{
    return Message->instanceid();
}

// 设置InstanceID字段的值
void USlotItemInfoObject::SetInstanceID(int64 Value)
{
    Message->set_instanceid(Value);
}


USlotItemInfoObject* USlotItemInfoObject::CreateFrom(USlotItemInfoObject* Source, UObject* Outer)
{
    USlotItemInfoObject* NewObj = NewObject<USlotItemInfoObject>(Outer);
    NewObj->IsStandaloneObject = true;
    NewObj->Message = new PBMsg::SlotItemInfo();
    NewObj->Message->CopyFrom(*Source->GetProtobufMessage());
    return NewObj;
}

bool USlotItemInfoObject::ExportTo(USlotItemInfoObject* Dest) const
{
    if (!Dest) return false;
    auto DestPBMsgPtr = Dest->GetProtobufMessage();
    if (!DestPBMsgPtr) return false;
    if (!Message) return false;
    DestPBMsgPtr->CopyFrom(*Message);
    return true;
}

void USlotItemInfoObject::BeginDestroy()
{
    if (Message && IsStandaloneObject)
    {
        delete Message;
    }
    Super::BeginDestroy();
}
