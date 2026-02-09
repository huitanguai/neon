// 自动生成，请勿修改！
#include "FriendApplyInfoObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UFriendApplyInfoObject::UFriendApplyInfoObject()
    : Message(nullptr)
{
}

void UFriendApplyInfoObject::SetProtobufMessage(PBMsg::FriendApplyInfo* Msg)
{
    Message = Msg;
}

// 获取ApplyRoleInfo字段的可修改对象
UAccountRoleInfoObject* UFriendApplyInfoObject::MutableApplyRoleInfo()
{
    // 获取底层protobuf消息的可修改指针
    auto Msg = Message->mutable_applyroleinfo();

    // 创建UE包装对象
    auto Obj = NewObject<UAccountRoleInfoObject>(this);

    // 设置包装对象的底层protobuf消息
    Obj->SetProtobufMessage(Msg);

    return Obj;
}

// 获取Level字段的值
int32 UFriendApplyInfoObject::GetLevel() const
{
    return Message->level();
}

// 设置Level字段的值
void UFriendApplyInfoObject::SetLevel(int32 Value)
{
    Message->set_level(Value);
}

// 获取AvatarUri字段的值
FString UFriendApplyInfoObject::GetAvatarUri() const
{
    return UTF8_TO_TCHAR(Message->avataruri().c_str());
}

// 设置AvatarUri字段的值
void UFriendApplyInfoObject::SetAvatarUri(const FString& Value)
{
    Message->set_avataruri(std::string(TCHAR_TO_UTF8(*Value)));
}

// 获取Sex字段的值
int32 UFriendApplyInfoObject::GetSex() const
{
    return Message->sex();
}

// 设置Sex字段的值
void UFriendApplyInfoObject::SetSex(int32 Value)
{
    Message->set_sex(Value);
}


UFriendApplyInfoObject* UFriendApplyInfoObject::CreateFrom(UFriendApplyInfoObject* Source, UObject* Outer)
{
    UFriendApplyInfoObject* NewObj = NewObject<UFriendApplyInfoObject>(Outer);
    NewObj->IsStandaloneObject = true;
    NewObj->Message = new PBMsg::FriendApplyInfo();
    NewObj->Message->CopyFrom(*Source->GetProtobufMessage());
    return NewObj;
}

bool UFriendApplyInfoObject::ExportTo(UFriendApplyInfoObject* Dest) const
{
    if (!Dest) return false;
    auto DestPBMsgPtr = Dest->GetProtobufMessage();
    if (!DestPBMsgPtr) return false;
    if (!Message) return false;
    DestPBMsgPtr->CopyFrom(*Message);
    return true;
}

void UFriendApplyInfoObject::BeginDestroy()
{
    if (Message && IsStandaloneObject)
    {
        delete Message;
    }
    Super::BeginDestroy();
}
