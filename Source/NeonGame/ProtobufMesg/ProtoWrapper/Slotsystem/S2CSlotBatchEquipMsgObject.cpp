// 自动生成，请勿修改！
#include "S2CSlotBatchEquipMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CSlotBatchEquipMsgObject::US2CSlotBatchEquipMsgObject()
{
}

void US2CSlotBatchEquipMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CSlotBatchEquipMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CSlotBatchEquipMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 US2CSlotBatchEquipMsgObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void US2CSlotBatchEquipMsgObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// SuccessList start

int32 US2CSlotBatchEquipMsgObject::SizeSuccessList()
{
    return ProtobufMessage.successlist().size();
}

bool US2CSlotBatchEquipMsgObject::EmptySuccessList()
{
    return ProtobufMessage.successlist().empty();
}

USlotItemInfoObject* US2CSlotBatchEquipMsgObject::AddSuccessList()
{
    auto Message = ProtobufMessage.mutable_successlist()->Add();
    auto RawObj = ObjectCache->GetOrCreate(Message, USlotItemInfoObject::StaticClass());
    auto Obj = Cast<USlotItemInfoObject>(RawObj);
    Obj->SetProtobufMessage(Message);
    return Obj;
}

void US2CSlotBatchEquipMsgObject::ClearSuccessList()
{
    for (auto& Iter : *ProtobufMessage.mutable_successlist())
    {
        ObjectCache->DeleteCache(&Iter);
    }
    ProtobufMessage.mutable_successlist()->Clear();
}

USlotItemInfoObject* US2CSlotBatchEquipMsgObject::GetSuccessList(int32 Index)
{
    auto& Ref = ProtobufMessage.mutable_successlist()->at(Index);
    auto RawObj = ObjectCache->GetOrCreate(&Ref, USlotItemInfoObject::StaticClass());
    auto Obj = Cast<USlotItemInfoObject>(RawObj);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}
// SuccessList end


// FailureList start

int32 US2CSlotBatchEquipMsgObject::SizeFailureList()
{
    return ProtobufMessage.failurelist().size();
}

bool US2CSlotBatchEquipMsgObject::EmptyFailureList()
{
    return ProtobufMessage.failurelist().empty();
}

USlotItemInfoObject* US2CSlotBatchEquipMsgObject::AddFailureList()
{
    auto Message = ProtobufMessage.mutable_failurelist()->Add();
    auto RawObj = ObjectCache->GetOrCreate(Message, USlotItemInfoObject::StaticClass());
    auto Obj = Cast<USlotItemInfoObject>(RawObj);
    Obj->SetProtobufMessage(Message);
    return Obj;
}

void US2CSlotBatchEquipMsgObject::ClearFailureList()
{
    for (auto& Iter : *ProtobufMessage.mutable_failurelist())
    {
        ObjectCache->DeleteCache(&Iter);
    }
    ProtobufMessage.mutable_failurelist()->Clear();
}

USlotItemInfoObject* US2CSlotBatchEquipMsgObject::GetFailureList(int32 Index)
{
    auto& Ref = ProtobufMessage.mutable_failurelist()->at(Index);
    auto RawObj = ObjectCache->GetOrCreate(&Ref, USlotItemInfoObject::StaticClass());
    auto Obj = Cast<USlotItemInfoObject>(RawObj);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}
// FailureList end

