// 自动生成，请勿修改！
#include "CSQueryTalentListRspObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSQueryTalentListRspObject::UCSQueryTalentListRspObject()
{
}

void UCSQueryTalentListRspObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSQueryTalentListRspObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSQueryTalentListRspObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 UCSQueryTalentListRspObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void UCSQueryTalentListRspObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// TalentInfoList start

int32 UCSQueryTalentListRspObject::SizeTalentInfoList()
{
    return ProtobufMessage.talentinfolist().size();
}

bool UCSQueryTalentListRspObject::EmptyTalentInfoList()
{
    return ProtobufMessage.talentinfolist().empty();
}

UTalentInfoObject* UCSQueryTalentListRspObject::AddTalentInfoList()
{
    auto Message = ProtobufMessage.mutable_talentinfolist()->Add();
    auto RawObj = ObjectCache->GetOrCreate(Message, UTalentInfoObject::StaticClass());
    auto Obj = Cast<UTalentInfoObject>(RawObj);
    Obj->SetProtobufMessage(Message);
    return Obj;
}

void UCSQueryTalentListRspObject::ClearTalentInfoList()
{
    for (auto& Iter : *ProtobufMessage.mutable_talentinfolist())
    {
        ObjectCache->DeleteCache(&Iter);
    }
    ProtobufMessage.mutable_talentinfolist()->Clear();
}

UTalentInfoObject* UCSQueryTalentListRspObject::GetTalentInfoList(int32 Index)
{
    auto& Ref = ProtobufMessage.mutable_talentinfolist()->at(Index);
    auto RawObj = ObjectCache->GetOrCreate(&Ref, UTalentInfoObject::StaticClass());
    auto Obj = Cast<UTalentInfoObject>(RawObj);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}
// TalentInfoList end

