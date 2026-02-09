// 自动生成，请勿修改！
#include "PlayModeCfgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UPlayModeCfgObject::UPlayModeCfgObject()
    : Message(nullptr)
{
}

void UPlayModeCfgObject::SetProtobufMessage(PBMsg::PlayModeCfg* Msg)
{
    Message = Msg;
}

// 获取ModeID字段的值
int32 UPlayModeCfgObject::GetModeID() const
{
    return Message->modeid();
}

// 设置ModeID字段的值
void UPlayModeCfgObject::SetModeID(int32 Value)
{
    Message->set_modeid(Value);
}


int32 UPlayModeCfgObject::SizeRelatedMapId()
{
    return Message->relatedmapid().size();
}

bool UPlayModeCfgObject::EmptyRelatedMapId()
{
    return Message->relatedmapid().empty();
}

void UPlayModeCfgObject::AddRelatedMapId(int32 Value)
{
    Message->mutable_relatedmapid()->Add(Value);
}

void UPlayModeCfgObject::ClearRelatedMapId()
{
    Message->mutable_relatedmapid()->Clear();
}

int32 UPlayModeCfgObject::GetRelatedMapId(const int32 Index)
{
    return Message->relatedmapid().at(Index);
}
// 获取SelectMode字段的值
int32 UPlayModeCfgObject::GetSelectMode() const
{
    return Message->selectmode();
}

// 设置SelectMode字段的值
void UPlayModeCfgObject::SetSelectMode(int32 Value)
{
    Message->set_selectmode(Value);
}

// 获取IsShow字段的值
int32 UPlayModeCfgObject::GetIsShow() const
{
    return Message->isshow();
}

// 设置IsShow字段的值
void UPlayModeCfgObject::SetIsShow(int32 Value)
{
    Message->set_isshow(Value);
}


UPlayModeCfgObject* UPlayModeCfgObject::CreateFrom(UPlayModeCfgObject* Source, UObject* Outer)
{
    UPlayModeCfgObject* NewObj = NewObject<UPlayModeCfgObject>(Outer);
    NewObj->IsStandaloneObject = true;
    NewObj->Message = new PBMsg::PlayModeCfg();
    NewObj->Message->CopyFrom(*Source->GetProtobufMessage());
    return NewObj;
}

bool UPlayModeCfgObject::ExportTo(UPlayModeCfgObject* Dest) const
{
    if (!Dest) return false;
    auto DestPBMsgPtr = Dest->GetProtobufMessage();
    if (!DestPBMsgPtr) return false;
    if (!Message) return false;
    DestPBMsgPtr->CopyFrom(*Message);
    return true;
}

void UPlayModeCfgObject::BeginDestroy()
{
    if (Message && IsStandaloneObject)
    {
        delete Message;
    }
    Super::BeginDestroy();
}
