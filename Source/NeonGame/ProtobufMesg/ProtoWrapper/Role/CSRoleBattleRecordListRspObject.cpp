// 自动生成，请勿修改！
#include "CSRoleBattleRecordListRspObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSRoleBattleRecordListRspObject::UCSRoleBattleRecordListRspObject()
{
}

void UCSRoleBattleRecordListRspObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSRoleBattleRecordListRspObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSRoleBattleRecordListRspObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 UCSRoleBattleRecordListRspObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void UCSRoleBattleRecordListRspObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// RecordList start

int32 UCSRoleBattleRecordListRspObject::SizeRecordList()
{
    return ProtobufMessage.recordlist().size();
}

bool UCSRoleBattleRecordListRspObject::EmptyRecordList()
{
    return ProtobufMessage.recordlist().empty();
}

UBattleRecordInfoObject* UCSRoleBattleRecordListRspObject::AddRecordList()
{
    auto Message = ProtobufMessage.mutable_recordlist()->Add();
    auto RawObj = ObjectCache->GetOrCreate(Message, UBattleRecordInfoObject::StaticClass());
    auto Obj = Cast<UBattleRecordInfoObject>(RawObj);
    Obj->SetProtobufMessage(Message);
    return Obj;
}

void UCSRoleBattleRecordListRspObject::ClearRecordList()
{
    for (auto& Iter : *ProtobufMessage.mutable_recordlist())
    {
        ObjectCache->DeleteCache(&Iter);
    }
    ProtobufMessage.mutable_recordlist()->Clear();
}

UBattleRecordInfoObject* UCSRoleBattleRecordListRspObject::GetRecordList(int32 Index)
{
    auto& Ref = ProtobufMessage.mutable_recordlist()->at(Index);
    auto RawObj = ObjectCache->GetOrCreate(&Ref, UBattleRecordInfoObject::StaticClass());
    auto Obj = Cast<UBattleRecordInfoObject>(RawObj);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}
// RecordList end

