// 自动生成，请勿修改！
#include "S2CReqDSListMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CReqDSListMsgObject::US2CReqDSListMsgObject()
{
}

void US2CReqDSListMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CReqDSListMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CReqDSListMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 US2CReqDSListMsgObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void US2CReqDSListMsgObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// DSInfoList start

int32 US2CReqDSListMsgObject::SizeDSInfoList()
{
    return ProtobufMessage.dsinfolist().size();
}

bool US2CReqDSListMsgObject::EmptyDSInfoList()
{
    return ProtobufMessage.dsinfolist().empty();
}

UDSInfoObject* US2CReqDSListMsgObject::AddDSInfoList()
{
    auto Message = ProtobufMessage.mutable_dsinfolist()->Add();
    auto RawObj = ObjectCache->GetOrCreate(Message, UDSInfoObject::StaticClass());
    auto Obj = Cast<UDSInfoObject>(RawObj);
    Obj->SetProtobufMessage(Message);
    return Obj;
}

void US2CReqDSListMsgObject::ClearDSInfoList()
{
    for (auto& Iter : *ProtobufMessage.mutable_dsinfolist())
    {
        ObjectCache->DeleteCache(&Iter);
    }
    ProtobufMessage.mutable_dsinfolist()->Clear();
}

UDSInfoObject* US2CReqDSListMsgObject::GetDSInfoList(int32 Index)
{
    auto& Ref = ProtobufMessage.mutable_dsinfolist()->at(Index);
    auto RawObj = ObjectCache->GetOrCreate(&Ref, UDSInfoObject::StaticClass());
    auto Obj = Cast<UDSInfoObject>(RawObj);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}
// DSInfoList end

