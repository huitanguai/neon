// 自动生成，请勿修改！
#include "CSRoleBattleRecordNtfObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSRoleBattleRecordNtfObject::UCSRoleBattleRecordNtfObject()
{
}

void UCSRoleBattleRecordNtfObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSRoleBattleRecordNtfObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSRoleBattleRecordNtfObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// Record start

UBattleRecordInfoObject* UCSRoleBattleRecordNtfObject::MutableRecord()
{
    auto Msg = ProtobufMessage.mutable_record();
    auto RawObj = ObjectCache->GetOrCreate(Msg, UBattleRecordInfoObject::StaticClass());
    auto Obj = Cast<UBattleRecordInfoObject>(RawObj);
    Obj->SetProtobufMessage(Msg);
    return Obj;
}
// Record end

