// 自动生成，请勿修改！
#include "FriendInfoObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UFriendInfoObject::UFriendInfoObject()
    : Message(nullptr)
{
}

void UFriendInfoObject::SetProtobufMessage(PBMsg::FriendInfo* Msg)
{
    Message = Msg;
}

// 获取RoleInfo字段的可修改对象
UAccountRoleInfoObject* UFriendInfoObject::MutableRoleInfo()
{
    // 获取底层protobuf消息的可修改指针
    auto Msg = Message->mutable_roleinfo();

    // 创建UE包装对象
    auto Obj = NewObject<UAccountRoleInfoObject>(this);

    // 设置包装对象的底层protobuf消息
    Obj->SetProtobufMessage(Msg);

    return Obj;
}

// 获取Level字段的值
int32 UFriendInfoObject::GetLevel() const
{
    return Message->level();
}

// 设置Level字段的值
void UFriendInfoObject::SetLevel(int32 Value)
{
    Message->set_level(Value);
}

// 获取AvatarUri字段的值
FString UFriendInfoObject::GetAvatarUri() const
{
    return UTF8_TO_TCHAR(Message->avataruri().c_str());
}

// 设置AvatarUri字段的值
void UFriendInfoObject::SetAvatarUri(const FString& Value)
{
    Message->set_avataruri(std::string(TCHAR_TO_UTF8(*Value)));
}

// 获取Sex字段的值
int32 UFriendInfoObject::GetSex() const
{
    return Message->sex();
}

// 设置Sex字段的值
void UFriendInfoObject::SetSex(int32 Value)
{
    Message->set_sex(Value);
}

// 获取IsOnline字段的值
int32 UFriendInfoObject::GetIsOnline() const
{
    return Message->isonline();
}

// 设置IsOnline字段的值
void UFriendInfoObject::SetIsOnline(int32 Value)
{
    Message->set_isonline(Value);
}

// 获取MapId字段的值
int32 UFriendInfoObject::GetMapId() const
{
    return Message->mapid();
}

// 设置MapId字段的值
void UFriendInfoObject::SetMapId(int32 Value)
{
    Message->set_mapid(Value);
}

// 获取CurMember字段的值
int32 UFriendInfoObject::GetCurMember() const
{
    return Message->curmember();
}

// 设置CurMember字段的值
void UFriendInfoObject::SetCurMember(int32 Value)
{
    Message->set_curmember(Value);
}

// 获取MaxMember字段的值
int32 UFriendInfoObject::GetMaxMember() const
{
    return Message->maxmember();
}

// 设置MaxMember字段的值
void UFriendInfoObject::SetMaxMember(int32 Value)
{
    Message->set_maxmember(Value);
}

// 获取SceneStatus字段的值
int32 UFriendInfoObject::GetSceneStatus() const
{
    return Message->scenestatus();
}

// 设置SceneStatus字段的值
void UFriendInfoObject::SetSceneStatus(int32 Value)
{
    Message->set_scenestatus(Value);
}

// 获取ScendStatus字段的值
int32 UFriendInfoObject::GetScendStatus() const
{
    return Message->scendstatus();
}

// 设置ScendStatus字段的值
void UFriendInfoObject::SetScendStatus(int32 Value)
{
    Message->set_scendstatus(Value);
}


UFriendInfoObject* UFriendInfoObject::CreateFrom(UFriendInfoObject* Source, UObject* Outer)
{
    UFriendInfoObject* NewObj = NewObject<UFriendInfoObject>(Outer);
    NewObj->IsStandaloneObject = true;
    NewObj->Message = new PBMsg::FriendInfo();
    NewObj->Message->CopyFrom(*Source->GetProtobufMessage());
    return NewObj;
}

bool UFriendInfoObject::ExportTo(UFriendInfoObject* Dest) const
{
    if (!Dest) return false;
    auto DestPBMsgPtr = Dest->GetProtobufMessage();
    if (!DestPBMsgPtr) return false;
    if (!Message) return false;
    DestPBMsgPtr->CopyFrom(*Message);
    return true;
}

void UFriendInfoObject::BeginDestroy()
{
    if (Message && IsStandaloneObject)
    {
        delete Message;
    }
    Super::BeginDestroy();
}
