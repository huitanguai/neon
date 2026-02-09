// 自动生成，请勿修改！
#include "CSTaskRewardRspObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSTaskRewardRspObject::UCSTaskRewardRspObject()
{
}

void UCSTaskRewardRspObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSTaskRewardRspObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSTaskRewardRspObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 UCSTaskRewardRspObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void UCSTaskRewardRspObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// task start

UTaskGroupInfoObject* UCSTaskRewardRspObject::Mutabletask()
{
    auto Msg = ProtobufMessage.mutable_task();
    auto RawObj = ObjectCache->GetOrCreate(Msg, UTaskGroupInfoObject::StaticClass());
    auto Obj = Cast<UTaskGroupInfoObject>(RawObj);
    Obj->SetProtobufMessage(Msg);
    return Obj;
}
// task end


// reward_list start

int32 UCSTaskRewardRspObject::Sizereward_list()
{
    return ProtobufMessage.reward_list().size();
}

bool UCSTaskRewardRspObject::Emptyreward_list()
{
    return ProtobufMessage.reward_list().empty();
}

URewardItemInfoObject* UCSTaskRewardRspObject::Addreward_list()
{
    auto Message = ProtobufMessage.mutable_reward_list()->Add();
    auto RawObj = ObjectCache->GetOrCreate(Message, URewardItemInfoObject::StaticClass());
    auto Obj = Cast<URewardItemInfoObject>(RawObj);
    Obj->SetProtobufMessage(Message);
    return Obj;
}

void UCSTaskRewardRspObject::Clearreward_list()
{
    for (auto& Iter : *ProtobufMessage.mutable_reward_list())
    {
        ObjectCache->DeleteCache(&Iter);
    }
    ProtobufMessage.mutable_reward_list()->Clear();
}

URewardItemInfoObject* UCSTaskRewardRspObject::Getreward_list(int32 Index)
{
    auto& Ref = ProtobufMessage.mutable_reward_list()->at(Index);
    auto RawObj = ObjectCache->GetOrCreate(&Ref, URewardItemInfoObject::StaticClass());
    auto Obj = Cast<URewardItemInfoObject>(RawObj);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}
// reward_list end

