// 自动生成，请勿修改！
#include "CSUpgradeTalentRspObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSUpgradeTalentRspObject::UCSUpgradeTalentRspObject()
{
}

void UCSUpgradeTalentRspObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSUpgradeTalentRspObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSUpgradeTalentRspObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 UCSUpgradeTalentRspObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void UCSUpgradeTalentRspObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// TalentInfoList start

int32 UCSUpgradeTalentRspObject::SizeTalentInfoList()
{
    return ProtobufMessage.talentinfolist().size();
}

bool UCSUpgradeTalentRspObject::EmptyTalentInfoList()
{
    return ProtobufMessage.talentinfolist().empty();
}

UTalentInfoObject* UCSUpgradeTalentRspObject::AddTalentInfoList()
{
    auto Message = ProtobufMessage.mutable_talentinfolist()->Add();
    auto RawObj = ObjectCache->GetOrCreate(Message, UTalentInfoObject::StaticClass());
    auto Obj = Cast<UTalentInfoObject>(RawObj);
    Obj->SetProtobufMessage(Message);
    return Obj;
}

void UCSUpgradeTalentRspObject::ClearTalentInfoList()
{
    for (auto& Iter : *ProtobufMessage.mutable_talentinfolist())
    {
        ObjectCache->DeleteCache(&Iter);
    }
    ProtobufMessage.mutable_talentinfolist()->Clear();
}

UTalentInfoObject* UCSUpgradeTalentRspObject::GetTalentInfoList(int32 Index)
{
    auto& Ref = ProtobufMessage.mutable_talentinfolist()->at(Index);
    auto RawObj = ObjectCache->GetOrCreate(&Ref, UTalentInfoObject::StaticClass());
    auto Obj = Cast<UTalentInfoObject>(RawObj);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}
// TalentInfoList end

