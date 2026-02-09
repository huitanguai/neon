// 自动生成，请勿修改！
#include "AccountRoleInfoObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UAccountRoleInfoObject::UAccountRoleInfoObject()
    : Message(nullptr)
{
}

void UAccountRoleInfoObject::SetProtobufMessage(PBMsg::AccountRoleInfo* Msg)
{
    Message = Msg;
}

// 获取PlayerUUID字段的值
int64 UAccountRoleInfoObject::GetPlayerUUID() const
{
    return Message->playeruuid();
}

// 设置PlayerUUID字段的值
void UAccountRoleInfoObject::SetPlayerUUID(int64 Value)
{
    Message->set_playeruuid(Value);
}

// 获取PlayerName字段的值
FString UAccountRoleInfoObject::GetPlayerName() const
{
    return UTF8_TO_TCHAR(Message->playername().c_str());
}

// 设置PlayerName字段的值
void UAccountRoleInfoObject::SetPlayerName(const FString& Value)
{
    Message->set_playername(std::string(TCHAR_TO_UTF8(*Value)));
}


UAccountRoleInfoObject* UAccountRoleInfoObject::CreateFrom(UAccountRoleInfoObject* Source, UObject* Outer)
{
    UAccountRoleInfoObject* NewObj = NewObject<UAccountRoleInfoObject>(Outer);
    NewObj->IsStandaloneObject = true;
    NewObj->Message = new PBMsg::AccountRoleInfo();
    NewObj->Message->CopyFrom(*Source->GetProtobufMessage());
    return NewObj;
}

bool UAccountRoleInfoObject::ExportTo(UAccountRoleInfoObject* Dest) const
{
    if (!Dest) return false;
    auto DestPBMsgPtr = Dest->GetProtobufMessage();
    if (!DestPBMsgPtr) return false;
    if (!Message) return false;
    DestPBMsgPtr->CopyFrom(*Message);
    return true;
}

void UAccountRoleInfoObject::BeginDestroy()
{
    if (Message && IsStandaloneObject)
    {
        delete Message;
    }
    Super::BeginDestroy();
}
