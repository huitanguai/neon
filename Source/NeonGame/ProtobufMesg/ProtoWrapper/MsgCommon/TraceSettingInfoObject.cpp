// 自动生成，请勿修改！
#include "TraceSettingInfoObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UTraceSettingInfoObject::UTraceSettingInfoObject()
    : Message(nullptr)
{
}

void UTraceSettingInfoObject::SetProtobufMessage(PBMsg::TraceSettingInfo* Msg)
{
    Message = Msg;
}

// 获取key字段的值
int64 UTraceSettingInfoObject::Getkey() const
{
    return Message->key();
}

// 设置key字段的值
void UTraceSettingInfoObject::Setkey(int64 Value)
{
    Message->set_key(Value);
}


int32 UTraceSettingInfoObject::Sizevalues()
{
    return Message->values().size();
}

bool UTraceSettingInfoObject::Emptyvalues()
{
    return Message->values().empty();
}

void UTraceSettingInfoObject::Addvalues(int32 Value)
{
    Message->mutable_values()->Add(Value);
}

void UTraceSettingInfoObject::Clearvalues()
{
    Message->mutable_values()->Clear();
}

int32 UTraceSettingInfoObject::Getvalues(const int32 Index)
{
    return Message->values().at(Index);
}

UTraceSettingInfoObject* UTraceSettingInfoObject::CreateFrom(UTraceSettingInfoObject* Source, UObject* Outer)
{
    UTraceSettingInfoObject* NewObj = NewObject<UTraceSettingInfoObject>(Outer);
    NewObj->IsStandaloneObject = true;
    NewObj->Message = new PBMsg::TraceSettingInfo();
    NewObj->Message->CopyFrom(*Source->GetProtobufMessage());
    return NewObj;
}

bool UTraceSettingInfoObject::ExportTo(UTraceSettingInfoObject* Dest) const
{
    if (!Dest) return false;
    auto DestPBMsgPtr = Dest->GetProtobufMessage();
    if (!DestPBMsgPtr) return false;
    if (!Message) return false;
    DestPBMsgPtr->CopyFrom(*Message);
    return true;
}

void UTraceSettingInfoObject::BeginDestroy()
{
    if (Message && IsStandaloneObject)
    {
        delete Message;
    }
    Super::BeginDestroy();
}
