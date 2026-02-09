// 自动生成，请勿修改！
#include "BattleRecordInfoObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UBattleRecordInfoObject::UBattleRecordInfoObject()
    : Message(nullptr)
{
}

void UBattleRecordInfoObject::SetProtobufMessage(PBMsg::BattleRecordInfo* Msg)
{
    Message = Msg;
}

// 获取start_time字段的值
int64 UBattleRecordInfoObject::Getstart_time() const
{
    return Message->start_time();
}

// 设置start_time字段的值
void UBattleRecordInfoObject::Setstart_time(int64 Value)
{
    Message->set_start_time(Value);
}

// 获取end_time字段的值
int64 UBattleRecordInfoObject::Getend_time() const
{
    return Message->end_time();
}

// 设置end_time字段的值
void UBattleRecordInfoObject::Setend_time(int64 Value)
{
    Message->set_end_time(Value);
}

// 获取result字段的值
int32 UBattleRecordInfoObject::Getresult() const
{
    return Message->result();
}

// 设置result字段的值
void UBattleRecordInfoObject::Setresult(int32 Value)
{
    Message->set_result(Value);
}

// 获取character_id字段的值
int32 UBattleRecordInfoObject::Getcharacter_id() const
{
    return Message->character_id();
}

// 设置character_id字段的值
void UBattleRecordInfoObject::Setcharacter_id(int32 Value)
{
    Message->set_character_id(Value);
}

// 获取map_id字段的值
int32 UBattleRecordInfoObject::Getmap_id() const
{
    return Message->map_id();
}

// 设置map_id字段的值
void UBattleRecordInfoObject::Setmap_id(int32 Value)
{
    Message->set_map_id(Value);
}

// 获取difficulty字段的值
int32 UBattleRecordInfoObject::Getdifficulty() const
{
    return Message->difficulty();
}

// 设置difficulty字段的值
void UBattleRecordInfoObject::Setdifficulty(int32 Value)
{
    Message->set_difficulty(Value);
}

// 获取obtain字段的值
int32 UBattleRecordInfoObject::Getobtain() const
{
    return Message->obtain();
}

// 设置obtain字段的值
void UBattleRecordInfoObject::Setobtain(int32 Value)
{
    Message->set_obtain(Value);
}

// 获取benefit字段的值
int32 UBattleRecordInfoObject::Getbenefit() const
{
    return Message->benefit();
}

// 设置benefit字段的值
void UBattleRecordInfoObject::Setbenefit(int32 Value)
{
    Message->set_benefit(Value);
}

// 获取level字段的值
int32 UBattleRecordInfoObject::Getlevel() const
{
    return Message->level();
}

// 设置level字段的值
void UBattleRecordInfoObject::Setlevel(int32 Value)
{
    Message->set_level(Value);
}


UBattleRecordInfoObject* UBattleRecordInfoObject::CreateFrom(UBattleRecordInfoObject* Source, UObject* Outer)
{
    UBattleRecordInfoObject* NewObj = NewObject<UBattleRecordInfoObject>(Outer);
    NewObj->IsStandaloneObject = true;
    NewObj->Message = new PBMsg::BattleRecordInfo();
    NewObj->Message->CopyFrom(*Source->GetProtobufMessage());
    return NewObj;
}

bool UBattleRecordInfoObject::ExportTo(UBattleRecordInfoObject* Dest) const
{
    if (!Dest) return false;
    auto DestPBMsgPtr = Dest->GetProtobufMessage();
    if (!DestPBMsgPtr) return false;
    if (!Message) return false;
    DestPBMsgPtr->CopyFrom(*Message);
    return true;
}

void UBattleRecordInfoObject::BeginDestroy()
{
    if (Message && IsStandaloneObject)
    {
        delete Message;
    }
    Super::BeginDestroy();
}
