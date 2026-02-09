// 自动生成，请勿修改！
#include "SettleInfoObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

USettleInfoObject::USettleInfoObject()
    : Message(nullptr)
{
}

void USettleInfoObject::SetProtobufMessage(PBMsg::SettleInfo* Msg)
{
    Message = Msg;
}

// 获取PlayerUid字段的值
int64 USettleInfoObject::GetPlayerUid() const
{
    return Message->playeruid();
}

// 设置PlayerUid字段的值
void USettleInfoObject::SetPlayerUid(int64 Value)
{
    Message->set_playeruid(Value);
}


int32 USettleInfoObject::SizeRewardItemList()
{
    return Message->rewarditemlist().size();
}

bool USettleInfoObject::EmptyRewardItemList()
{
    return Message->rewarditemlist().empty();
}

URewardItemInfoObject* USettleInfoObject::AddRewardItemList()
{
    auto RawObj = Message->mutable_rewarditemlist()->Add();
    auto Obj = NewObject<URewardItemInfoObject>(this);
    Obj->SetProtobufMessage(RawObj);
    return Obj;
}

void USettleInfoObject::ClearRewardItemList()
{
    Message->mutable_rewarditemlist()->Clear();
}

URewardItemInfoObject* USettleInfoObject::GetRewardItemList(int32 Index)
{
    auto& Ref = Message->mutable_rewarditemlist()->at(Index);
    auto Obj = NewObject<URewardItemInfoObject>(this);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}
// 获取Result字段的值
int32 USettleInfoObject::GetResult() const
{
    return Message->result();
}

// 设置Result字段的值
void USettleInfoObject::SetResult(int32 Value)
{
    Message->set_result(Value);
}

// 获取StartTime字段的值
int64 USettleInfoObject::GetStartTime() const
{
    return Message->starttime();
}

// 设置StartTime字段的值
void USettleInfoObject::SetStartTime(int64 Value)
{
    Message->set_starttime(Value);
}

// 获取EndTime字段的值
int64 USettleInfoObject::GetEndTime() const
{
    return Message->endtime();
}

// 设置EndTime字段的值
void USettleInfoObject::SetEndTime(int64 Value)
{
    Message->set_endtime(Value);
}

// 获取Obtain字段的值
int32 USettleInfoObject::GetObtain() const
{
    return Message->obtain();
}

// 设置Obtain字段的值
void USettleInfoObject::SetObtain(int32 Value)
{
    Message->set_obtain(Value);
}

// 获取Benefit字段的值
int32 USettleInfoObject::GetBenefit() const
{
    return Message->benefit();
}

// 设置Benefit字段的值
void USettleInfoObject::SetBenefit(int32 Value)
{
    Message->set_benefit(Value);
}

// 获取Level字段的值
int32 USettleInfoObject::GetLevel() const
{
    return Message->level();
}

// 设置Level字段的值
void USettleInfoObject::SetLevel(int32 Value)
{
    Message->set_level(Value);
}


USettleInfoObject* USettleInfoObject::CreateFrom(USettleInfoObject* Source, UObject* Outer)
{
    USettleInfoObject* NewObj = NewObject<USettleInfoObject>(Outer);
    NewObj->IsStandaloneObject = true;
    NewObj->Message = new PBMsg::SettleInfo();
    NewObj->Message->CopyFrom(*Source->GetProtobufMessage());
    return NewObj;
}

bool USettleInfoObject::ExportTo(USettleInfoObject* Dest) const
{
    if (!Dest) return false;
    auto DestPBMsgPtr = Dest->GetProtobufMessage();
    if (!DestPBMsgPtr) return false;
    if (!Message) return false;
    DestPBMsgPtr->CopyFrom(*Message);
    return true;
}

void USettleInfoObject::BeginDestroy()
{
    if (Message && IsStandaloneObject)
    {
        delete Message;
    }
    Super::BeginDestroy();
}
