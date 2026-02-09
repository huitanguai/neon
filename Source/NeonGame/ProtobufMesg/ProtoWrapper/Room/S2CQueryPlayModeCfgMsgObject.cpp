// 自动生成，请勿修改！
#include "S2CQueryPlayModeCfgMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CQueryPlayModeCfgMsgObject::US2CQueryPlayModeCfgMsgObject()
{
}

void US2CQueryPlayModeCfgMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CQueryPlayModeCfgMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CQueryPlayModeCfgMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 US2CQueryPlayModeCfgMsgObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void US2CQueryPlayModeCfgMsgObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// PlayModeCfgList start

int32 US2CQueryPlayModeCfgMsgObject::SizePlayModeCfgList()
{
    return ProtobufMessage.playmodecfglist().size();
}

bool US2CQueryPlayModeCfgMsgObject::EmptyPlayModeCfgList()
{
    return ProtobufMessage.playmodecfglist().empty();
}

UPlayModeCfgObject* US2CQueryPlayModeCfgMsgObject::AddPlayModeCfgList()
{
    auto Message = ProtobufMessage.mutable_playmodecfglist()->Add();
    auto RawObj = ObjectCache->GetOrCreate(Message, UPlayModeCfgObject::StaticClass());
    auto Obj = Cast<UPlayModeCfgObject>(RawObj);
    Obj->SetProtobufMessage(Message);
    return Obj;
}

void US2CQueryPlayModeCfgMsgObject::ClearPlayModeCfgList()
{
    for (auto& Iter : *ProtobufMessage.mutable_playmodecfglist())
    {
        ObjectCache->DeleteCache(&Iter);
    }
    ProtobufMessage.mutable_playmodecfglist()->Clear();
}

UPlayModeCfgObject* US2CQueryPlayModeCfgMsgObject::GetPlayModeCfgList(int32 Index)
{
    auto& Ref = ProtobufMessage.mutable_playmodecfglist()->at(Index);
    auto RawObj = ObjectCache->GetOrCreate(&Ref, UPlayModeCfgObject::StaticClass());
    auto Obj = Cast<UPlayModeCfgObject>(RawObj);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}
// PlayModeCfgList end

