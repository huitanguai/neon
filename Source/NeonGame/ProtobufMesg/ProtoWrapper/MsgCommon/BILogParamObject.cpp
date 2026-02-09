// 自动生成，请勿修改！
#include "BILogParamObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UBILogParamObject::UBILogParamObject()
    : Message(nullptr)
{
}

void UBILogParamObject::SetProtobufMessage(PBMsg::BILogParam* Msg)
{
    Message = Msg;
}

// 获取Key字段的值
FString UBILogParamObject::GetKey() const
{
    return UTF8_TO_TCHAR(Message->key().c_str());
}

// 设置Key字段的值
void UBILogParamObject::SetKey(const FString& Value)
{
    Message->set_key(std::string(TCHAR_TO_UTF8(*Value)));
}

// 获取Value字段的值
FString UBILogParamObject::GetValue() const
{
    return UTF8_TO_TCHAR(Message->value().c_str());
}

// 设置Value字段的值
void UBILogParamObject::SetValue(const FString& Value)
{
    Message->set_value(std::string(TCHAR_TO_UTF8(*Value)));
}

// 获取ValueType字段的值
int32 UBILogParamObject::GetValueType() const
{
    return Message->valuetype();
}

// 设置ValueType字段的值
void UBILogParamObject::SetValueType(int32 Value)
{
    Message->set_valuetype(Value);
}


UBILogParamObject* UBILogParamObject::CreateFrom(UBILogParamObject* Source, UObject* Outer)
{
    UBILogParamObject* NewObj = NewObject<UBILogParamObject>(Outer);
    NewObj->IsStandaloneObject = true;
    NewObj->Message = new PBMsg::BILogParam();
    NewObj->Message->CopyFrom(*Source->GetProtobufMessage());
    return NewObj;
}

bool UBILogParamObject::ExportTo(UBILogParamObject* Dest) const
{
    if (!Dest) return false;
    auto DestPBMsgPtr = Dest->GetProtobufMessage();
    if (!DestPBMsgPtr) return false;
    if (!Message) return false;
    DestPBMsgPtr->CopyFrom(*Message);
    return true;
}

void UBILogParamObject::BeginDestroy()
{
    if (Message && IsStandaloneObject)
    {
        delete Message;
    }
    Super::BeginDestroy();
}
