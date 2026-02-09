// 自动生成，请勿修改！
#include "S2CTaskListReadMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CTaskListReadMsgObject::US2CTaskListReadMsgObject()
{
}

void US2CTaskListReadMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CTaskListReadMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CTaskListReadMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 US2CTaskListReadMsgObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void US2CTaskListReadMsgObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// TaskInfoList start

int32 US2CTaskListReadMsgObject::SizeTaskInfoList()
{
    return ProtobufMessage.taskinfolist().size();
}

bool US2CTaskListReadMsgObject::EmptyTaskInfoList()
{
    return ProtobufMessage.taskinfolist().empty();
}

UTaskInfoObject* US2CTaskListReadMsgObject::AddTaskInfoList()
{
    auto Message = ProtobufMessage.mutable_taskinfolist()->Add();
    auto RawObj = ObjectCache->GetOrCreate(Message, UTaskInfoObject::StaticClass());
    auto Obj = Cast<UTaskInfoObject>(RawObj);
    Obj->SetProtobufMessage(Message);
    return Obj;
}

void US2CTaskListReadMsgObject::ClearTaskInfoList()
{
    for (auto& Iter : *ProtobufMessage.mutable_taskinfolist())
    {
        ObjectCache->DeleteCache(&Iter);
    }
    ProtobufMessage.mutable_taskinfolist()->Clear();
}

UTaskInfoObject* US2CTaskListReadMsgObject::GetTaskInfoList(int32 Index)
{
    auto& Ref = ProtobufMessage.mutable_taskinfolist()->at(Index);
    auto RawObj = ObjectCache->GetOrCreate(&Ref, UTaskInfoObject::StaticClass());
    auto Obj = Cast<UTaskInfoObject>(RawObj);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}
// TaskInfoList end

