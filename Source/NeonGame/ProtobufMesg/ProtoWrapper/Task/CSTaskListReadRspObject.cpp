// 自动生成，请勿修改！
#include "CSTaskListReadRspObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSTaskListReadRspObject::UCSTaskListReadRspObject()
{
}

void UCSTaskListReadRspObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSTaskListReadRspObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSTaskListReadRspObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 UCSTaskListReadRspObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void UCSTaskListReadRspObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// task_list start

int32 UCSTaskListReadRspObject::Sizetask_list()
{
    return ProtobufMessage.task_list().size();
}

bool UCSTaskListReadRspObject::Emptytask_list()
{
    return ProtobufMessage.task_list().empty();
}

UTaskGroupInfoObject* UCSTaskListReadRspObject::Addtask_list()
{
    auto Message = ProtobufMessage.mutable_task_list()->Add();
    auto RawObj = ObjectCache->GetOrCreate(Message, UTaskGroupInfoObject::StaticClass());
    auto Obj = Cast<UTaskGroupInfoObject>(RawObj);
    Obj->SetProtobufMessage(Message);
    return Obj;
}

void UCSTaskListReadRspObject::Cleartask_list()
{
    for (auto& Iter : *ProtobufMessage.mutable_task_list())
    {
        ObjectCache->DeleteCache(&Iter);
    }
    ProtobufMessage.mutable_task_list()->Clear();
}

UTaskGroupInfoObject* UCSTaskListReadRspObject::Gettask_list(int32 Index)
{
    auto& Ref = ProtobufMessage.mutable_task_list()->at(Index);
    auto RawObj = ObjectCache->GetOrCreate(&Ref, UTaskGroupInfoObject::StaticClass());
    auto Obj = Cast<UTaskGroupInfoObject>(RawObj);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}
// task_list end

