// 自动生成，请勿修改！
#include "CSStrategicSkillListNtfObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSStrategicSkillListNtfObject::UCSStrategicSkillListNtfObject()
{
}

void UCSStrategicSkillListNtfObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSStrategicSkillListNtfObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSStrategicSkillListNtfObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// skill_list start

int32 UCSStrategicSkillListNtfObject::Sizeskill_list()
{
    return ProtobufMessage.skill_list().size();
}

bool UCSStrategicSkillListNtfObject::Emptyskill_list()
{
    return ProtobufMessage.skill_list().empty();
}

UStrategicSkillInfoObject* UCSStrategicSkillListNtfObject::Addskill_list()
{
    auto Message = ProtobufMessage.mutable_skill_list()->Add();
    auto RawObj = ObjectCache->GetOrCreate(Message, UStrategicSkillInfoObject::StaticClass());
    auto Obj = Cast<UStrategicSkillInfoObject>(RawObj);
    Obj->SetProtobufMessage(Message);
    return Obj;
}

void UCSStrategicSkillListNtfObject::Clearskill_list()
{
    for (auto& Iter : *ProtobufMessage.mutable_skill_list())
    {
        ObjectCache->DeleteCache(&Iter);
    }
    ProtobufMessage.mutable_skill_list()->Clear();
}

UStrategicSkillInfoObject* UCSStrategicSkillListNtfObject::Getskill_list(int32 Index)
{
    auto& Ref = ProtobufMessage.mutable_skill_list()->at(Index);
    auto RawObj = ObjectCache->GetOrCreate(&Ref, UStrategicSkillInfoObject::StaticClass());
    auto Obj = Cast<UStrategicSkillInfoObject>(RawObj);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}
// skill_list end

