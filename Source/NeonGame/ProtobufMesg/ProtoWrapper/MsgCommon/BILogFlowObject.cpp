// 自动生成，请勿修改！
#include "BILogFlowObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UBILogFlowObject::UBILogFlowObject()
    : Message(nullptr)
{
}

void UBILogFlowObject::SetProtobufMessage(PBMsg::BILogFlow* Msg)
{
    Message = Msg;
}

// 获取LogFlowName字段的值
FString UBILogFlowObject::GetLogFlowName() const
{
    return UTF8_TO_TCHAR(Message->logflowname().c_str());
}

// 设置LogFlowName字段的值
void UBILogFlowObject::SetLogFlowName(const FString& Value)
{
    Message->set_logflowname(std::string(TCHAR_TO_UTF8(*Value)));
}


int32 UBILogFlowObject::SizeParams()
{
    return Message->params().size();
}

bool UBILogFlowObject::EmptyParams()
{
    return Message->params().empty();
}

UBILogParamObject* UBILogFlowObject::AddParams()
{
    auto RawObj = Message->mutable_params()->Add();
    auto Obj = NewObject<UBILogParamObject>(this);
    Obj->SetProtobufMessage(RawObj);
    return Obj;
}

void UBILogFlowObject::ClearParams()
{
    Message->mutable_params()->Clear();
}

UBILogParamObject* UBILogFlowObject::GetParams(int32 Index)
{
    auto& Ref = Message->mutable_params()->at(Index);
    auto Obj = NewObject<UBILogParamObject>(this);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}

UBILogFlowObject* UBILogFlowObject::CreateFrom(UBILogFlowObject* Source, UObject* Outer)
{
    UBILogFlowObject* NewObj = NewObject<UBILogFlowObject>(Outer);
    NewObj->IsStandaloneObject = true;
    NewObj->Message = new PBMsg::BILogFlow();
    NewObj->Message->CopyFrom(*Source->GetProtobufMessage());
    return NewObj;
}

bool UBILogFlowObject::ExportTo(UBILogFlowObject* Dest) const
{
    if (!Dest) return false;
    auto DestPBMsgPtr = Dest->GetProtobufMessage();
    if (!DestPBMsgPtr) return false;
    if (!Message) return false;
    DestPBMsgPtr->CopyFrom(*Message);
    return true;
}

void UBILogFlowObject::BeginDestroy()
{
    if (Message && IsStandaloneObject)
    {
        delete Message;
    }
    Super::BeginDestroy();
}
