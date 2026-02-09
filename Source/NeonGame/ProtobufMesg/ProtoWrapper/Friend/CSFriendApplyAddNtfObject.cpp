// 自动生成，请勿修改！
#include "CSFriendApplyAddNtfObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSFriendApplyAddNtfObject::UCSFriendApplyAddNtfObject()
{
}

void UCSFriendApplyAddNtfObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSFriendApplyAddNtfObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSFriendApplyAddNtfObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 UCSFriendApplyAddNtfObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void UCSFriendApplyAddNtfObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// ApplyInfo start

UFriendApplyInfoObject* UCSFriendApplyAddNtfObject::MutableApplyInfo()
{
    auto Msg = ProtobufMessage.mutable_applyinfo();
    auto RawObj = ObjectCache->GetOrCreate(Msg, UFriendApplyInfoObject::StaticClass());
    auto Obj = Cast<UFriendApplyInfoObject>(RawObj);
    Obj->SetProtobufMessage(Msg);
    return Obj;
}
// ApplyInfo end

