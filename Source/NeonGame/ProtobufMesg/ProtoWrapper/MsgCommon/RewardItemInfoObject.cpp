// 自动生成，请勿修改！
#include "RewardItemInfoObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

URewardItemInfoObject::URewardItemInfoObject()
    : Message(nullptr)
{
}

void URewardItemInfoObject::SetProtobufMessage(PBMsg::RewardItemInfo* Msg)
{
    Message = Msg;
}

// 获取CfgID字段的值
int32 URewardItemInfoObject::GetCfgID() const
{
    return Message->cfgid();
}

// 设置CfgID字段的值
void URewardItemInfoObject::SetCfgID(int32 Value)
{
    Message->set_cfgid(Value);
}

// 获取Count字段的值
int32 URewardItemInfoObject::GetCount() const
{
    return Message->count();
}

// 设置Count字段的值
void URewardItemInfoObject::SetCount(int32 Value)
{
    Message->set_count(Value);
}

// 获取Durability字段的值
int32 URewardItemInfoObject::GetDurability() const
{
    return Message->durability();
}

// 设置Durability字段的值
void URewardItemInfoObject::SetDurability(int32 Value)
{
    Message->set_durability(Value);
}

// 获取InstanceID字段的值
int64 URewardItemInfoObject::GetInstanceID() const
{
    return Message->instanceid();
}

// 设置InstanceID字段的值
void URewardItemInfoObject::SetInstanceID(int64 Value)
{
    Message->set_instanceid(Value);
}


URewardItemInfoObject* URewardItemInfoObject::CreateFrom(URewardItemInfoObject* Source, UObject* Outer)
{
    URewardItemInfoObject* NewObj = NewObject<URewardItemInfoObject>(Outer);
    NewObj->IsStandaloneObject = true;
    NewObj->Message = new PBMsg::RewardItemInfo();
    NewObj->Message->CopyFrom(*Source->GetProtobufMessage());
    return NewObj;
}

bool URewardItemInfoObject::ExportTo(URewardItemInfoObject* Dest) const
{
    if (!Dest) return false;
    auto DestPBMsgPtr = Dest->GetProtobufMessage();
    if (!DestPBMsgPtr) return false;
    if (!Message) return false;
    DestPBMsgPtr->CopyFrom(*Message);
    return true;
}

void URewardItemInfoObject::BeginDestroy()
{
    if (Message && IsStandaloneObject)
    {
        delete Message;
    }
    Super::BeginDestroy();
}
