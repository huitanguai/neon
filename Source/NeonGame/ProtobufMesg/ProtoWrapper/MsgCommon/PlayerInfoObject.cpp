// 自动生成，请勿修改！
#include "PlayerInfoObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UPlayerInfoObject::UPlayerInfoObject()
    : Message(nullptr)
{
}

void UPlayerInfoObject::SetProtobufMessage(PBMsg::PlayerInfo* Msg)
{
    Message = Msg;
}

// 获取PlayerUid字段的值
int64 UPlayerInfoObject::GetPlayerUid() const
{
    return Message->playeruid();
}

// 设置PlayerUid字段的值
void UPlayerInfoObject::SetPlayerUid(int64 Value)
{
    Message->set_playeruid(Value);
}

// 获取PlayerName字段的值
FString UPlayerInfoObject::GetPlayerName() const
{
    return UTF8_TO_TCHAR(Message->playername().c_str());
}

// 设置PlayerName字段的值
void UPlayerInfoObject::SetPlayerName(const FString& Value)
{
    Message->set_playername(std::string(TCHAR_TO_UTF8(*Value)));
}


UPlayerInfoObject* UPlayerInfoObject::CreateFrom(UPlayerInfoObject* Source, UObject* Outer)
{
    UPlayerInfoObject* NewObj = NewObject<UPlayerInfoObject>(Outer);
    NewObj->IsStandaloneObject = true;
    NewObj->Message = new PBMsg::PlayerInfo();
    NewObj->Message->CopyFrom(*Source->GetProtobufMessage());
    return NewObj;
}

bool UPlayerInfoObject::ExportTo(UPlayerInfoObject* Dest) const
{
    if (!Dest) return false;
    auto DestPBMsgPtr = Dest->GetProtobufMessage();
    if (!DestPBMsgPtr) return false;
    if (!Message) return false;
    DestPBMsgPtr->CopyFrom(*Message);
    return true;
}

void UPlayerInfoObject::BeginDestroy()
{
    if (Message && IsStandaloneObject)
    {
        delete Message;
    }
    Super::BeginDestroy();
}
