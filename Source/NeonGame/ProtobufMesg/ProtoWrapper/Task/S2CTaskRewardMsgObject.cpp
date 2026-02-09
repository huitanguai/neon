// 自动生成，请勿修改！
#include "S2CTaskRewardMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CTaskRewardMsgObject::US2CTaskRewardMsgObject()
{
}

void US2CTaskRewardMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CTaskRewardMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CTaskRewardMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 US2CTaskRewardMsgObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void US2CTaskRewardMsgObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// Task start

UTaskInfoObject* US2CTaskRewardMsgObject::MutableTask()
{
    auto Msg = ProtobufMessage.mutable_task();
    auto RawObj = ObjectCache->GetOrCreate(Msg, UTaskInfoObject::StaticClass());
    auto Obj = Cast<UTaskInfoObject>(RawObj);
    Obj->SetProtobufMessage(Msg);
    return Obj;
}
// Task end


// RewardItemList start

int32 US2CTaskRewardMsgObject::SizeRewardItemList()
{
    return ProtobufMessage.rewarditemlist().size();
}

bool US2CTaskRewardMsgObject::EmptyRewardItemList()
{
    return ProtobufMessage.rewarditemlist().empty();
}

URewardItemInfoObject* US2CTaskRewardMsgObject::AddRewardItemList()
{
    auto Message = ProtobufMessage.mutable_rewarditemlist()->Add();
    auto RawObj = ObjectCache->GetOrCreate(Message, URewardItemInfoObject::StaticClass());
    auto Obj = Cast<URewardItemInfoObject>(RawObj);
    Obj->SetProtobufMessage(Message);
    return Obj;
}

void US2CTaskRewardMsgObject::ClearRewardItemList()
{
    for (auto& Iter : *ProtobufMessage.mutable_rewarditemlist())
    {
        ObjectCache->DeleteCache(&Iter);
    }
    ProtobufMessage.mutable_rewarditemlist()->Clear();
}

URewardItemInfoObject* US2CTaskRewardMsgObject::GetRewardItemList(int32 Index)
{
    auto& Ref = ProtobufMessage.mutable_rewarditemlist()->at(Index);
    auto RawObj = ObjectCache->GetOrCreate(&Ref, URewardItemInfoObject::StaticClass());
    auto Obj = Cast<URewardItemInfoObject>(RawObj);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}
// RewardItemList end

