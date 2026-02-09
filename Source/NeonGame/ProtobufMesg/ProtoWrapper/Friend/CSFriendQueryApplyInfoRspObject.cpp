// 自动生成，请勿修改！
#include "CSFriendQueryApplyInfoRspObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSFriendQueryApplyInfoRspObject::UCSFriendQueryApplyInfoRspObject()
{
}

void UCSFriendQueryApplyInfoRspObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSFriendQueryApplyInfoRspObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSFriendQueryApplyInfoRspObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 UCSFriendQueryApplyInfoRspObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void UCSFriendQueryApplyInfoRspObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// ApplyInfoList start

int32 UCSFriendQueryApplyInfoRspObject::SizeApplyInfoList()
{
    return ProtobufMessage.applyinfolist().size();
}

bool UCSFriendQueryApplyInfoRspObject::EmptyApplyInfoList()
{
    return ProtobufMessage.applyinfolist().empty();
}

UFriendApplyInfoObject* UCSFriendQueryApplyInfoRspObject::AddApplyInfoList()
{
    auto Message = ProtobufMessage.mutable_applyinfolist()->Add();
    auto RawObj = ObjectCache->GetOrCreate(Message, UFriendApplyInfoObject::StaticClass());
    auto Obj = Cast<UFriendApplyInfoObject>(RawObj);
    Obj->SetProtobufMessage(Message);
    return Obj;
}

void UCSFriendQueryApplyInfoRspObject::ClearApplyInfoList()
{
    for (auto& Iter : *ProtobufMessage.mutable_applyinfolist())
    {
        ObjectCache->DeleteCache(&Iter);
    }
    ProtobufMessage.mutable_applyinfolist()->Clear();
}

UFriendApplyInfoObject* UCSFriendQueryApplyInfoRspObject::GetApplyInfoList(int32 Index)
{
    auto& Ref = ProtobufMessage.mutable_applyinfolist()->at(Index);
    auto RawObj = ObjectCache->GetOrCreate(&Ref, UFriendApplyInfoObject::StaticClass());
    auto Obj = Cast<UFriendApplyInfoObject>(RawObj);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}
// ApplyInfoList end

