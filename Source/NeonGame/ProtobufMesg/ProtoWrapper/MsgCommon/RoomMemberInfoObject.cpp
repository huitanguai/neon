// 自动生成，请勿修改！
#include "RoomMemberInfoObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

URoomMemberInfoObject::URoomMemberInfoObject()
    : Message(nullptr)
{
}

void URoomMemberInfoObject::SetProtobufMessage(PBMsg::RoomMemberInfo* Msg)
{
    Message = Msg;
}

// 获取RoleInfo字段的可修改对象
UAccountRoleInfoObject* URoomMemberInfoObject::MutableRoleInfo()
{
    // 获取底层protobuf消息的可修改指针
    auto Msg = Message->mutable_roleinfo();

    // 创建UE包装对象
    auto Obj = NewObject<UAccountRoleInfoObject>(this);

    // 设置包装对象的底层protobuf消息
    Obj->SetProtobufMessage(Msg);

    return Obj;
}

// 获取ReadyStatus字段的值
int32 URoomMemberInfoObject::GetReadyStatus() const
{
    return Message->readystatus();
}

// 设置ReadyStatus字段的值
void URoomMemberInfoObject::SetReadyStatus(int32 Value)
{
    Message->set_readystatus(Value);
}

// 获取CharacterConfigID字段的值
int32 URoomMemberInfoObject::GetCharacterConfigID() const
{
    return Message->characterconfigid();
}

// 设置CharacterConfigID字段的值
void URoomMemberInfoObject::SetCharacterConfigID(int32 Value)
{
    Message->set_characterconfigid(Value);
}


int32 URoomMemberInfoObject::SizeSlotItemList()
{
    return Message->slotitemlist().size();
}

bool URoomMemberInfoObject::EmptySlotItemList()
{
    return Message->slotitemlist().empty();
}

USlotItemInfoObject* URoomMemberInfoObject::AddSlotItemList()
{
    auto RawObj = Message->mutable_slotitemlist()->Add();
    auto Obj = NewObject<USlotItemInfoObject>(this);
    Obj->SetProtobufMessage(RawObj);
    return Obj;
}

void URoomMemberInfoObject::ClearSlotItemList()
{
    Message->mutable_slotitemlist()->Clear();
}

USlotItemInfoObject* URoomMemberInfoObject::GetSlotItemList(int32 Index)
{
    auto& Ref = Message->mutable_slotitemlist()->at(Index);
    auto Obj = NewObject<USlotItemInfoObject>(this);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}

int32 URoomMemberInfoObject::SizeBagItemList()
{
    return Message->bagitemlist().size();
}

bool URoomMemberInfoObject::EmptyBagItemList()
{
    return Message->bagitemlist().empty();
}

UInventoryItemInfoObject* URoomMemberInfoObject::AddBagItemList()
{
    auto RawObj = Message->mutable_bagitemlist()->Add();
    auto Obj = NewObject<UInventoryItemInfoObject>(this);
    Obj->SetProtobufMessage(RawObj);
    return Obj;
}

void URoomMemberInfoObject::ClearBagItemList()
{
    Message->mutable_bagitemlist()->Clear();
}

UInventoryItemInfoObject* URoomMemberInfoObject::GetBagItemList(int32 Index)
{
    auto& Ref = Message->mutable_bagitemlist()->at(Index);
    auto Obj = NewObject<UInventoryItemInfoObject>(this);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}
// 获取ClientLogFullPath字段的值
FString URoomMemberInfoObject::GetClientLogFullPath() const
{
    return UTF8_TO_TCHAR(Message->clientlogfullpath().c_str());
}

// 设置ClientLogFullPath字段的值
void URoomMemberInfoObject::SetClientLogFullPath(const FString& Value)
{
    Message->set_clientlogfullpath(std::string(TCHAR_TO_UTF8(*Value)));
}

// 获取EnterStatus字段的值
int32 URoomMemberInfoObject::GetEnterStatus() const
{
    return Message->enterstatus();
}

// 设置EnterStatus字段的值
void URoomMemberInfoObject::SetEnterStatus(int32 Value)
{
    Message->set_enterstatus(Value);
}


int32 URoomMemberInfoObject::SizeTaskInfoList()
{
    return Message->taskinfolist().size();
}

bool URoomMemberInfoObject::EmptyTaskInfoList()
{
    return Message->taskinfolist().empty();
}

UTaskInfoObject* URoomMemberInfoObject::AddTaskInfoList()
{
    auto RawObj = Message->mutable_taskinfolist()->Add();
    auto Obj = NewObject<UTaskInfoObject>(this);
    Obj->SetProtobufMessage(RawObj);
    return Obj;
}

void URoomMemberInfoObject::ClearTaskInfoList()
{
    Message->mutable_taskinfolist()->Clear();
}

UTaskInfoObject* URoomMemberInfoObject::GetTaskInfoList(int32 Index)
{
    auto& Ref = Message->mutable_taskinfolist()->at(Index);
    auto Obj = NewObject<UTaskInfoObject>(this);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}

int32 URoomMemberInfoObject::SizeTaskGroupInfoList()
{
    return Message->taskgroupinfolist().size();
}

bool URoomMemberInfoObject::EmptyTaskGroupInfoList()
{
    return Message->taskgroupinfolist().empty();
}

UTaskGroupInfoObject* URoomMemberInfoObject::AddTaskGroupInfoList()
{
    auto RawObj = Message->mutable_taskgroupinfolist()->Add();
    auto Obj = NewObject<UTaskGroupInfoObject>(this);
    Obj->SetProtobufMessage(RawObj);
    return Obj;
}

void URoomMemberInfoObject::ClearTaskGroupInfoList()
{
    Message->mutable_taskgroupinfolist()->Clear();
}

UTaskGroupInfoObject* URoomMemberInfoObject::GetTaskGroupInfoList(int32 Index)
{
    auto& Ref = Message->mutable_taskgroupinfolist()->at(Index);
    auto Obj = NewObject<UTaskGroupInfoObject>(this);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}

URoomMemberInfoObject* URoomMemberInfoObject::CreateFrom(URoomMemberInfoObject* Source, UObject* Outer)
{
    URoomMemberInfoObject* NewObj = NewObject<URoomMemberInfoObject>(Outer);
    NewObj->IsStandaloneObject = true;
    NewObj->Message = new PBMsg::RoomMemberInfo();
    NewObj->Message->CopyFrom(*Source->GetProtobufMessage());
    return NewObj;
}

bool URoomMemberInfoObject::ExportTo(URoomMemberInfoObject* Dest) const
{
    if (!Dest) return false;
    auto DestPBMsgPtr = Dest->GetProtobufMessage();
    if (!DestPBMsgPtr) return false;
    if (!Message) return false;
    DestPBMsgPtr->CopyFrom(*Message);
    return true;
}

void URoomMemberInfoObject::BeginDestroy()
{
    if (Message && IsStandaloneObject)
    {
        delete Message;
    }
    Super::BeginDestroy();
}
