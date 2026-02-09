// 自动生成，请勿修改！
#include "CSDSATaskUnitProgressUpdateRspObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSDSATaskUnitProgressUpdateRspObject::UCSDSATaskUnitProgressUpdateRspObject()
{
}

void UCSDSATaskUnitProgressUpdateRspObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSDSATaskUnitProgressUpdateRspObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSDSATaskUnitProgressUpdateRspObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 UCSDSATaskUnitProgressUpdateRspObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void UCSDSATaskUnitProgressUpdateRspObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// update_result start

int32 UCSDSATaskUnitProgressUpdateRspObject::Sizeupdate_result()
{
    return ProtobufMessage.update_result().size();
}

bool UCSDSATaskUnitProgressUpdateRspObject::Emptyupdate_result()
{
    return ProtobufMessage.update_result().empty();
}

UPlayerTaskGroupInfoObject* UCSDSATaskUnitProgressUpdateRspObject::Addupdate_result()
{
    auto Message = ProtobufMessage.mutable_update_result()->Add();
    auto RawObj = ObjectCache->GetOrCreate(Message, UPlayerTaskGroupInfoObject::StaticClass());
    auto Obj = Cast<UPlayerTaskGroupInfoObject>(RawObj);
    Obj->SetProtobufMessage(Message);
    return Obj;
}

void UCSDSATaskUnitProgressUpdateRspObject::Clearupdate_result()
{
    for (auto& Iter : *ProtobufMessage.mutable_update_result())
    {
        ObjectCache->DeleteCache(&Iter);
    }
    ProtobufMessage.mutable_update_result()->Clear();
}

UPlayerTaskGroupInfoObject* UCSDSATaskUnitProgressUpdateRspObject::Getupdate_result(int32 Index)
{
    auto& Ref = ProtobufMessage.mutable_update_result()->at(Index);
    auto RawObj = ObjectCache->GetOrCreate(&Ref, UPlayerTaskGroupInfoObject::StaticClass());
    auto Obj = Cast<UPlayerTaskGroupInfoObject>(RawObj);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}
// update_result end

