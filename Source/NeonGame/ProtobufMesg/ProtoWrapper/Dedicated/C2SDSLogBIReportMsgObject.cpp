// 自动生成，请勿修改！
#include "C2SDSLogBIReportMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UC2SDSLogBIReportMsgObject::UC2SDSLogBIReportMsgObject()
{
}

void UC2SDSLogBIReportMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UC2SDSLogBIReportMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UC2SDSLogBIReportMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// Logs start

int32 UC2SDSLogBIReportMsgObject::SizeLogs()
{
    return ProtobufMessage.logs().size();
}

bool UC2SDSLogBIReportMsgObject::EmptyLogs()
{
    return ProtobufMessage.logs().empty();
}

UBILogFlowObject* UC2SDSLogBIReportMsgObject::AddLogs()
{
    auto Message = ProtobufMessage.mutable_logs()->Add();
    auto RawObj = ObjectCache->GetOrCreate(Message, UBILogFlowObject::StaticClass());
    auto Obj = Cast<UBILogFlowObject>(RawObj);
    Obj->SetProtobufMessage(Message);
    return Obj;
}

void UC2SDSLogBIReportMsgObject::ClearLogs()
{
    for (auto& Iter : *ProtobufMessage.mutable_logs())
    {
        ObjectCache->DeleteCache(&Iter);
    }
    ProtobufMessage.mutable_logs()->Clear();
}

UBILogFlowObject* UC2SDSLogBIReportMsgObject::GetLogs(int32 Index)
{
    auto& Ref = ProtobufMessage.mutable_logs()->at(Index);
    auto RawObj = ObjectCache->GetOrCreate(&Ref, UBILogFlowObject::StaticClass());
    auto Obj = Cast<UBILogFlowObject>(RawObj);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}
// Logs end


// DSID start

int32 UC2SDSLogBIReportMsgObject::GetDSID() const
{
    return ProtobufMessage.dsid();
}

void UC2SDSLogBIReportMsgObject::SetDSID(int32 Value)
{
    ProtobufMessage.set_dsid(Value);
}
// DSID end


// PlayerID start

int64 UC2SDSLogBIReportMsgObject::GetPlayerID() const
{
    return ProtobufMessage.playerid();
}

void UC2SDSLogBIReportMsgObject::SetPlayerID(int64 Value)
{
    ProtobufMessage.set_playerid(Value);
}
// PlayerID end

