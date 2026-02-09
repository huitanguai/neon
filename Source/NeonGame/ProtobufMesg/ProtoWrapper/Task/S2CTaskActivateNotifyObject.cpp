// 自动生成，请勿修改！
#include "S2CTaskActivateNotifyObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CTaskActivateNotifyObject::US2CTaskActivateNotifyObject()
{
}

void US2CTaskActivateNotifyObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CTaskActivateNotifyObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CTaskActivateNotifyObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// TaskList start

int32 US2CTaskActivateNotifyObject::SizeTaskList()
{
    return ProtobufMessage.tasklist().size();
}

bool US2CTaskActivateNotifyObject::EmptyTaskList()
{
    return ProtobufMessage.tasklist().empty();
}

UTaskInfoObject* US2CTaskActivateNotifyObject::AddTaskList()
{
    auto Message = ProtobufMessage.mutable_tasklist()->Add();
    auto RawObj = ObjectCache->GetOrCreate(Message, UTaskInfoObject::StaticClass());
    auto Obj = Cast<UTaskInfoObject>(RawObj);
    Obj->SetProtobufMessage(Message);
    return Obj;
}

void US2CTaskActivateNotifyObject::ClearTaskList()
{
    for (auto& Iter : *ProtobufMessage.mutable_tasklist())
    {
        ObjectCache->DeleteCache(&Iter);
    }
    ProtobufMessage.mutable_tasklist()->Clear();
}

UTaskInfoObject* US2CTaskActivateNotifyObject::GetTaskList(int32 Index)
{
    auto& Ref = ProtobufMessage.mutable_tasklist()->at(Index);
    auto RawObj = ObjectCache->GetOrCreate(&Ref, UTaskInfoObject::StaticClass());
    auto Obj = Cast<UTaskInfoObject>(RawObj);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}
// TaskList end


// PlayerID start

int64 US2CTaskActivateNotifyObject::GetPlayerID() const
{
    return ProtobufMessage.playerid();
}

void US2CTaskActivateNotifyObject::SetPlayerID(int64 Value)
{
    ProtobufMessage.set_playerid(Value);
}
// PlayerID end

