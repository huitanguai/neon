// 自动生成，请勿修改！
#include "C2SDSNtySettlementMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UC2SDSNtySettlementMsgObject::UC2SDSNtySettlementMsgObject()
{
}

void UC2SDSNtySettlementMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UC2SDSNtySettlementMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UC2SDSNtySettlementMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// DSID start

int32 UC2SDSNtySettlementMsgObject::GetDSID() const
{
    return ProtobufMessage.dsid();
}

void UC2SDSNtySettlementMsgObject::SetDSID(int32 Value)
{
    ProtobufMessage.set_dsid(Value);
}
// DSID end


// SettleInfoList start

int32 UC2SDSNtySettlementMsgObject::SizeSettleInfoList()
{
    return ProtobufMessage.settleinfolist().size();
}

bool UC2SDSNtySettlementMsgObject::EmptySettleInfoList()
{
    return ProtobufMessage.settleinfolist().empty();
}

USettleInfoObject* UC2SDSNtySettlementMsgObject::AddSettleInfoList()
{
    auto Message = ProtobufMessage.mutable_settleinfolist()->Add();
    auto RawObj = ObjectCache->GetOrCreate(Message, USettleInfoObject::StaticClass());
    auto Obj = Cast<USettleInfoObject>(RawObj);
    Obj->SetProtobufMessage(Message);
    return Obj;
}

void UC2SDSNtySettlementMsgObject::ClearSettleInfoList()
{
    for (auto& Iter : *ProtobufMessage.mutable_settleinfolist())
    {
        ObjectCache->DeleteCache(&Iter);
    }
    ProtobufMessage.mutable_settleinfolist()->Clear();
}

USettleInfoObject* UC2SDSNtySettlementMsgObject::GetSettleInfoList(int32 Index)
{
    auto& Ref = ProtobufMessage.mutable_settleinfolist()->at(Index);
    auto RawObj = ObjectCache->GetOrCreate(&Ref, USettleInfoObject::StaticClass());
    auto Obj = Cast<USettleInfoObject>(RawObj);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}
// SettleInfoList end


// map_id start

int32 UC2SDSNtySettlementMsgObject::Getmap_id() const
{
    return ProtobufMessage.map_id();
}

void UC2SDSNtySettlementMsgObject::Setmap_id(int32 Value)
{
    ProtobufMessage.set_map_id(Value);
}
// map_id end

