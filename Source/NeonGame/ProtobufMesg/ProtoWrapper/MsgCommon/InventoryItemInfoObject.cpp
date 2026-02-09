// 自动生成，请勿修改！
#include "InventoryItemInfoObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UInventoryItemInfoObject::UInventoryItemInfoObject()
    : Message(nullptr)
{
}

void UInventoryItemInfoObject::SetProtobufMessage(PBMsg::InventoryItemInfo* Msg)
{
    Message = Msg;
}

// 获取ItemInstanceID字段的值
int64 UInventoryItemInfoObject::GetItemInstanceID() const
{
    return Message->iteminstanceid();
}

// 设置ItemInstanceID字段的值
void UInventoryItemInfoObject::SetItemInstanceID(int64 Value)
{
    Message->set_iteminstanceid(Value);
}

// 获取ItemCfgID字段的值
int32 UInventoryItemInfoObject::GetItemCfgID() const
{
    return Message->itemcfgid();
}

// 设置ItemCfgID字段的值
void UInventoryItemInfoObject::SetItemCfgID(int32 Value)
{
    Message->set_itemcfgid(Value);
}

// 获取ItemNum字段的值
int32 UInventoryItemInfoObject::GetItemNum() const
{
    return Message->itemnum();
}

// 设置ItemNum字段的值
void UInventoryItemInfoObject::SetItemNum(int32 Value)
{
    Message->set_itemnum(Value);
}

// 获取Position字段的值
int32 UInventoryItemInfoObject::GetPosition() const
{
    return Message->position();
}

// 设置Position字段的值
void UInventoryItemInfoObject::SetPosition(int32 Value)
{
    Message->set_position(Value);
}

// 获取Equipped字段的值
bool UInventoryItemInfoObject::GetEquipped() const
{
    return Message->equipped();
}

// 设置Equipped字段的值
void UInventoryItemInfoObject::SetEquipped(bool Value)
{
    Message->set_equipped(Value);
}

// 获取Durability字段的值
int32 UInventoryItemInfoObject::GetDurability() const
{
    return Message->durability();
}

// 设置Durability字段的值
void UInventoryItemInfoObject::SetDurability(int32 Value)
{
    Message->set_durability(Value);
}

// 获取MaxDurability字段的值
int32 UInventoryItemInfoObject::GetMaxDurability() const
{
    return Message->maxdurability();
}

// 设置MaxDurability字段的值
void UInventoryItemInfoObject::SetMaxDurability(int32 Value)
{
    Message->set_maxdurability(Value);
}

// 获取RepairCount字段的值
int32 UInventoryItemInfoObject::GetRepairCount() const
{
    return Message->repaircount();
}

// 设置RepairCount字段的值
void UInventoryItemInfoObject::SetRepairCount(int32 Value)
{
    Message->set_repaircount(Value);
}


UInventoryItemInfoObject* UInventoryItemInfoObject::CreateFrom(UInventoryItemInfoObject* Source, UObject* Outer)
{
    UInventoryItemInfoObject* NewObj = NewObject<UInventoryItemInfoObject>(Outer);
    NewObj->IsStandaloneObject = true;
    NewObj->Message = new PBMsg::InventoryItemInfo();
    NewObj->Message->CopyFrom(*Source->GetProtobufMessage());
    return NewObj;
}

bool UInventoryItemInfoObject::ExportTo(UInventoryItemInfoObject* Dest) const
{
    if (!Dest) return false;
    auto DestPBMsgPtr = Dest->GetProtobufMessage();
    if (!DestPBMsgPtr) return false;
    if (!Message) return false;
    DestPBMsgPtr->CopyFrom(*Message);
    return true;
}

void UInventoryItemInfoObject::BeginDestroy()
{
    if (Message && IsStandaloneObject)
    {
        delete Message;
    }
    Super::BeginDestroy();
}
