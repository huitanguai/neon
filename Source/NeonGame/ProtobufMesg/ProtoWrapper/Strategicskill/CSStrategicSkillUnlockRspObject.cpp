// 自动生成，请勿修改！
#include "CSStrategicSkillUnlockRspObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSStrategicSkillUnlockRspObject::UCSStrategicSkillUnlockRspObject()
{
}

void UCSStrategicSkillUnlockRspObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSStrategicSkillUnlockRspObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSStrategicSkillUnlockRspObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// error_code start

int32 UCSStrategicSkillUnlockRspObject::Geterror_code() const
{
    return ProtobufMessage.error_code();
}

void UCSStrategicSkillUnlockRspObject::Seterror_code(int32 Value)
{
    ProtobufMessage.set_error_code(Value);
}
// error_code end


// skill_list start

int32 UCSStrategicSkillUnlockRspObject::Sizeskill_list()
{
    return ProtobufMessage.skill_list().size();
}

bool UCSStrategicSkillUnlockRspObject::Emptyskill_list()
{
    return ProtobufMessage.skill_list().empty();
}

UStrategicSkillInfoObject* UCSStrategicSkillUnlockRspObject::Addskill_list()
{
    auto Message = ProtobufMessage.mutable_skill_list()->Add();
    auto RawObj = ObjectCache->GetOrCreate(Message, UStrategicSkillInfoObject::StaticClass());
    auto Obj = Cast<UStrategicSkillInfoObject>(RawObj);
    Obj->SetProtobufMessage(Message);
    return Obj;
}

void UCSStrategicSkillUnlockRspObject::Clearskill_list()
{
    for (auto& Iter : *ProtobufMessage.mutable_skill_list())
    {
        ObjectCache->DeleteCache(&Iter);
    }
    ProtobufMessage.mutable_skill_list()->Clear();
}

UStrategicSkillInfoObject* UCSStrategicSkillUnlockRspObject::Getskill_list(int32 Index)
{
    auto& Ref = ProtobufMessage.mutable_skill_list()->at(Index);
    auto RawObj = ObjectCache->GetOrCreate(&Ref, UStrategicSkillInfoObject::StaticClass());
    auto Obj = Cast<UStrategicSkillInfoObject>(RawObj);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}
// skill_list end

