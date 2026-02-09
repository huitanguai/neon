// 自动生成，请勿修改！
#include "PlayerTaskGroupInfoObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UPlayerTaskGroupInfoObject::UPlayerTaskGroupInfoObject()
    : Message(nullptr)
{
}

void UPlayerTaskGroupInfoObject::SetProtobufMessage(PBMsg::PlayerTaskGroupInfo* Msg)
{
    Message = Msg;
}

// 获取ErrorCode字段的值
int32 UPlayerTaskGroupInfoObject::GetErrorCode()
{
    // 将底层整数值转换为枚举类型
    return static_cast<int32>(Message->errorcode());
}

// 设置ErrorCode字段的值
void UPlayerTaskGroupInfoObject::SetErrorCode(int32 Value)
{
    // 将枚举值转换为底层整数存储
    Message->set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}

// 获取task字段的可修改对象
UTaskGroupInfoObject* UPlayerTaskGroupInfoObject::Mutabletask()
{
    // 获取底层protobuf消息的可修改指针
    auto Msg = Message->mutable_task();

    // 创建UE包装对象
    auto Obj = NewObject<UTaskGroupInfoObject>(this);

    // 设置包装对象的底层protobuf消息
    Obj->SetProtobufMessage(Msg);

    return Obj;
}

// 获取player_id字段的值
int64 UPlayerTaskGroupInfoObject::Getplayer_id() const
{
    return Message->player_id();
}

// 设置player_id字段的值
void UPlayerTaskGroupInfoObject::Setplayer_id(int64 Value)
{
    Message->set_player_id(Value);
}


UPlayerTaskGroupInfoObject* UPlayerTaskGroupInfoObject::CreateFrom(UPlayerTaskGroupInfoObject* Source, UObject* Outer)
{
    UPlayerTaskGroupInfoObject* NewObj = NewObject<UPlayerTaskGroupInfoObject>(Outer);
    NewObj->IsStandaloneObject = true;
    NewObj->Message = new PBMsg::PlayerTaskGroupInfo();
    NewObj->Message->CopyFrom(*Source->GetProtobufMessage());
    return NewObj;
}

bool UPlayerTaskGroupInfoObject::ExportTo(UPlayerTaskGroupInfoObject* Dest) const
{
    if (!Dest) return false;
    auto DestPBMsgPtr = Dest->GetProtobufMessage();
    if (!DestPBMsgPtr) return false;
    if (!Message) return false;
    DestPBMsgPtr->CopyFrom(*Message);
    return true;
}

void UPlayerTaskGroupInfoObject::BeginDestroy()
{
    if (Message && IsStandaloneObject)
    {
        delete Message;
    }
    Super::BeginDestroy();
}
